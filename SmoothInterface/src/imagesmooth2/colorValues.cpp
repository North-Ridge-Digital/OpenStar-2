// colorValues.cpp - palette singleton of imagesmooth2.dll.
// Addresses refer to E:\Program Files (x86)\TWC\i2\imagesmooth2.dll (image base 0x10000000).

#include "imagesmooth2.h"

#include <stdlib.h>
#include "../../third_party/tinyxml2/tinyxml2.h"

// 0x10017004: char* pointing at the literal 0x1001318C.  On the unit c:\Program Files\TWC is
// a symbolic link to c:\Program Files (x86)\TWC, so the 32-bit process finds the file at
// C:\Program Files (x86)\TWC\i2\Managed\Config\ColorValues.xml.
static char* FileName = const_cast<char*>("c:/Program Files/TWC/i2/Managed/Config/ColorValues.xml");

// 0x10017008: 73 entries x 16 bytes, values copied from the .data section
static color_values g_defaultInputColors[73] = {
    // index, type, red, green, blue, score
    {  0, 0,   0,   0,   0, 1 },
    {  1, 0,  20,  20,  20, 1 },
    {  2, 0,  20,  20,  20, 1 },
    {  3, 0,  20,  20,  20, 1 },
    {  4, 0,  20,  20,  20, 1 },
    {  5, 0,  20,  20,  20, 1 },
    {  6, 0,  20,  20,  20, 1 },
    {  7, 0,  20,  20,  20, 1 },
    {  8, 0,  20,  20,  20, 1 },
    {  9, 0,  20,  20,  20, 1 },
    { 10, 0,  20,  20,  20, 1 },
    { 11, 0,  20,  20,  20, 1 },
    { 12, 0,  20,  20,  20, 1 },
    { 13, 0,  20,  20,  20, 1 },
    { 14, 0,  20,  20,  20, 1 },
    { 15, 0,  20,  20,  20, 1 },
    { 16, 0,  20,  20,  20, 1 },
    { 17, 0,  20,  20,  20, 1 },
    { 18, 0,  20,  20,  20, 1 },
    {  1, 3,  20,  20,  20, 0 },
    {  2, 3, 150, 150, 150, 1 },
    {  3, 3, 165, 165, 165, 1 },
    {  4, 3, 180, 180, 180, 2 },
    {  5, 3, 195, 195, 195, 2 },
    {  6, 3, 210, 210, 210, 3 },
    {  7, 3, 220, 220, 220, 3 },
    {  8, 3, 230, 230, 230, 4 },
    {  9, 3, 230, 230, 230, 4 },
    { 10, 3, 230, 230, 230, 4 },
    { 11, 3, 230, 230, 230, 4 },
    { 12, 3, 230, 230, 230, 4 },
    { 13, 3, 230, 230, 230, 4 },
    { 14, 3, 230, 230, 230, 4 },
    { 15, 3, 230, 230, 230, 4 },
    { 16, 3, 230, 230, 230, 4 },
    { 17, 3, 230, 230, 230, 4 },
    { 18, 3, 230, 230, 230, 4 },
    {  1, 2,  20,  20,  20, 0 },
    {  2, 2, 235, 130, 215, 1 },
    {  3, 2, 235, 130, 215, 1 },
    {  4, 2, 208,  94, 176, 2 },
    {  5, 2, 208,  94, 176, 2 },
    {  6, 2, 190,  70, 150, 3 },
    {  7, 2, 190,  70, 150, 3 },
    {  8, 2, 170,  50, 130, 4 },
    {  9, 2, 170,  50, 130, 4 },
    { 10, 2, 170,  50, 130, 4 },
    { 11, 2, 170,  50, 130, 4 },
    { 12, 2, 170,  50, 130, 4 },
    { 13, 2, 170,  50, 130, 4 },
    { 14, 2, 170,  50, 130, 4 },
    { 15, 2, 170,  50, 130, 4 },
    { 16, 2, 170,  50, 130, 4 },
    { 17, 2, 170,  50, 130, 4 },
    { 18, 2, 170,  50, 130, 4 },
    {  1, 1,  20,  20,  20, 0 },
    {  2, 1,  85, 204,  64, 1 },
    {  3, 1,  85, 204,  64, 1 },
    {  4, 1,  85, 204,  64, 1 },
    {  5, 1,  85, 204,  64, 1 },
    {  6, 1,   0, 153,   0, 2 },
    {  7, 1,   0, 102,   0, 3 },
    {  8, 1, 191, 204,  85, 4 },
    {  9, 1, 191, 153,   0, 5 },
    { 10, 1, 255,  51,   0, 6 },
    { 11, 1, 191,  51,   0, 7 },
    { 12, 1, 128,   0,   0, 8 },
    { 13, 1,  64,   0,   0, 9 },
    { 14, 1,  64,   0,   0, 9 },
    { 15, 1,  64,   0,   0, 9 },
    { 16, 1,  64,   0,   0, 9 },
    { 17, 1,  64,   0,   0, 9 },
    { 18, 1,  64,   0,   0, 9 },
};

// 0x10017498: 73 entries x 16 bytes, values copied from the .data section
static color_values g_defaultOutputColors[73] = {
    // index, type, red, green, blue, score
    {  0, 0,   0,   0,   0, 1 },
    {  1, 0,  20,  20,  20, 1 },
    {  2, 0,  20,  20,  20, 1 },
    {  3, 0,  20,  20,  20, 1 },
    {  4, 0,  20,  20,  20, 1 },
    {  5, 0,  20,  20,  20, 1 },
    {  6, 0,  20,  20,  20, 1 },
    {  7, 0,  20,  20,  20, 1 },
    {  8, 0,  20,  20,  20, 1 },
    {  9, 0,  20,  20,  20, 1 },
    { 10, 0,  20,  20,  20, 1 },
    { 11, 0,  20,  20,  20, 1 },
    { 12, 0,  20,  20,  20, 1 },
    { 13, 0,  20,  20,  20, 1 },
    { 14, 0,  20,  20,  20, 1 },
    { 15, 0,  20,  20,  20, 1 },
    { 16, 0,  20,  20,  20, 1 },
    { 17, 0,  20,  20,  20, 1 },
    { 18, 0,  20,  20,  20, 1 },
    {  1, 3,  20,  20,  20, 0 },
    {  2, 3, 138, 248, 255, 1 },
    {  3, 3, 138, 248, 255, 1 },
    {  4, 3, 124, 225, 233, 2 },
    {  5, 3, 110, 203, 212, 2 },
    {  6, 3,  96, 181, 191, 3 },
    {  7, 3,  82, 159, 170, 3 },
    {  8, 3,  68, 137, 148, 4 },
    {  9, 3,  54, 115, 127, 4 },
    { 10, 3,  40,  93, 106, 4 },
    { 11, 3,  26,  71,  85, 4 },
    { 12, 3,  13,  49,  64, 4 },
    { 13, 3,  13,  49,  64, 4 },
    { 14, 3,  13,  49,  64, 4 },
    { 15, 3,  13,  49,  64, 4 },
    { 16, 3,  13,  49,  64, 4 },
    { 17, 3,  13,  49,  64, 4 },
    { 18, 3,  13,  49,  64, 4 },
    {  1, 2,  20,  20,  20, 0 },
    {  2, 2, 255, 160, 207, 1 },
    {  3, 2, 247, 150, 198, 1 },
    {  4, 2, 239, 140, 189, 2 },
    {  5, 2, 232, 130, 180, 2 },
    {  6, 2, 224, 120, 172, 3 },
    {  7, 2, 217, 110, 163, 3 },
    {  8, 2, 209, 100, 154, 4 },
    {  9, 2, 202,  90, 146, 4 },
    { 10, 2, 192,  77, 134, 4 },
    { 11, 2, 183,  64, 123, 4 },
    { 12, 2, 174,  51, 112, 4 },
    { 13, 2, 164,  38, 101, 4 },
    { 14, 2, 155,  25,  90, 4 },
    { 15, 2, 146,  13,  79, 4 },
    { 16, 2, 146,  13,  79, 4 },
    { 17, 2, 146,  13,  79, 4 },
    { 18, 2, 146,  13,  79, 4 },
    {  1, 1,  20,  20,  20, 0 },
    {  2, 1,  99, 235,  99, 1 },
    {  3, 1,  99, 235,  99, 1 },
    {  4, 1,  60, 199,  60, 1 },
    {  5, 1,  28, 158,  52, 2 },
    {  6, 1,  14, 104,  26, 2 },
    {  7, 1,   0,  63,   0, 3 },
    {  8, 1, 251, 235,   2, 4 },
    {  9, 1, 238, 109,   2, 5 },
    { 10, 1, 210,  11,   6, 6 },
    { 11, 1, 189,   8,   4, 7 },
    { 12, 1, 169,   5,   3, 8 },
    { 13, 1, 148,   2,   1, 8 },
    { 14, 1, 128,   0,   0, 9 },
    { 15, 1, 255, 255, 255, 9 },
    { 16, 1, 255, 255, 255, 9 },
    { 17, 1, 255, 255, 255, 9 },
    { 18, 1, 255, 255, 255, 9 },
};

static colorValues*  g_instance;     // 0x10017C90
static color_values* g_inputColors;  // 0x10017C94
static color_values* g_outputColors; // 0x10017C98

// 0x10001000
colorValues::~colorValues()
{
}

// 0x10001010
int colorValues::getColorCount() const
{
    return m_colorCount;
}

// 0x10001030 - leaves every field uninitialised (operator new memory), as the original.
colorValues::colorValues()
{
}

// 0x10001080
colorValues* colorValues::instance()
{
    if (g_instance == 0)
    {
        g_instance = new colorValues();
        // Plain load: m_creationTime / m_lastWriteTime stay uninitialised, so the first
        // loadColorValuesIfChanged() call normally reloads and returns 1.
        g_instance->loadColorValues();
    }
    return g_instance;
}

// 0x10001120
color_values* colorValues::getInputColors()
{
    return g_inputColors;
}

// 0x10001130
color_values* colorValues::getOutputColors()
{
    return g_outputColors;
}

// 0x10001140 - only re-points at the static table; values loaded from XML earlier persist.
int colorValues::initializeDefaultInputColors()
{
    g_inputColors = g_defaultInputColors;
    return 73;
}

// 0x10001160
int colorValues::initializeDefaultOutputColors()
{
    g_outputColors = g_defaultOutputColors;
    return 73;
}

// 0x10001180
// Returns 1 on success, or -XMLError when the document cannot be loaded/parsed
// (TWC.I2.PlaylistManagement.ImageCutter.ConvertColorValuesErrorIdToString decodes it).
int colorValues::loadColorValues()
{
    int result = 1;
    int inputCount = initializeDefaultInputColors();
    int outputCount = initializeDefaultOutputColors();
    m_colorCount = inputCount < outputCount ? inputCount : outputCount;

    tinyxml2::XMLDocument doc(true, tinyxml2::PRESERVE_WHITESPACE);
    if (doc.LoadFile(FileName) != 0)
    {
        result = doc.ErrorID() * -1;
    }
    else
    {
        tinyxml2::XMLElement* root = doc.FirstChildElement();
        loadColorList(root, const_cast<char*>("InputColors"), g_inputColors);
        loadColorList(root, const_cast<char*>("OutputColors"), g_outputColors);
    }
    return result;
}

// 0x100012C0 - (to - from) as 64-bit FILETIME ticks.
__int64 colorValues::getDiffInTicks(_FILETIME* from, _FILETIME* to)
{
    __int64 a = ((unsigned __int64)from->dwHighDateTime << 32) + from->dwLowDateTime;
    __int64 b = ((unsigned __int64)to->dwHighDateTime << 32) + to->dwLowDateTime;
    return b - a;
}

// 0x10001330
// Returns -4 when the file cannot be opened, 0 when its creation and write times are
// unchanged (or GetFileTime fails), otherwise the result of loadColorValues().
int colorValues::loadColorValuesIfChanged()
{
    int result = 0;
    HANDLE hFile = CreateFileA(FileName, GENERIC_READ, FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
        return -4;

    FILETIME creationTime, lastAccessTime, lastWriteTime;
    if (GetFileTime(hFile, &creationTime, &lastAccessTime, &lastWriteTime))
    {
        if (getDiffInTicks(&m_creationTime, &creationTime) != 0 ||
            getDiffInTicks(&m_lastWriteTime, &lastWriteTime) != 0)
        {
            m_creationTime = creationTime;
            m_lastWriteTime = lastWriteTime;
            result = 1;
        }
    }
    CloseHandle(hFile);
    if (result != 0)
        result = loadColorValues();
    return result;
}

// 0x10001420 - no null checks: a missing child element or empty text faults, as the original.
int colorValues::getColorValue(char* name, tinyxml2::XMLElement* color)
{
    char* endPtr;
    const char* text = color->FirstChildElement(name)->GetText();
    return strtol(text, &endPtr, 10);
}

// 0x10001460
int colorValues::getNumericValue(char* name, tinyxml2::XMLElement* color, int defaultValue)
{
    char* endPtr;
    tinyxml2::XMLElement* element = color->FirstChildElement(name);
    if (element == 0)
        return defaultValue;
    const char* text = element->GetText();
    return strtol(text, &endPtr, 10);
}

// 0x100014B0
// Reads <listName>/<precipName>/<Color> elements into colors[next], colors[next+1], ...
// Only red/green/blue/score are overwritten; index and precipType keep the built-in values.
// There is no bound check on `next` (the shipped file has 18 colours per type, entries 1..72).
void colorValues::loadPrecipColors(tinyxml2::XMLElement* root, char* listName, color_values* colors,
                                   char* precipName, int& next)
{
    tinyxml2::XMLElement* color =
        root->FirstChildElement(listName)->FirstChildElement(precipName)->FirstChildElement("Color");
    for (; color != 0; color = color->NextSiblingElement("Color"), ++next)
    {
        colors[next].red = (unsigned char)getColorValue(const_cast<char*>("Red"), color);
        colors[next].green = (unsigned char)getColorValue(const_cast<char*>("Green"), color);
        colors[next].blue = (unsigned char)getColorValue(const_cast<char*>("Blue"), color);
        colors[next].score = getNumericValue(const_cast<char*>("Score"), color, colors[next].score);
    }
}

// 0x100015B0 - entry 0 is never loaded; types are read in table order NoPrecip, Snow, Mix, Rain.
void colorValues::loadColorList(tinyxml2::XMLElement* root, char* listName, color_values* colors)
{
    int next = 1;
    loadPrecipColors(root, listName, colors, const_cast<char*>("NoPrecip"), next);
    loadPrecipColors(root, listName, colors, const_cast<char*>("Snow"), next);
    loadPrecipColors(root, listName, colors, const_cast<char*>("Mix"), next);
    loadPrecipColors(root, listName, colors, const_cast<char*>("Rain"), next);
}
