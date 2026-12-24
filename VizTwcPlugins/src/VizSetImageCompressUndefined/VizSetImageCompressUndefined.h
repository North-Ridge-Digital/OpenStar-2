// VizSetImageCompressUndefined.h - reconstructed from VizSetImageCompressUndefined.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\VizSetImageCompressUndefined\VizSetImageCompressUndefined.h (PDB source list).
// Layout of CVizSetImageCompressUndefined = PDB type (decomp_native/VizSetImageCompressUndefined/VizSetImageCompressUndefined.types.h): the two parameters
// (Image, Compression) in registration order; total size 8.
#pragma once

#include <evCommon.h>
#include <evObjects.h>

class CVizSetImageCompressUndefined
{
public:
    static char const * const PLUGIN_NAME;
    static char const * const PLUGIN_FOLDER;
    static char const * const PLUGIN_INFO;

    void OnUpdateUI();
    void OnChanged(int iVarID);
    void OnCommand(int nID);
    void OnExecPerField();
    void OnSave();
    ~CVizSetImageCompressUndefined();
    CVizSetImageCompressUndefined();

    static int Register();

public:
    char *m_chImage;     // +0 "Image"       (image parameter: pool location of the image)
    int m_iCompression;  // +4 "Compression" (radio: 0 None, 1 DXT1, 2 DXT3, 3 DXT5, 4 Un Defined)
};
