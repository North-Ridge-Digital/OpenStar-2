// imagesmooth2.h - public interface of imagesmooth2.dll (TWC IntelliStar 2, build 7.1.0.19781).
//
// Reconstructed from E:\Program Files (x86)\TWC\i2\imagesmooth2.dll (VC9, /O-less Release,
// PDB path D:\buildsrc\tags\7.1.0-release\selibs\src\imagesmooth2\Release\imagesmooth2.pdb).
// Class names, member-function names, parameter types, access and constness come from the
// 38 decorated exports; field offsets come from the disassembly (addresses in the comments).
// Field names are INFERRED (the binary carries no field names).
//
// Both classes are exported whole (__declspec(dllexport) on the class), as in the original:
// every member function, plus the compiler-generated Smooth_Image copy constructor /
// copy assignment and colorValues copy assignment, appears in the export table.

#pragma once

#include <windows.h>
#include <map>

#ifdef IMAGESMOOTH2_EXPORTS
#define IMAGESMOOTH2_API __declspec(dllexport)
#else
#define IMAGESMOOTH2_API __declspec(dllimport)
#endif

#pragma warning(push)
#pragma warning(disable : 4251) // std::map members of an exported class (as in the original)

// The original public header pulled in tinyxml2.h: SmoothInterface.dll's metadata carries
// the tinyxml2 native types (XMLElement, XMLDocument, MemPoolT<36/44/48/52>, ...).
#include "../../third_party/tinyxml2/tinyxml2.h"

// Precipitation type of a palette entry and index of the score accumulators.
// The enum exists in the original (SmoothInterface.dll metadata carries a native enum
// PRECIP_TYPES); enumerator names are INFERRED, values follow the switch statements in
// Smooth_Image::init (0x100021F0) / replace_colors (0x10002700) and the managed
// imagesmooth2.PrecipitationTypes enum (None=0, Rain=1, Mix=2, Snow=3, Total=4).
enum PRECIP_TYPES
{
    PRECIP_NONE  = 0,
    PRECIP_RAIN  = 1,
    PRECIP_MIX   = 2,
    PRECIP_SNOW  = 3,
    PRECIP_TOTAL = 4
};

// One palette entry, 16 bytes (stride 0x10 in colorValues::loadPrecipColors 0x100014B0).
struct color_values
{
    int           index;      // +0x00 intensity index 0..18 within its precipitation type
    int           precipType; // +0x04 PRECIP_TYPES
    unsigned char red;        // +0x08
    unsigned char green;      // +0x09
    unsigned char blue;       // +0x0A
    int           score;      // +0x0C score added per output pixel (replace_colors)
};

// Working pixel, 8 bytes (rows of 8*width bytes allocated in Smooth_Image::init).
struct Pixel_Color_Type
{
    unsigned int value; // +0 intensity index; compared unsigned (replace_colors, drop_shadow_imp)
    int          type;  // +4 PRECIP_TYPES; compared signed (type_blur)
};

// Singleton holding the input and output palettes (73 entries each), loaded from
// c:/Program Files/TWC/i2/Managed/Config/ColorValues.xml.  sizeof == 0x14 (operator new(0x14)
// in instance() 0x10001080).
class IMAGESMOOTH2_API colorValues
{
public:
    ~colorValues();
    static colorValues* instance();
    color_values* getInputColors();
    color_values* getOutputColors();
    int getColorCount() const;
    int loadColorValuesIfChanged();

protected:
    colorValues();
    int initializeDefaultInputColors();
    int initializeDefaultOutputColors();
    int loadColorValues();
    __int64 getDiffInTicks(_FILETIME* from, _FILETIME* to);
    int getColorValue(char* name, tinyxml2::XMLElement* color);
    int getNumericValue(char* name, tinyxml2::XMLElement* color, int defaultValue);
    void loadPrecipColors(tinyxml2::XMLElement* root, char* listName, color_values* colors,
                          char* precipName, int& next);
    void loadColorList(tinyxml2::XMLElement* root, char* listName, color_values* colors);

private:
    // Declared, never defined: the original exports no colorValues copy constructor
    // (only the implicit copy assignment ??4colorValues@@QAEAAV0@ABV0@@Z at 0x10001040).
    // INFERRED: a private undefined copy constructor (usual singleton idiom).
    colorValues(const colorValues&);

    FILETIME m_creationTime;  // +0x00 last seen creation time of the XML file
    FILETIME m_lastWriteTime; // +0x08 last seen write time of the XML file
    int      m_colorCount;    // +0x10 min(input count, output count) = 73
};

// Layout helpers: the VC9 std::map in this build is 32 bytes and its iterator 8 bytes
// (offsets 0x64/0x94/0xB4/0xD4/0xF4/0x254 and 0x84/0x8C/0x274).  The VC143 types are
// smaller; the padding keeps every field of Smooth_Image at its original offset and
// sizeof(Smooth_Image) == 0x27C (operator new(0x27C) in Create 0x10001F70).
template <class T, unsigned Size>
struct Padded
{
    T    v;
    char pad[Size - sizeof(T)];
};

// Key types INFERRED: the original instantiates two different map types (insert helpers
// 0x10004C80 / 0x10005150, find helpers 0x10004E50 / 0x10005320).  Both hold 32-bit keys.
typedef std::map<int, int>          ColorKeyMap;   // 0x00RRGGBB-style key -> int
typedef std::map<unsigned int, int> IndexColorMap; // intensity index -> output colour

class IMAGESMOOTH2_API Smooth_Image
{
public:
    static Smooth_Image* Create(unsigned char* image, short width, short height, short radius,
                                short scale, float round, short dropShadow, short gaussian,
                                bool useAltColors);
    static void Delete(Smooth_Image* image);
    static void Watch();
    static void Dump();

    unsigned char* process_image();
    const char* Error_Str() const;
    unsigned int GetPrecipitationScore(int type) const;
    unsigned int GetPrecipitationDensity(int type) const;

    // Copy constructor (0x100016C0) and copy assignment (0x100019D0) are compiler-generated
    // memberwise copies in the original and are left implicit here as well.

private:
    Smooth_Image(unsigned char* image, short width, short height, short radius, short scale,
                 float round, short dropShadow, short gaussian, bool useAltColors);
    ~Smooth_Image();

    const bool init();
    void replace_colors();
    const bool nearBorder(int x, int y, short width, short height, short border);
    const bool drop_shadow_imp();
    const bool fix_near_black();
    const bool gaussian_blur();
    const bool image_blur(Pixel_Color_Type** pixels);
    const bool type_blur(Pixel_Color_Type** pixels);
    void fill_pixel_expansion_table(unsigned char* table, short scale, bool alt);
    void fill_pixel_contraction_table(unsigned char* table, short scale, float round, bool alt);

    short  m_radius;          // +0x00
    short  m_scale;           // +0x02
    short  m_dropShadow;      // +0x04
    float  m_round;           // +0x08
    short  m_gaussian;        // +0x0C
    bool   m_useAltColors;    // +0x0E stored and copied, never read
    int    m_unused10;        // +0x10 zeroed in ctor, never read
    int    m_processed;       // +0x14 set to 1 by process_image, never read
    short  m_width;           // +0x18
    short  m_height;          // +0x1A
    // +0x1C..+0x2F: fields never initialised nor read by any exported function except the
    // memberwise copies.  INFERRED: leftovers of a TIFF reader/writer (see the Error_Str
    // table: "unable to get imagewidth", "unable to read scanline", ...).
    int    m_unused1C;        // +0x1C
    short  m_unused20;        // +0x20
    short  m_unused22;        // +0x22
    short  m_unused24;        // +0x24
    short  m_unused26;        // +0x26
    short  m_bytesPerPixel;   // +0x28 set to 4 in init
    short  m_unused2A;        // +0x2A zeroed in ctor
    int    m_unused2C;        // +0x2C
    int    m_unused30;        // +0x30 zeroed in ctor
    int    m_unused34;        // +0x34 zeroed in ctor
    float  m_unused38;        // +0x38 zeroed in ctor
    float  m_unused3C;        // +0x3C zeroed in ctor
    Pixel_Color_Type** m_pixels;   // +0x40 [height][width]
    unsigned char* m_expansion;    // +0x44 256-byte table: intensity index -> 0..255
    unsigned char* m_contraction;  // +0x48 256-byte table: 0..255 -> intensity index
    short  m_errorCode;       // +0x4C index into the Error_Str table, zeroed in ctor
    unsigned char* m_unused50;     // +0x50 zeroed in ctor, delete[]d in dtor
    unsigned char* m_input;        // +0x54 caller's 32-bpp B,G,R,X image (not owned)
    unsigned char* m_output;       // +0x58 32-bpp B,G,R,A result (owned)
    color_values* m_inputColors;   // +0x5C
    color_values* m_outputColors;  // +0x60
    Padded<ColorKeyMap, 32>   m_typeMap;  // +0x64 input colour -> PRECIP_TYPES
    Padded<ColorKeyMap::iterator, 8>   m_typeIter;   // +0x84
    Padded<IndexColorMap::iterator, 8> m_outIter;    // +0x8C
    Padded<IndexColorMap, 32> m_rainOut;  // +0x94 index -> output colour, rain
    Padded<IndexColorMap, 32> m_snowOut;  // +0xB4 snow
    Padded<IndexColorMap, 32> m_mixOut;   // +0xD4 mix
    Padded<IndexColorMap, 32> m_noneOut;  // +0xF4 no precipitation
    int    m_scores[4][19];   // +0x114 score per [PRECIP_TYPES][index]
    unsigned int m_precipScore[4]; // +0x244 accumulated score per PRECIP_TYPES
    Padded<ColorKeyMap, 32>   m_indexMap; // +0x254 input colour -> intensity index
    Padded<ColorKeyMap::iterator, 8>   m_indexIter;  // +0x274
};

#pragma warning(pop)
