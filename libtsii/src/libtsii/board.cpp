// board.cpp -- original: i2\libtsii\libtsii\board.cpp, the only code module of libtsii.dll.
//
// libtsii.dll does not talk to any hardware. It decides which platform it runs on, loads the
// matching implementation DLL (libtsii-hd.dll, libtsii-jr.dll or libtsii-nocard.dll) and
// forwards the tsii::Board static factories to the C exports of that DLL (see exports.h).
// Each factory result is cached for the life of the process, so every caller gets the same
// object for a component regardless of the Mode it asks for.
//
// Addresses are libtsii.dll 6.11.0.1 (image base 0x10000000). Evidence:
// decomp_native/libtsii/by_module/Board.c.

#include "stdafx.h"
#include "tsii.h"        // all class definitions: their inline special members are exported here
#include "exception.h"
#include "exports.h"
#include "platform.h"
#include "log.h"

namespace tsii {

// ---- module state (PDB S_LDATA32 records, all file-static) --------------------------------
// INFERRED: placed inside namespace tsii. The PDB records the bare names; keeping them in the
// namespace avoids the clash between `terminate` and the CRT's global ::terminate().

static CRITICAL_SECTION cs;
static volatile bool csInitialized = false;

static const wchar_t i2Path[] = L"C:\\Program Files\\TWC\\I2";
static const wchar_t appConfigFile[] = L"Config\\I2AppConfig.xml";

static HMODULE hImplementationDll = NULL;
static InitializeLibTsiiFunc initialize = NULL;
static TerminateLibTsiiFunc terminate = NULL;   // resolved but never called
static GetBoardFunc getBoard = NULL;
static tsii::Board* board = NULL;
static GetBlenderFunc getBlender = NULL;
static tsii::Blender* blender = NULL;
static GetSwitcherFunc getSwitcher = NULL;
static tsii::Switcher* switcher = NULL;
static GetOfflineDecoderFunc getOfflineDecoder = NULL;
static tsii::OfflineDecoder* decoder = NULL;
static GetBoardInfoFunc getBoardInfo = NULL;
static tsii::BoardInfo* boardInfo = NULL;
static GetFilePlayerFunc getFilePlayer = NULL;
static tsii::FilePlayer* filePlayer = NULL;

static const char i2hd[] = "I2HD";
static wchar_t i2hdDll[] = L"libtsii-hd.dll";
static const char i2jr[] = "I2JR";
static const char i2xd[] = "I2XD";
static wchar_t i2jrDll[] = L"libtsii-jr.dll";
static const char nocard[] = "NOCARD";
static wchar_t noCardDll[] = L"libtsii-nocard.dll";
static const char envVariable[] = "TSII_PLATFORM";
static char* platformString = NULL;

static void LoadImplementationDll();
static Platform DeterminePlatform();
static HMODULE LoadPlatformDLL(Platform platform);

// 0x10012A00. The critical section is created on first use, without any guard of its own.
static void GetLock()
{
    if (!csInitialized)
    {
        InitializeCriticalSection(&cs);
        csInitialized = true;
    }
    EnterCriticalSection(&cs);
}

// 0x10012A90
static void ReleaseLock()
{
    LeaveCriticalSection(&cs);
}

// 0x100128A0. The copy is never freed; a second call leaks the first copy.
void Board::setPlatform(const char* platform)
{
    platformString = _strdup(platform);
}

// 0x10012900. Configuration errors are absorbed in DeterminePlatform / LoadImplementationDll,
// but an exception thrown by the backend factory (e.g. libtsii-hd's "unable to open tsii Board")
// leaves here with the lock still held, exactly as in the original (no handler, no RAII).
Board* Board::open(Mode mode)
{
    if (board != NULL)
        return board;
    GetLock();
    if (board == NULL)
    {
        if (hImplementationDll == NULL)
            LoadImplementationDll();
        if (hImplementationDll != NULL)
        {
            board = getBoard(mode);
            if (board == NULL)
                Log("The board could not be created");
        }
    }
    ReleaseLock();
    return board;
}

// 0x10014000
Blender* Board::getBlender(Mode mode)
{
    if (blender != NULL)
        return blender;
    GetLock();
    if (blender == NULL)
    {
        if (hImplementationDll == NULL)
            LoadImplementationDll();
        if (hImplementationDll != NULL)
        {
            // GetBlender is the one entry point whose absence does not reject the DLL, so this
            // can call through NULL (as the original does).
            blender = tsii::getBlender(mode);
            if (blender == NULL)
                Log("The blender could not be created");
        }
    }
    ReleaseLock();
    return blender;
}

// 0x100140D0
Switcher* Board::getSwitcher(Mode mode)
{
    if (switcher != NULL)
        return switcher;
    GetLock();
    if (switcher == NULL)
    {
        if (hImplementationDll == NULL)
            LoadImplementationDll();
        if (hImplementationDll != NULL)
        {
            switcher = tsii::getSwitcher(mode);
            if (switcher == NULL)
                Log("The switcher could not be created");
        }
    }
    ReleaseLock();
    return switcher;
}

// 0x100141A0
OfflineDecoder* Board::getOfflineDecoder(Mode mode)
{
    if (decoder != NULL)
        return decoder;
    GetLock();
    if (decoder == NULL)
    {
        if (hImplementationDll == NULL)
            LoadImplementationDll();
        if (hImplementationDll != NULL)
        {
            decoder = tsii::getOfflineDecoder(mode);
            if (decoder == NULL)
                Log("The decoder could not be created");
        }
    }
    ReleaseLock();
    return decoder;
}

// 0x10014270. Passes Status to GetBoardInfo, which ignores it.
BoardInfo* Board::getBoardInfo()
{
    if (boardInfo != NULL)
        return boardInfo;
    GetLock();
    if (boardInfo == NULL)
    {
        if (hImplementationDll == NULL)
            LoadImplementationDll();
        if (hImplementationDll != NULL)
        {
            boardInfo = tsii::getBoardInfo(Status);
            if (boardInfo == NULL)
                Log("The board info could not be created");
        }
    }
    ReleaseLock();
    return boardInfo;
}

// 0x10014340
FilePlayer* Board::getFilePlayer(Mode mode)
{
    if (filePlayer != NULL)
        return filePlayer;
    GetLock();
    if (filePlayer == NULL)
    {
        if (hImplementationDll == NULL)
            LoadImplementationDll();
        if (hImplementationDll != NULL)
        {
            filePlayer = tsii::getFilePlayer(mode);
            if (filePlayer == NULL)
                Log("The file player could not be created");
        }
    }
    ReleaseLock();
    return filePlayer;
}

// 0x10012AF0. A DLL missing any entry point except GetBlender is unloaded again. The whole body
// runs under catch (...) (FuncInfo 0x1001E584, handler 0x10012D96); an exception -- in practice
// from the backend's InitializeLibTsii -- is logged and leaves hImplementationDll as it was.
static void LoadImplementationDll()
{
    try
    {
        if (hImplementationDll != NULL)
            return;

        Platform platform = DeterminePlatform();
        hImplementationDll = LoadPlatformDLL(platform);
        if (hImplementationDll == NULL)
        {
            Log("All functions missing");
            return;
        }

        bool ok = true;
        initialize = (InitializeLibTsiiFunc)GetProcAddress(hImplementationDll, "InitializeLibTsii");
        if (initialize == NULL)
        {
            Log("Missing InitializeLibTsii function");
            ok = false;
        }
        terminate = (TerminateLibTsiiFunc)GetProcAddress(hImplementationDll, "TerminateLibTsii");
        if (terminate == NULL)
        {
            Log("Missing TerminateLibTsii function");
            ok = false;
        }
        getBoard = (GetBoardFunc)GetProcAddress(hImplementationDll, "GetBoard");
        if (getBoard == NULL)
        {
            Log("Missing GetBoard function");
            ok = false;
        }
        getBlender = (GetBlenderFunc)GetProcAddress(hImplementationDll, "GetBlender");
        if (getBlender == NULL)
            Log("Missing GetBlender function");          // does not clear ok (original behaviour)
        getSwitcher = (GetSwitcherFunc)GetProcAddress(hImplementationDll, "GetSwitcher");
        if (getSwitcher == NULL)
        {
            Log("Missing GetSwitcher function");
            ok = false;
        }
        getOfflineDecoder = (GetOfflineDecoderFunc)GetProcAddress(hImplementationDll, "GetOfflineDecoder");
        if (getOfflineDecoder == NULL)
        {
            Log("Missing GetOfflineDecoder function");
            ok = false;
        }
        getBoardInfo = (GetBoardInfoFunc)GetProcAddress(hImplementationDll, "GetBoardInfo");
        if (getBoardInfo == NULL)
        {
            Log("Missing GetBoardInfo function");
            ok = false;
        }
        getFilePlayer = (GetFilePlayerFunc)GetProcAddress(hImplementationDll, "GetFilePlayer");
        if (getFilePlayer == NULL)
        {
            Log("Missing GetFilePlayer function");
            ok = false;
        }

        if (ok)
        {
            initialize();
        }
        else
        {
            FreeLibrary(hImplementationDll);
            hImplementationDll = NULL;
        }
    }
    catch (...)
    {
        Log("Exception");
    }
}

// 0x10012E90. Platform source, in order: Board::setPlatform, the TSII_PLATFORM environment
// variable, then the first <TwcPlatform> (or <HeadendProvisionType>) element of
// C:\Program Files\TWC\I2\Config\I2AppConfig.xml. I2XD is served by the JR backend.
//
// The file is parsed inside one try block (FuncInfo 0x1001E620) that throws three different
// C++ types, as the original does:
//   tsii::Exception by value    -- file cannot be opened / read   -> catch (Exception&), what() logged
//   tsii::Exception* (new)      -- tag missing / unterminated     -> catch (...), object leaked
//   const char*                 -- tag empty                      -> catch (...)
// Every failure therefore ends as Platform_Unknown (LoadPlatformDLL then tries HD, then JR).
// The FILE* and the buffer are released after the handlers on every path.
static Platform DeterminePlatform()
{
    Platform platform = Platform_Unknown;
    char* platStr = NULL;
    bool freeStr = true;
    size_t envLen;

    if (platformString != NULL)
    {
        platStr = platformString;
        freeStr = false;
    }
    else if (_dupenv_s(&platStr, &envLen, envVariable) != 0 || platStr == NULL)
    {
        FILE* fp = NULL;
        char* buffer = NULL;
        try
        {
            std::wstring path(i2Path);
            path += L"\\";
            path += appConfigFile;

            fp = _wfsopen(path.c_str(), L"rb", _SH_DENYNO);
            if (fp == NULL)
                throw Exception("Could not open I2AppConfig.xml");

            fseek(fp, 0, SEEK_END);
            int length = ftell(fp);
            fseek(fp, 0, SEEK_SET);
            if (length < 0)
                throw Exception("Error reading I2AppConfig.xml");

            buffer = new char[length + 1];
            buffer[length] = '\0';
            if (fread(buffer, length, 1, fp) != 1)
                throw Exception("Error reading I2AppConfig.xml");

            char* tag = strstr(buffer, "<TwcPlatform>");
            if (tag == NULL)
            {
                tag = strstr(buffer, "<HeadendProvisionType>");
                if (tag == NULL)
                    throw new Exception("Platform tag not found in I2AppConfig.xml");
            }

            const char* start = strchr(tag, '>') + 1;
            const char* end = strchr(start, '<');
            if (end == NULL)
                throw new Exception("Unterminated tag in I2AppConfig.xml");
            --end;

            while (start <= end && isspace(*start))
                ++start;
            while (end >= start && isspace(*end))
                --end;

            int len = (int)(end - start + 1);
            if (len < 1)
                throw "Blank tag in I2AppConfig.xml";

            platStr = (char*)malloc(len + 1);
            memcpy(platStr, start, len);
            platStr[len] = '\0';
        }
        catch (Exception& e)        // 0x100134B0
        {
            Log(e.what());
        }
        catch (...)                 // 0x100134E2
        {
            Log("Unexpected exception in DeterminePlatform");
        }

        if (fp != NULL)
            fclose(fp);
        if (buffer != NULL)
            delete[] buffer;
    }

    if (platStr != NULL)
    {
        if (_stricmp(platStr, i2hd) == 0)
            platform = Platform_I2HD;
        else if (_stricmp(platStr, i2jr) == 0)
            platform = Platform_I2JR;
        else if (_stricmp(platStr, i2xd) == 0)
            platform = Platform_I2JR;
        else if (_stricmp(platStr, nocard) == 0)
            platform = Platform_NoCard;
    }

    if (freeStr && platStr != NULL)
        free(platStr);

    return platform;
}

// 0x10013CD0. Tries the bare DLL name (normal search order), then C:\Program Files\TWC\I2\<dll>.
// For an unrecognised platform it falls back to the HD DLL and then the JR DLL.
static HMODULE LoadPlatformDLL(Platform platform)
{
    const wchar_t* dll;
    switch (platform)
    {
    case Platform_NoCard:
        Log("Platform: No card");
        dll = noCardDll;
        break;
    case Platform_I2HD:
        Log("Platform: I2HD");
        dll = i2hdDll;
        break;
    case Platform_I2JR:
        Log("Platform: I2JR");
        dll = i2jrDll;
        break;
    default:
        Log("Platform: Default");
        dll = i2hdDll;
        break;
    }

    HMODULE h = LoadLibraryW(dll);
    DWORD dw = GetLastError();
    if (h == NULL)
    {
        char buffer[32];
        _ultoa_s(dw, buffer, 10);
        Log("Unable to load platform DLL.  Error = ", buffer);

        std::wstring path(i2Path);
        path += L"\\";
        path += dll;
        h = LoadLibraryW(path.c_str());
        dw = GetLastError();
        if (h == NULL)
        {
            _ultoa_s(dw, buffer, 10);
            Log("Unable to load platform DLL. (2nd try)  Error = ", buffer);
            if (platform == Platform_Unknown)
            {
                Log("Trying to load HD platform DLL");
                h = LoadPlatformDLL(Platform_I2HD);
                if (h == NULL)
                {
                    Log("Trying to load JR platform DLL");
                    h = LoadPlatformDLL(Platform_I2JR);
                }
            }
        }
    }
    if (h != NULL)
        Log("Loaded platform DLL");
    return h;
}

} // namespace tsii
