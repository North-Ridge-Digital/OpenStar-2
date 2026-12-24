// VizSetImageCompressUndefined.cpp - reconstructed from VizSetImageCompressUndefined.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\VizSetImageCompressUndefined\VizSetImageCompressUndefined.cpp (PDB source list).
// Every function carries its address in the original image; raw output: decomp_native/VizSetImageCompressUndefined/.
//
// The four VizSetImageCompress* plugins are the same source with a different plugin name and a
// different compression constant in the constructor (DXT1 1, DXT5 3, None 0, Undefined 4; the
// normalized Hex-Rays exports differ only in that constant). Placing the plugin on a container
// (PLUGIN_INIT_FUNCTION) sets the compression level of the container's texture image to the
// constant and saves the image to the pool; the Save button does the same for the image chosen
// in the Image parameter with the chosen Compression. IMAGE/TEXTURE/CONTAINER are the SDK
// wrapper classes from evPluginLib.lib.
#include "VizSetImageCompressUndefined.h"
#include <new>

// 0x10003010
char const * const CVizSetImageCompressUndefined::PLUGIN_NAME = "UndefinedImageCompress";

// 0x10003014
char const * const CVizSetImageCompressUndefined::PLUGIN_FOLDER = "Image";

// 0x10003018
char const * const CVizSetImageCompressUndefined::PLUGIN_INFO =
    "                                   VizSetImageCompressUndefined\n";

// 0x10001a00 public: void __thiscall CVizSetImageCompressUndefined::OnUpdateUI(void)
void CVizSetImageCompressUndefined::OnUpdateUI()
{
}

// 0x10001a10 public: void __thiscall CVizSetImageCompressUndefined::OnExecPerField(void)
void CVizSetImageCompressUndefined::OnExecPerField()
{
}

// 0x10001a20 public: void __thiscall CVizSetImageCompressUndefined::OnSave(void)
void CVizSetImageCompressUndefined::OnSave()
{
}

// 0x10001a30 public: __thiscall CVizSetImageCompressUndefined::~CVizSetImageCompressUndefined(void)
CVizSetImageCompressUndefined::~CVizSetImageCompressUndefined()
{
}

// 0x10001a40 public: __thiscall CVizSetImageCompressUndefined::CVizSetImageCompressUndefined(void)
CVizSetImageCompressUndefined::CVizSetImageCompressUndefined()
{
    CONTAINER cont;
    cont.local();
    TEXTURE tex;
    m_iCompression = 4;
    if (cont.get_texture(tex))
    {
        IMAGE pic;
        if (tex.get_image(pic) && pic.SetCompressionLevel(m_iCompression))
        {
            pic.saveImage();
            pic.GetCompressionLevel(&m_iCompression);
        }
    }
}

// 0x10001ad0 public: static int __cdecl CVizSetImageCompressUndefined::Register(void)
int CVizSetImageCompressUndefined::Register()
{
    const char *sCompression[6];

    evRegisterPlugin(PLUGIN_NAME);
    evRegisterPluginFolder(PLUGIN_FOLDER);
    evRegisterPluginType(2);
    evRegisterParameterImage("Image", "Image", "");
    sCompression[0] = "  None    ";
    sCompression[1] = " DXT1 ";
    sCompression[2] = " DXT3 ";
    sCompression[3] = " DXT5 ";
    sCompression[4] = " Un Defined";
    sCompression[5] = NULL;
    evRegisterParameterRadio("Compression", "Compression", 4, sCompression);
    evRegisterPushButton("Save", "Save", 0);
    evRegisterInfoText("info", PLUGIN_INFO);
    evRegisterTotalSize(8);
    return 0;
}

// 0x10001c50 public: void __thiscall CVizSetImageCompressUndefined::OnChanged(int)
void CVizSetImageCompressUndefined::OnChanged(int iVarID)
{
    if (iVarID == 0)
    {
        // A new image was chosen: show its current compression level.
        IMAGE pic;
        pic = m_chImage;
        if (pic.valid())
            pic.GetCompressionLevel(&m_iCompression);
    }
}

// 0x10001ca0 public: void __thiscall CVizSetImageCompressUndefined::OnCommand(int)
// Save button (handle 0; nID is not tested).
void CVizSetImageCompressUndefined::OnCommand(int nID)
{
    IMAGE pic;
    pic = m_chImage;
    if (pic.valid() && pic.SetCompressionLevel(m_iCompression))
    {
        pic.saveImage();
        pic.GetCompressionLevel(&m_iCompression);
    }
}

// ------------------------------------------------------------------ plugin entry points
// 0x10001ba0 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    static_cast<CVizSetImageCompressUndefined*>(pData)->OnSave();
}

// 0x10001bc0 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CVizSetImageCompressUndefined*>(pData)->OnUpdateUI();
}

// 0x10001be0 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CVizSetImageCompressUndefined*>(pData)->OnExecPerField();
}

// 0x10001c00 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CVizSetImageCompressUndefined*>(pData)->~CVizSetImageCompressUndefined();
}

// 0x10001c20 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CVizSetImageCompressUndefined;
}

// 0x10001c40 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CVizSetImageCompressUndefined::Register();
}

// 0x10001d00 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CVizSetImageCompressUndefined*>(pData)->OnChanged(iVarID);
}

// 0x10001d20 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CVizSetImageCompressUndefined*>(pData)->OnCommand(nID);
}

