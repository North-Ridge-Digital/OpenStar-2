// VizSetImageCompressDXT1.cpp - reconstructed from VizSetImageCompressDXT1.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\VizSetImageCompressDXT1\VizSetImageCompressDXT1.cpp (PDB source list).
// Every function carries its address in the original image; raw output: decomp_native/VizSetImageCompressDXT1/.
//
// The four VizSetImageCompress* plugins are the same source with a different plugin name and a
// different compression constant in the constructor (DXT1 1, DXT5 3, None 0, Undefined 4; the
// normalized Hex-Rays exports differ only in that constant). Placing the plugin on a container
// (PLUGIN_INIT_FUNCTION) sets the compression level of the container's texture image to the
// constant and saves the image to the pool; the Save button does the same for the image chosen
// in the Image parameter with the chosen Compression. IMAGE/TEXTURE/CONTAINER are the SDK
// wrapper classes from evPluginLib.lib.
#include "VizSetImageCompressDXT1.h"
#include <new>

// 0x10003010
char const * const CVizSetImageCompressDXT1::PLUGIN_NAME = "DXT1ImageCompress";

// 0x10003014
char const * const CVizSetImageCompressDXT1::PLUGIN_FOLDER = "Image";

// 0x10003018
char const * const CVizSetImageCompressDXT1::PLUGIN_INFO =
    "                                   VizSetImageCompressDXT1\n";

// 0x10001a00 public: void __thiscall CVizSetImageCompressDXT1::OnUpdateUI(void)
void CVizSetImageCompressDXT1::OnUpdateUI()
{
}

// 0x10001a10 public: void __thiscall CVizSetImageCompressDXT1::OnExecPerField(void)
void CVizSetImageCompressDXT1::OnExecPerField()
{
}

// 0x10001a20 public: void __thiscall CVizSetImageCompressDXT1::OnSave(void)
void CVizSetImageCompressDXT1::OnSave()
{
}

// 0x10001a30 public: __thiscall CVizSetImageCompressDXT1::~CVizSetImageCompressDXT1(void)
CVizSetImageCompressDXT1::~CVizSetImageCompressDXT1()
{
}

// 0x10001a40 public: __thiscall CVizSetImageCompressDXT1::CVizSetImageCompressDXT1(void)
CVizSetImageCompressDXT1::CVizSetImageCompressDXT1()
{
    CONTAINER cont;
    cont.local();
    TEXTURE tex;
    m_iCompression = 1;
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

// 0x10001ad0 public: static int __cdecl CVizSetImageCompressDXT1::Register(void)
int CVizSetImageCompressDXT1::Register()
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

// 0x10001c50 public: void __thiscall CVizSetImageCompressDXT1::OnChanged(int)
void CVizSetImageCompressDXT1::OnChanged(int iVarID)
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

// 0x10001ca0 public: void __thiscall CVizSetImageCompressDXT1::OnCommand(int)
// Save button (handle 0; nID is not tested).
void CVizSetImageCompressDXT1::OnCommand(int nID)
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
    static_cast<CVizSetImageCompressDXT1*>(pData)->OnSave();
}

// 0x10001bc0 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CVizSetImageCompressDXT1*>(pData)->OnUpdateUI();
}

// 0x10001be0 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CVizSetImageCompressDXT1*>(pData)->OnExecPerField();
}

// 0x10001c00 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CVizSetImageCompressDXT1*>(pData)->~CVizSetImageCompressDXT1();
}

// 0x10001c20 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CVizSetImageCompressDXT1;
}

// 0x10001c40 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CVizSetImageCompressDXT1::Register();
}

// 0x10001d00 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CVizSetImageCompressDXT1*>(pData)->OnChanged(iVarID);
}

// 0x10001d20 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CVizSetImageCompressDXT1*>(pData)->OnCommand(nID);
}

