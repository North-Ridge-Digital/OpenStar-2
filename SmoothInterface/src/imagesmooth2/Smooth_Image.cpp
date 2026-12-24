// Smooth_Image.cpp - radar image smoothing of imagesmooth2.dll.
// Addresses refer to E:\Program Files (x86)\TWC\i2\imagesmooth2.dll (image base 0x10000000).
//
// The original is an unoptimised VC9 build that uses x87 code with the default 53-bit
// precision control.  Every floating-point expression below is written with the operand
// types of the original instruction sequence (int -> double via fild, float operands
// widened, float locals rounded on store, truncating conversions), so an SSE2 build gives
// the same results.  See docs/algorithm.md.

#include "imagesmooth2.h"

#include <math.h>
#include <string.h>

// 0x10013240: 28 fixed-size (100 byte) messages indexed by m_errorCode.  Nothing in this
// DLL ever sets m_errorCode to anything but 0.
static const char s_errorStrings[28][100] = {
    "unable to open input file",
    "unable to open output file",
    "unable to get imagewidth",
    "unable to get imagelength",
    "unable to get bitspersample",
    "unable to get compression",
    "unable to get sample per pixel",
    "unable to get photmetric",
    "unable to get xresolution",
    "unable to get yresolution",
    "unable to get resolutionunit",
    "unable to get planarconfig",
    "unable to get rowsperstrip",
    "unable to get stripoffsets",
    "unable to set imagewidth",
    "unable to set imagelength",
    "unable to set bitspersample",
    "unable to set compression",
    "unable to set sample per pixel",
    "unable to set photmetric",
    "unable to set planarconfig",
    "unable to set xresolution",
    "unable to set yresolution",
    "unable to set resolutionunit",
    "unable to set rowsperstrip",
    "unable to set stripoffsets",
    "unable to read scanline",
    "unable to write scanline",
};

static_assert(sizeof(Pixel_Color_Type) == 8, "Pixel_Color_Type layout");
static_assert(sizeof(color_values) == 16, "color_values layout");

// 0x10004A70 (not exported; name INFERRED): float square, rounded to float on return.
static float square(float v)
{
    float r = v * v;
    return r;
}

// 0x100049B0 (not exported; name INFERRED): copy column x of a width*height byte image.
static void get_column(int x, unsigned char* image, int width, int height, unsigned char* column)
{
    unsigned char* p = image + x;
    for (int i = 0; i < height; ++i)
    {
        *column++ = *p;
        p += width;
    }
}

// 0x10004A10 (not exported; name INFERRED): store column x of a width*height byte image.
static void put_column(int x, unsigned char* image, int width, int height, unsigned char* column)
{
    unsigned char* p = image + x;
    for (int i = 0; i < height; ++i)
    {
        *p = *column++;
        p += width;
    }
}

// 0x10001D80
Smooth_Image::Smooth_Image(unsigned char* image, short width, short height, short radius, short scale,
                           float round, short dropShadow, short gaussian, bool useAltColors)
{
    m_radius = radius;
    m_scale = scale;
    m_dropShadow = dropShadow;
    m_round = round;
    m_gaussian = gaussian;
    m_useAltColors = useAltColors;
    m_width = width;
    m_height = height;
    m_input = image;
    m_unused34 = 0;
    m_unused30 = 0;
    m_errorCode = 0;
    m_processed = 0;
    m_unused10 = 0;
    m_pixels = 0;
    m_unused50 = 0;
    m_unused3C = 0.0f;
    m_unused38 = 0.0f;
    m_unused2A = 0;
    m_expansion = 0;
    m_contraction = 0;
    m_output = 0;
}

// 0x10001F30
const char* Smooth_Image::Error_Str() const
{
    return s_errorStrings[m_errorCode];
}

// 0x10001F50
void Smooth_Image::Watch()
{
}

// 0x10001F60
void Smooth_Image::Dump()
{
}

// 0x10001F70
Smooth_Image* Smooth_Image::Create(unsigned char* image, short width, short height, short radius,
                                   short scale, float round, short dropShadow, short gaussian,
                                   bool useAltColors)
{
    return new Smooth_Image(image, width, height, radius, scale, round, dropShadow, gaussian,
                            useAltColors);
}

// 0x10002020 (scalar deleting destructor 0x10004980)
void Smooth_Image::Delete(Smooth_Image* image)
{
    if (image != 0)
        delete image;
}

// 0x10002090
Smooth_Image::~Smooth_Image()
{
    delete[] m_expansion;
    delete[] m_contraction;
    delete[] m_unused50;
    if (m_pixels != 0)
    {
        for (int i = 0; i < m_height; ++i)
            delete[] m_pixels[i];
        delete[] m_pixels;
    }
    delete[] m_output;
}

// 0x100021F0
// Builds the colour lookup maps and the score table from the palettes, allocates the pixel
// rows and the two intensity tables.  Called by every process_image() (allocations of a
// previous call leak, maps keep their first entries: map::insert never overwrites).
const bool Smooth_Image::init()
{
    m_inputColors = colorValues::instance()->getInputColors();
    m_outputColors = colorValues::instance()->getOutputColors();

    for (int i = 0; i < 73; ++i)
    {
        int inKey = 0;
        inKey |= m_inputColors[i].blue << 16;
        inKey |= m_inputColors[i].green << 8;
        inKey |= m_inputColors[i].red;
        int outColor = 0;
        outColor |= m_outputColors[i].blue << 16;
        outColor |= m_outputColors[i].green << 8;
        outColor |= m_outputColors[i].red;

        m_indexMap.v.insert(ColorKeyMap::value_type(inKey, m_inputColors[i].index));
        m_typeMap.v.insert(ColorKeyMap::value_type(inKey, m_inputColors[i].precipType));

        // The output colour is filed under the *input* entry's index and type.
        switch (m_inputColors[i].precipType)
        {
        case PRECIP_RAIN:
            m_rainOut.v.insert(IndexColorMap::value_type(m_inputColors[i].index, outColor));
            break;
        case PRECIP_MIX:
            m_mixOut.v.insert(IndexColorMap::value_type(m_inputColors[i].index, outColor));
            break;
        case PRECIP_SNOW:
            m_snowOut.v.insert(IndexColorMap::value_type(m_inputColors[i].index, outColor));
            break;
        case PRECIP_NONE:
            m_noneOut.v.insert(IndexColorMap::value_type(m_inputColors[i].index, outColor));
            break;
        }
    }

    m_bytesPerPixel = 4;
    m_pixels = new Pixel_Color_Type*[m_height];
    for (int i = 0; i < m_height; ++i)
        m_pixels[i] = new Pixel_Color_Type[m_width];

    m_expansion = new unsigned char[256];   // only 256/scale entries get filled
    m_contraction = new unsigned char[256];
    fill_pixel_expansion_table(m_expansion, m_scale, false);
    fill_pixel_contraction_table(m_contraction, m_scale, m_round, false);

    memset(m_scores, 0, sizeof(m_scores));
    color_values* out = colorValues::instance()->getOutputColors();
    int count = colorValues::instance()->getColorCount();
    for (int i = 0; i < count; ++i, ++out)
        m_scores[out->precipType][out->index] = out->score;

    memset(m_precipScore, 0, sizeof(m_precipScore));
    return true;
}

// 0x10002700
// Converts the pixel array to the 32-bpp output image and accumulates the scores.
void Smooth_Image::replace_colors()
{
    for (int i = 0; i < m_height; ++i)
    {
        unsigned char* row = m_output + 4 * i * m_width;
        memset(row, 0, 4 * m_width);
        for (int j = 0; j < m_width; ++j)
        {
            int color = 0;
            Pixel_Color_Type& p = m_pixels[i][j];
            p.value = p.value <= 18 ? p.value : 18;

            IndexColorMap* out = 0;
            switch (p.type)
            {
            case PRECIP_NONE: out = &m_noneOut.v; break;
            case PRECIP_RAIN: out = &m_rainOut.v; break;
            case PRECIP_MIX:  out = &m_mixOut.v;  break;
            case PRECIP_SNOW: out = &m_snowOut.v; break;
            default: break;
            }
            if (out != 0)
            {
                m_outIter.v = out->find(p.value);
                if (m_outIter.v != out->end())
                {
                    // No-precipitation pixels are not scored (m_precipScore[0] stays 0).
                    if (p.type != PRECIP_NONE)
                        m_precipScore[p.type] += m_scores[p.type][p.value];
                    color = m_outIter.v->second;
                    row[4 * j] = (unsigned char)(color >> 16);
                    row[4 * j + 1] = (unsigned char)((color >> 8) & 0xFF);
                    row[4 * j + 2] = (unsigned char)(color & 0xFF);
                }
            }

            row[4 * j + 3] = color != 0 ? 0xFF : 0;

            // Grey (20,20,20) "no precipitation" pixels are cleared when nearBorder() says
            // so - which, because of the defect in nearBorder, is everywhere whenever
            // (radius & 0xFF) != 0.
            if (row[4 * j] == 20 && row[4 * j + 1] == 20 && row[4 * j + 2] == 20 &&
                nearBorder(j, i, m_width, m_height, m_radius))
            {
                row[4 * j] = 0;
                row[4 * j + 1] = 0;
                row[4 * j + 2] = 0;
                row[4 * j + 3] = 0;
            }
        }
    }
}

// 0x10002C20
// Input: width*height pixels of 4 bytes, byte 0 = blue, 1 = green, 2 = red, byte 3 ignored.
// Output: a new width*height*4 buffer (owned by the object, freed by Delete).
unsigned char* Smooth_Image::process_image()
{
    if (!init())
        return 0;

    m_output = new unsigned char[m_height * m_width * 4];
    int width = m_width;
    m_processed = 1;
    for (int i = 0; i < m_height; ++i)
    {
        int k = 0;
        unsigned char* row = m_input + 4 * (m_width * i);
        for (int j = 0; j < m_width && k < width; ++j, ++k)
        {
            int key = 0;
            if (m_bytesPerPixel != 4)
                continue;
            key |= row[4 * j] << 16;
            key |= row[4 * j + 1] << 8;
            key |= row[4 * j + 2];
            if (key <= 0)
            {
                m_pixels[i][j].value = 0;
                m_pixels[i][j].type = 0;
                continue;
            }
            m_indexIter.v = m_indexMap.v.find(key);
            if (m_indexIter.v != m_indexMap.v.end())
                m_pixels[i][j].value = m_indexIter.v->second;
            else
                m_pixels[i][j].value = 0;

            m_typeIter.v = m_typeMap.v.find(key);
            if (m_typeIter.v != m_typeMap.v.end())
                m_pixels[i][j].type = m_typeIter.v->second;
            else
                m_pixels[i][j].type = 0;
        }
    }

    image_blur(m_pixels);
    fix_near_black();
    type_blur(m_pixels);
    if (m_gaussian != 0)
        gaussian_blur();
    if (m_dropShadow != 0)
        drop_shadow_imp();
    replace_colors();
    return m_output;
}

// 0x10002F10
// Defect reproduced: the original has no final `return false`.  When none of the four tests
// hits, the function returns with AL still holding the low byte of `border` (loaded by
// `movsx eax, [border]` at 0x10002F35), so the result is (border & 0xFF) != 0.
const bool Smooth_Image::nearBorder(int x, int y, short width, short height, short border)
{
    if (x < border)
        return true;
    if (y < border)
        return true;
    if (x > width - border)
        return true;
    if (y > height - border)
        return true;
    return (unsigned char)border != 0;
}

// 0x10002F60
// Every pixel with value > 1 marks the dropShadow pixels down-right of it with value 1 if
// they are empty.  Raster order, so marks cascade.
const bool Smooth_Image::drop_shadow_imp()
{
    for (int i = 0; i < m_height; ++i)
    {
        for (int j = 0; j < m_width; ++j)
        {
            for (int k = 0; k < m_dropShadow; ++k)
            {
                if (m_pixels[i][j].value > 1)
                {
                    int y = i + k + 1;
                    int x = j + k + 1;
                    if (y < m_height && x < m_width)
                        m_pixels[y][x].value = m_pixels[y][x].value != 0 ? m_pixels[y][x].value : 1;
                }
            }
        }
    }
    return true;
}

// 0x10003080 - value 1 becomes 0.
const bool Smooth_Image::fix_near_black()
{
    for (int i = 0; i < m_height; ++i)
        for (int j = 0; j < m_width; ++j)
            m_pixels[i][j].value = m_pixels[i][j].value == 1 ? 0 : m_pixels[i][j].value;
    return true;
}

// 0x10003120
// Weighted mode filter: every pixel at least 7 pixels inside the image gets the value with
// the largest kernel-weighted count in its 15x15 neighbourhood (ties: lowest value); every
// other pixel becomes 0.  Values index a 73-entry histogram without a bound check.
const bool Smooth_Image::gaussian_blur()
{
    static const int kernelInit[15 * 15] = {
        2,  2,  3,  4,  5,  5,  6,  6,  6,  5,  5,  4,  3,  2,  2,
        2,  3,  4,  5,  7,  7,  8,  8,  8,  7,  7,  5,  4,  3,  2,
        3,  4,  6,  7,  9, 10, 10, 11, 10, 10,  9,  7,  6,  4,  3,
        4,  5,  7,  9, 10, 12, 13, 13, 13, 12, 10,  9,  7,  5,  4,
        5,  7,  9, 11, 13, 14, 15, 16, 15, 14, 13, 11,  9,  7,  5,
        5,  7, 10, 12, 14, 16, 17, 18, 17, 16, 14, 12, 10,  7,  5,
        6,  8, 10, 13, 15, 17, 19, 19, 19, 17, 15, 13, 10,  8,  6,
        6,  8, 11, 13, 16, 18, 19, 20, 19, 18, 16, 13, 11,  8,  6,
        6,  8, 10, 13, 15, 17, 19, 19, 19, 17, 15, 13, 10,  8,  6,
        5,  7, 10, 12, 14, 16, 17, 18, 17, 16, 14, 12, 10,  7,  5,
        5,  7,  9, 11, 13, 14, 15, 16, 15, 14, 13, 11,  9,  7,  5,
        4,  5,  7,  9, 10, 12, 13, 13, 13, 12, 10,  9,  7,  5,  4,
        3,  4,  6,  7,  9, 10, 10, 11, 10, 10,  9,  7,  6,  4,  3,
        2,  3,  4,  5,  7,  7,  8,  8,  8,  7,  7,  5,  4,  3,  2,
        2,  2,  3,  4,  5,  5,  6,  6,  6,  5,  5,  4,  3,  2,  2,
    };
    // The original builds the kernel in a stack array (227 dwords, 225 used) on every call.
    int kernel[15 * 15];
    memcpy(kernel, kernelInit, sizeof(kernel));
    int histogram[75]; // 75 dwords in the frame, 73 cleared and scanned

    unsigned int* unusedRow = new unsigned int[m_width]; // allocated and freed, never used
    unsigned int** copy = new unsigned int*[m_height];
    for (int i = 0; i < m_height; ++i)
        copy[i] = new unsigned int[m_width];
    for (int i = 0; i < m_height; ++i)
    {
        for (int j = 0; j < m_width; ++j)
        {
            copy[i][j] = m_pixels[i][j].value;
            m_pixels[i][j].value = 0;
        }
    }

    int cols = m_width - 14;
    int rows = m_height - 14;
    for (int m = 0; m < rows; ++m)
    {
        for (int n = 0; n < cols; ++n)
        {
            for (int h = 0; h < 73; ++h)
                histogram[h] = 0;
            int best = 0;
            int bestWeight = 0;
            for (int y = 0; y < 15; ++y)
                for (int x = 0; x < 15; ++x)
                    histogram[copy[y + m][x + n]] += kernel[15 * y + x];
            for (int h = 0; h < 73; ++h)
            {
                if (histogram[h] > bestWeight)
                {
                    best = h;
                    bestWeight = histogram[h];
                }
            }
            m_pixels[m + 7][n + 7].value = best;
        }
    }

    delete[] unusedRow;
    for (int i = 0; i < m_height; ++i)
        delete[] copy[i];
    delete[] copy;
    return true;
}

// Triangle filter of radius r over one line of `length` bytes (the inner loop of
// image_blur, written out twice in the original: rows at 0x10003F82, columns at 0x100041B5).
// The running-sum code is kept exactly, including its extent: outputs are written to
// positions r .. length-2r-1 only; dst bytes outside that range are left untouched, and for
// r == 0 the last slope update reads src[length] (one byte past the line; the value is
// never used).  Positions are indices here instead of the original's pointers.
static void triangle_line(const unsigned char* src, unsigned char* dst, int length, int r, int bias,
                          int divisor)
{
    int center = r;
    int left = center - 1;
    int right = center + 1;
    int sum = bias + (r + 1) * src[center];
    int slope = -src[center];
    for (int k = r; k > 0; --k)
    {
        slope = slope - src[left] + src[right];
        sum += k * src[left--];
        sum += k * src[right++];
    }
    slope += src[right];
    int out = r;
    dst[out++] = (unsigned char)(sum / divisor);
    ++left;
    ++right;
    ++center;
    int end = length - r;
    while (center < end && right <= end)
    {
        sum += slope;
        dst[out++] = (unsigned char)(sum / divisor);
        slope += src[left++] - 2 * src[center++] + src[right++];
    }
}

// 0x10003E50
// Separable triangle blur of the intensities (mapped through m_expansion), written back
// through m_contraction.  The column pass uses an output buffer that is never initialised,
// so its first `radius` and last 2*`radius` entries (rows) carry whatever the heap block
// contained; this is reproduced (see docs/algorithm.md, "uninitialised rows").
const bool Smooth_Image::image_blur(Pixel_Color_Type** pixels)
{
    int divisor = (m_radius + 1) * (m_radius + 1);
    int bias = (int)((double)divisor * (double)m_round);

    unsigned char* image = new unsigned char[m_height * m_width];
    memset(image, 0, m_height * m_width);

    unsigned char* line = new unsigned char[m_width];
    for (int i = 0; i < m_height; ++i)
    {
        unsigned char* dst = image + i * m_width;
        for (int j = 0; j < m_width; ++j)
            line[j] = m_expansion[pixels[i][j].value];
        triangle_line(line, dst, m_width, m_radius, bias, divisor);
    }
    delete[] line;

    unsigned char* column = new unsigned char[m_height];
    unsigned char* blurred = new unsigned char[m_height]; // not initialised (original)
    for (int x = 0; x < m_width; ++x)
    {
        get_column(x, image, m_width, m_height, column);
        triangle_line(column, blurred, m_height, m_radius, bias, divisor);
        put_column(x, image, m_width, m_height, blurred);
    }
    delete[] column;
    delete[] blurred;

    int n = 0;
    for (int i = 0; i < m_height; ++i)
        for (int j = 0; j < m_width; ++j)
            pixels[i][j].value = m_contraction[image[n++]];
    delete[] image;
    return true;
}

// 0x10004440
// Every pixel at least 4 inside the top/left and 5 inside the bottom/right edge gets the
// rounded mean of the positive types in the 9x9 window whose top-left corner is 4 up/left.
const bool Smooth_Image::type_blur(Pixel_Color_Type** pixels)
{
    int cols = m_width - 8;
    int rows = m_height - 8;
    int* unusedRow = new int[m_width]; // allocated and freed, never used
    int** types = new int*[m_height];
    for (int i = 0; i < m_height; ++i)
        types[i] = new int[m_width];
    for (int i = 0; i < m_height; ++i)
        for (int j = 0; j < m_width; ++j)
            types[i][j] = pixels[i][j].type;

    for (int m = 0; m < rows; ++m)
    {
        for (int n = 0; n < cols; ++n)
        {
            float count = 0.0f;
            float total = 0.0f;
            for (int y = m; y < m + 9; ++y)
            {
                for (int x = n; x < n + 9; ++x)
                {
                    if (types[y][x] > 0)
                    {
                        total = (float)((double)types[y][x] + (double)total);
                        count = (float)((double)count + 1.0);
                    }
                }
            }
            if (total > 0.0 && count > 0.0)
                pixels[m + 4][n + 4].type = (int)((double)total / (double)count + 0.5);
        }
    }

    delete[] unusedRow;
    for (int i = 0; i < m_height; ++i)
        delete[] types[i];
    delete[] types;
    return true;
}

// 0x100046F0
// Maps intensity index i (0 .. 256/scale-1) to 0..255 on a quadratic curve:
//   t = 1 + 2*i/(n-1);  table[i] = (t*t - 1)/8 * 255 + 0.4   (truncated)
// Entries n..255 are not written (the buffer is uninitialised).
void Smooth_Image::fill_pixel_expansion_table(unsigned char* table, short scale, bool alt)
{
    unsigned char n = (unsigned char)(256 / scale);
    if (alt)
    {
        for (int i = 0; i < n; ++i)
            table[i] = (unsigned char)(i * scale);
    }
    else
    {
        for (int i = 0; i < n; ++i)
        {
            float t = (float)((double)i / (double)(n - 1) * 2.0 + 1.0);
            float t2 = square(t);
            table[i] = (unsigned char)(int)(((double)t2 - 1.0) / 8.0 * 255.0 + 0.4);
        }
    }
}

// 0x100047D0
// Inverse of the expansion curve, plus `round`:
//   table[0] = 0;  table[v] = (sqrt(8v/255 + 1) - 1)/2 * (n-1) + round   (truncated)
void Smooth_Image::fill_pixel_contraction_table(unsigned char* table, short scale, float round, bool alt)
{
    if (alt)
    {
        int bias = (int)((double)scale * (double)round);
        for (int i = 0; i < 256; ++i)
            table[i] = (unsigned char)((i + bias) / scale);
    }
    else
    {
        unsigned char n = (unsigned char)(256 / scale);
        table[0] = 0;
        for (int i = 1; i < 256; ++i)
            table[i] = (unsigned char)(int)((sqrt((double)(8 * i) / 255.0 + 1.0) - 1.0) / 2.0 *
                                                (double)(n - 1) + (double)round);
    }
}

// 0x100048D0 - type 4 (Total) = rain + mix + snow; other types outside 0..4 give 0.
unsigned int Smooth_Image::GetPrecipitationScore(int type) const
{
    if (type < 0 || type > 4)
        return 0;
    if (type == PRECIP_TOTAL)
        return GetPrecipitationScore(PRECIP_RAIN) + GetPrecipitationScore(PRECIP_MIX) +
               GetPrecipitationScore(PRECIP_SNOW);
    return m_precipScore[type];
}

// 0x10004930 - unsigned 32-bit arithmetic (imul / div).
unsigned int Smooth_Image::GetPrecipitationDensity(int type) const
{
    return GetPrecipitationScore(type) * 250 / (unsigned int)(m_height * m_width);
}

static_assert(sizeof(Smooth_Image) == 0x27C, "Smooth_Image size (operator new(0x27C) in Create)");
