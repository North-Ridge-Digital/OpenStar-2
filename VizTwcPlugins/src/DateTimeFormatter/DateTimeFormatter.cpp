// DateTimeFormatter.cpp - reconstructed from DateTimeFormatter.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\DateTimeFormatter\DateTimeFormatter.cpp (PDB source list).
// Every function carries its address in the original image; raw output: decomp_native/DateTimeFormatter/.
// The original was compiled without optimisation (frame-pointer code, every local in memory), so the
// statement order below follows the disassembly closely. SDK classes (SCENE, CONTAINER, GEOMETRY,
// PLUGIN_PARAMETER) are evPluginLib.lib code and are linked, not reconstructed.
//
// Behaviour documented in docs/DATE_TIME_FORMATTER.md. Quirks of the original that are kept on
// purpose (they decide what appears on air):
//   * my_strftime returns begin - buf (minus the number of characters written), so the recursive
//     %c/%x/%X expansions move the output pointer *back* over what they produced;
//   * the "size" checks compare against begin - buf as unsigned, so they never trigger;
//   * '%' enters a persistent token mode that only an unknown character leaves.
#include "DateTimeFormatter.h"
#include <new>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <time.h>

// 0x1000d010
char const * const CDateTimeFormatter::PLUGIN_NAME = "DateTimeFormatter";

// 0x1000d014
char const * const CDateTimeFormatter::PLUGIN_FOLDER = "TWC";

// 0x1000d018
char const * const CDateTimeFormatter::PLUGIN_INFO =
    "DateTimeFormatter\n"
    "\n"
    "   Input String:               2001 08 23 14 55 02 pm\n"
    "   Input String Format:        YYYY MM DD hh mm ss tt\n"
    "   \n"
    "   Output Format String:\n"
    "    specifier    Replaced by                             Example\n"
    "    %a           Abbreviated weekday name                Thu\n"
    "    %A           Full weekday name                       Thursday\n"
    "    %b           Abbreviated month name                  Aug\n"
    "    %B           Full month name                         August\n"
    "    %c           Date and time representation            Thu Aug 23 14:55:02 2001\n"
    "    %d           Day of the month (01-31)                23\n"
    "    %e           Day of the month (1-31)                 23\n"
    "    %H           Hour in 24h format (00-23)              14\n"
    "    %i           Hour in 12h format (1-12)               2\n"
    "    %I           Hour in 12h format (01-12)              02\n"
    "    %m           Month as a decimal number (01-12)       08\n"
    "    %M           Minute (00-59)                          55\n"
    "    %p           AM or PM designation                    pm\n"
    "    %q           A or P designation (AM/PM abbreviation) p\n"
    "    %S           Second (00-61)                          02\n"
    "    %x           Date representation                     08/23/01\n"
    "    %X           Time representation                     14:55:02\n"
    "    %y           Year, last two digits (00-99)           01\n"
    "    %Y           Year                                    2001\n"
    "    %%           A % sign                                %\n"
    "\n"
    "    %ua          Abbreviated weekday name                THU\n"
    "    %uA          Full weekday name                       THURSDAY\n"
    "    %ub          Abbreviated month name                  AUG\n"
    "    %uB          Full month name                         AUGUST\n"
    "    %uc          Date and time representation            THU AUG 23 14:55:02 2001\n"
    "    %up          AM or PM designation                    PM\n"
    "\n"
    "\n"
    "   Use the DataParameter Plugin to copy the DataPool values into this\n"
    " plugin:\n"
    "  Parameter Type: Function\n"
    "  Function Name:  DateTimeFormatter\n"
    "  Parameter Name: InputString\n";

// 0x1000d01c .. 0x1000d0c4: name tables (.data, pointer arrays into .rdata)
static const char* adays[7] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
static const char* days[7] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
static const char* amonths[12] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
static const char* months[12] = { "January", "February", "March", "April", "May", "June",
                                  "July", "August", "September", "October", "November", "December" };
static const char* am_pm[2] = { "am", "pm" };
static const char* am_pm_short[2] = { "a", "p" };

static bool add(const char* begin, char*& buf, unsigned int size, const char* str, bool upper);
static bool addFormat(const char* begin, char*& buf, unsigned int size, const char* format, int num, bool upper);
static bool StringToDateTime(const char* t, struct tm* tm);
static bool StringToDateTime(const char* t, const char* fmt, struct tm* tm);
static unsigned int my_strftime(char* buf, unsigned int size, const char* format, const struct tm* tm);

// 0x10005d30 bool __cdecl add(char const *, char * &, unsigned int, char const *, bool)
// Copies str (optionally upper-cased) including its terminator; buf is left on the terminator.
// begin - buf is <= 0, so as unsigned it equals size only when both are 0: the limit is inert.
static bool add(const char* begin, char*& buf, unsigned int size, const char* str, bool upper)
{
    while (size != begin - buf)
    {
        char c = upper ? (char)toupper(*str) : *str;
        str++;
        *buf = c;
        if (c == 0)
            return true;
        buf++;
    }
    return false;
}

// 0x10005db0 int __cdecl extract_ampm(char const *, char const *, char const *, int)
// The two characters of `time` at the position of `part` in `format` ("tt") turn an hour of the
// 12-hour clock into 24-hour: "am"/"AM" maps 12 to 0, "pm"/"PM" adds 12 below 12. Mixed case
// ("Am", "pM") is accepted per character.
static int extract_ampm(const char* time, const char* format, const char* part, int dflt)
{
    const char* spos = strstr(format, part);
    if (spos == NULL)
        return dflt;
    int length = (int)strlen(part);     // computed and unused in the original
    (void)length;
    char c1 = time[spos - format];
    char c2 = time[spos - format + 1];
    if ((c1 == 'a' || c1 == 'A') && (c2 == 'm' || c2 == 'M') && dflt == 12)
        return 0;
    if ((c1 == 'p' || c1 == 'P') && (c2 == 'm' || c2 == 'M') && dflt < 12)
        return dflt + 12;
    return dflt;
}

// 0x10005e70 int __cdecl extract_(char const *, char const *, char const *, int)
// Fixed-width field: the characters of `time` under `part` in `format`, converted with atoi
// (so a non-numeric or short field gives 0 / the numeric prefix). No bound check against the
// length of `time` (strncpy from time + pos), as in the original.
static int extract_(const char* time, const char* format, const char* part, int dflt)
{
    const char* spos = strstr(format, part);
    if (spos == NULL)
        return dflt;
    int pos = (int)(spos - format);
    int length = (int)strlen(part);
    char* substr = (char*)_alloca(length + 1);
    strncpy(substr, time + pos, length);
    substr[length] = 0;
    return atoi(substr);
}

// 0x10005f10 private: bool __thiscall CDateTimeFormatter::SetText(char const *)
// Writes `value` into the "text" field of the Text geometry on the plugin's own container.
bool CDateTimeFormatter::SetText(const char* value)
{
    char* name = NULL;
    GEOMETRY geom;
    CONTAINER node;
    node.local();
    PLUGIN_PARAMETER text_param;
    text_param.Init("Text", "text");
    text_param = value;
    if (node.get_geometry(geom) && geom.valid() && geom.get_type(&name) && _stricmp(name, "Text") == 0)
        return geom.set(text_param) != 0;
    return false;
}

// 0x10006020 public: void __thiscall CDateTimeFormatter::OnUpdateUI(void)
void CDateTimeFormatter::OnUpdateUI()
{
    evSendGuiParameterShow("InputStringFormat", InputStringType == 0);
}

// 0x10006050 public: void __thiscall CDateTimeFormatter::OnCommand(int)
void CDateTimeFormatter::OnCommand(int nID)
{
}

// 0x10006060 public: void __thiscall CDateTimeFormatter::OnExecPerField(void)
void CDateTimeFormatter::OnExecPerField()
{
}

// 0x10006070 public: void __thiscall CDateTimeFormatter::OnSave(void)
void CDateTimeFormatter::OnSave()
{
}

// 0x10006080 public: __thiscall CDateTimeFormatter::~CDateTimeFormatter(void)
CDateTimeFormatter::~CDateTimeFormatter()
{
}

// 0x10006090 public: __thiscall CDateTimeFormatter::CDateTimeFormatter(void)
CDateTimeFormatter::CDateTimeFormatter()
{
    scene.local();
}

// 0x100060c0 public: static int __cdecl CDateTimeFormatter::Register(void)
int CDateTimeFormatter::Register()
{
    const char* types[3];

    evRegisterPlugin(PLUGIN_NAME);
    evRegisterPluginFolder(PLUGIN_FOLDER);
    evRegisterPluginType(2);
    types[0] = "string";
    types[1] = "time_t";
    types[2] = NULL;
    evRegisterParameterString("InputString", "Input String", "", 32, 128, "");
    evRegisterParameterRadio("InputStringType", "Input String Type", 0, types);
    evRegisterParameterString("InputStringFormat", "Input String Format", "YYYYMMDDhhmmss", 32, 128, "");
    evRegisterParameterString("OutputFormatStr", "Output Format String", "%c", 32, 128, "");
    evRegisterInfoText("info", PLUGIN_INFO);
    evRegisterTotalSize(20);
    return 0;
}

// ------------------------------------------------------------------ plugin entry points
// 0x100061b0 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    static_cast<CDateTimeFormatter*>(pData)->OnSave();
}

// 0x100061d0 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CDateTimeFormatter*>(pData)->OnUpdateUI();
}

// 0x100061f0 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CDateTimeFormatter*>(pData)->OnCommand(nID);
}

// 0x10006210 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CDateTimeFormatter*>(pData)->OnExecPerField();
}

// 0x10006230 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CDateTimeFormatter*>(pData)->~CDateTimeFormatter();
}

// 0x10006250 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CDateTimeFormatter;
}

// 0x10006270 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CDateTimeFormatter::Register();
}

// 0x10006280 mktime / 0x100062a0 localtime: the VC9 time.inl inline wrappers over _mktime64 /
// _localtime64 (64-bit time_t), emitted out of line by the unoptimised build. v143's <time.h>
// provides the same 64-bit inlines, so they are not reproduced here.

// 0x100062c0 bool __cdecl addFormat(char const *, char * &, unsigned int, char const *, int, bool)
static bool addFormat(const char* begin, char*& buf, unsigned int size, const char* format, int num, bool upper)
{
    char addbuf[32];
    _snprintf(addbuf, sizeof(addbuf), format, num);
    return add(begin, buf, size, addbuf, upper);
}

// 0x10006320 bool __cdecl StringToDateTime(char const *, struct tm *)
// InputStringType 1 ("time_t"): decimal seconds since 1970 (atol, so at most 2^31-1; LONG_MAX,
// atol's overflow value, is rejected), converted with localtime (host time zone).
static bool StringToDateTime(const char* t, struct tm* tm)
{
    time_t time = atol(t);
    if (time == 0x7FFFFFFF)
        return false;
    *tm = *localtime(&time);
    if (tm->tm_sec < 0 || tm->tm_sec > 59) return false;
    if (tm->tm_min < 0 || tm->tm_min > 59) return false;
    if (tm->tm_hour < 0 || tm->tm_hour > 23) return false;
    if (tm->tm_mday < 1 || tm->tm_mday > 31) return false;
    if (tm->tm_mon < 0 || tm->tm_mon > 11) return false;
    if (tm->tm_year < 0 || tm->tm_year > 138) return false;
    return true;
}

// 0x10006400 bool __cdecl StringToDateTime(char const *, char const *, struct tm *)
// InputStringType 0 ("string"): fields located by the position of YYYY, MM, DD, hh, tt, mm, ss
// in the format. Missing fields default to 1900-01-01 00:00:00. Range check, then mktime to fill
// tm_wday/tm_yday (its result, including failure, is ignored).
static bool StringToDateTime(const char* t, const char* fmt, struct tm* tm)
{
    int year = extract_(t, fmt, "YYYY", 1900);
    int month = extract_(t, fmt, "MM", 1);
    int day = extract_(t, fmt, "DD", 1);
    int hour = extract_ampm(t, fmt, "tt", extract_(t, fmt, "hh", 0));
    int min = extract_(t, fmt, "mm", 0);
    int sec = extract_(t, fmt, "ss", 0);
    tm->tm_sec = sec;
    tm->tm_min = min;
    tm->tm_hour = hour;
    tm->tm_mday = day;
    tm->tm_mon = month - 1;
    tm->tm_year = year - 1900;
    tm->tm_wday = 0;
    tm->tm_yday = 0;
    tm->tm_isdst = -1;
    if (tm->tm_sec < 0 || tm->tm_sec > 59) return false;
    if (tm->tm_min < 0 || tm->tm_min > 59) return false;
    if (tm->tm_hour < 0 || tm->tm_hour > 23) return false;
    if (tm->tm_mday < 1 || tm->tm_mday > 31) return false;
    if (tm->tm_mon < 0 || tm->tm_mon > 11) return false;
    if (tm->tm_year < 0 || tm->tm_year > 138) return false;
    mktime(tm);
    return true;
}

// 0x100065c0 unsigned int __cdecl my_strftime(char *, unsigned int, char const *, struct tm const *)
// TWC's English strftime. A '%' switches into token mode, which stays on after each token
// ("%ip" = hour then am/pm); an unknown character leaves it and is copied literally. 'u' sets
// upper-case output for the following tokens until the next fresh '%'. Returns begin - buf.
static unsigned int my_strftime(char* buf, unsigned int size, const char* format, const struct tm* tm)
{
    char* begin = buf;
    bool upper = false;
    bool informat = false;
    while (*format != 0)
    {
        if (informat || *format == '%')
        {
            if (!informat)
            {
                informat = true;
                upper = false;
                format++;
            }
            switch (*format)
            {
            case 0:
            case '%':
                goto literal;       // token mode stays on; a terminator after '%' is copied and skipped
            case 'A':
                if (tm->tm_wday < 0 || tm->tm_wday > 6)
                    return 0;
                if (!add(begin, buf, size, days[tm->tm_wday], upper))
                    return (unsigned int)-1;
                break;
            case 'B':
                if (tm->tm_mon < 0 || tm->tm_mon > 11)
                    return 0;
                if (!add(begin, buf, size, months[tm->tm_mon], upper))
                    return (unsigned int)-1;
                break;
            case 'H':
                if (!addFormat(begin, buf, size, "%02d", tm->tm_hour, upper))
                    return (unsigned int)-1;
                break;
            case 'I':
                if (!(tm->tm_hour % 12 ? addFormat(begin, buf, size, "%02d", tm->tm_hour % 12, upper)
                                       : addFormat(begin, buf, size, "%02d", 12, upper)))
                    return (unsigned int)-1;
                break;
            case 'M':
                if (!addFormat(begin, buf, size, "%02d", tm->tm_min, upper))
                    return (unsigned int)-1;
                break;
            case 'S':
                if (!addFormat(begin, buf, size, "%02d", tm->tm_sec, upper))
                    return (unsigned int)-1;
                break;
            case 'X':
            {
                unsigned int expresult = my_strftime(buf, size - (begin - buf), "%H:%M:%S", tm);
                if (expresult == 0)
                    return (unsigned int)-1;
                buf += expresult;
                break;
            }
            case 'Y':
                if (!addFormat(begin, buf, size, "%d", tm->tm_year + 1900, upper))
                    return (unsigned int)-1;
                break;
            case 'a':
                if (tm->tm_wday < 0 || tm->tm_wday > 6)
                    return 0;
                if (!add(begin, buf, size, adays[tm->tm_wday], upper))
                    return (unsigned int)-1;
                break;
            case 'b':
                if (tm->tm_mon < 0 || tm->tm_mon > 11)
                    return 0;
                if (!add(begin, buf, size, amonths[tm->tm_mon], upper))
                    return (unsigned int)-1;
                break;
            case 'c':
            {
                unsigned int expresult = upper
                    ? my_strftime(buf, size - (begin - buf), "%ua %ub %d %H:%M:%S %Y", tm)
                    : my_strftime(buf, size - (begin - buf), "%a %b %d %H:%M:%S %Y", tm);
                if (expresult == 0)
                    return (unsigned int)-1;
                buf += expresult;
                break;
            }
            case 'd':
                if (!addFormat(begin, buf, size, "%02d", tm->tm_mday, upper))
                    return (unsigned int)-1;
                break;
            case 'e':
                if (!addFormat(begin, buf, size, "%d", tm->tm_mday, upper))
                    return (unsigned int)-1;
                break;
            case 'i':
                if (!(tm->tm_hour % 12 ? addFormat(begin, buf, size, "%d", tm->tm_hour % 12, upper)
                                       : addFormat(begin, buf, size, "%d", 12, upper)))
                    return (unsigned int)-1;
                break;
            case 'm':
                if (!addFormat(begin, buf, size, "%02d", tm->tm_mon + 1, upper))
                    return (unsigned int)-1;
                break;
            case 'p':
                if (!add(begin, buf, size, am_pm[tm->tm_hour >= 12], upper))
                    return (unsigned int)-1;
                break;
            case 'q':
                if (!add(begin, buf, size, am_pm_short[tm->tm_hour >= 12], upper))
                    return (unsigned int)-1;
                break;
            case 'u':
                upper = true;
                informat = true;
                break;
            case 'x':
            {
                unsigned int expresult = my_strftime(buf, size - (begin - buf), "%m/%d/%y", tm);
                if (expresult == 0)
                    return (unsigned int)-1;
                buf += expresult;
                break;
            }
            case 'y':
                if (!addFormat(begin, buf, size, "%02d", tm->tm_year % 100, upper))
                    return (unsigned int)-1;
                break;
            default:
                informat = false;
                goto literal;
            }
        }
        else
        {
        literal:
            if (size == begin - buf)
                return (unsigned int)-1;
            *buf++ = *format;
        }
        format++;
    }
    return begin - buf;
}

// 0x10006d30 private: bool __thiscall CDateTimeFormatter::Rebuild(void)
// Formats the current parameters and writes the result to the Text geometry (an empty string when
// parsing or formatting fails). The try/catch(...) is in the original (EH state at 0x10007013,
// handler 0x10006ecd clears the text and the result).
// INFERRED: /EHsc as in this build; with /EHa the handler would also catch access violations
// (e.g. localtime returning NULL); the EH tables alone do not tell the two apart.
//
// DEVIATION (layout): my_strftime moves its output pointer back by the length of every %c/%x/%X
// expansion, so characters that follow such a token are written *before* value[]. In the original
// frame (ebp-0x118 = value) the 0x28 bytes below value are `result` (ebp-0x119), padding and the
// local struct tm (ebp-0x140..-0x11c), all dead or rewritten after formatting; the text read from
// value[0] is therefore well defined as long as the back-step stays within 0x28 bytes (beyond that
// the original overwrites the saved `this` at ebp-0x144). v143 lays the frame out differently, so
// the same 0x28 bytes are reserved explicitly in front of value[] to keep the visible text equal.
bool CDateTimeFormatter::Rebuild()
{
    bool result = false;
    struct { char underflow[0x28]; char value[256]; } frame;
    char* value = frame.value;
    memset(frame.value, 0, sizeof(frame.value));      // original: char value[256] = "";
    try
    {
        if ((InputString != NULL && *InputString != 0) ||
            (InputStringFormat != NULL && *InputStringFormat != 0) ||
            (OutputFormatStr != NULL && *OutputFormatStr != 0))
        {
            struct tm tm;
            if (InputStringType == 0)
            {
                unsigned int len;
                if (StringToDateTime(InputString, InputStringFormat, &tm) &&
                    (len = my_strftime(value, 256, OutputFormatStr, &tm)) > 0)
                    result = true;
                else
                    value[0] = 0;
            }
            else
            {
                unsigned int len;
                if (StringToDateTime(InputString, &tm) &&
                    (len = my_strftime(value, 256, OutputFormatStr, &tm)) > 0)
                    result = true;
                else
                    value[0] = 0;
            }
        }
    }
    catch (...)
    {
        value[0] = 0;
        result = false;
    }
    if (!SetText(value))
        result = false;
    return result;
}

// 0x10006f40 public: void __thiscall CDateTimeFormatter::OnChanged(int)
void CDateTimeFormatter::OnChanged(int iVarID)
{
    Rebuild();
}

// 0x10006f60 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CDateTimeFormatter*>(pData)->OnChanged(iVarID);
}
