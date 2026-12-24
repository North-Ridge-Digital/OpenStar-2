// I2SceneExport.cpp - CSceneExport and the plugin entry points of I2SceneExport.evp.
//
// Reconstructed from decomp_raw/I2SceneExport/-Module-.cs (ILSpy of the original image; the
// string constants are the ?A0x4e33cb5c.unnamed-global-N items of that file, quoted below).
// Every function here was compiled to IL by the original (/clr); names in the comments are the
// IL method names. INFERRED: the file name and the grouping of functions into this file (all of
// them share the anonymous namespace ?A0x4e33cb5c, i.e. one translation unit).
#include "I2SceneExport.h"
#include "I2SceneExporter.h"
#include "SceneObjects.h"
#include "Common.h"

#include <evPlugin_EVEREST.h>
#include <vizOpenGL.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <utility>
#include <new>

#using <System.dll>
#using <System.Drawing.dll>

using namespace System;
using namespace System::Drawing;
using namespace System::Drawing::Imaging;
using namespace System::Runtime::InteropServices;

// ?PLUGIN_NAME@CSceneExport@@0PBDB, ?PLUGIN_FOLDER@CSceneExport@@0PBDB, ?PLUGIN_INFO@CSceneExport@@0PBDB
const char* const CSceneExport::PLUGIN_NAME = "I2SceneExport";
const char* const CSceneExport::PLUGIN_FOLDER = "I2";
const char* const CSceneExport::PLUGIN_INFO =
    "                               Scene Export\n"
    "\n"
    "Purpose:\n"
    "   The I2SceneExport plugin exports scene data and layouts into xml.\n"
    "\n"
    "\n"
    "Usage:\n"
    "\n"
    "\n"
    "Parameters:\n"
    "\tMetadata: If not blank, this must be a series of name/value pairs\n"
    "   separated by semicolons (;).  The names and values are separated by\n"
    "   equals signs (=).  Example:\n"
    "\n"
    "       SceneType=DealerTag;BoxWidth=980;BoxHeight=640;MaxChars=40\n"
    "\n"
    "   The last name/value pair doesn't need to have a semicolon.\n"
    "   The pairs will be written out to the XML file.  Using the above\n"
    "   example, this element would be appended under the top-level\n"
    "   <SceneRefs> element:\n"
    "\n"
    "       <Metadata>\n"
    "\n"
    "        <Item name=''SceneType'' value=''DealerTag'' />\n"
    "\n"
    "        <Item name=''BoxWidth'' value=''980''/>\n"
    "\n"
    "        <Item name=''BoxHeight'' value=''640''/>\n"
    "\n"
    "        <Item name=''MaxChars'' value=''40''/>\n"
    "\n"
    "     </Metadata>\n"
    "\n"
    "   For names, leading and trailing spaces are ignored; for values,\n"
    "   they are not.\n";

// voidTrace: native vararg sink of the disabled trace macro (Common.h).
#pragma managed(push, off)
void voidTrace(const char*, ...)
{
}
#pragma managed(pop)

// ------------------------------------------------------------------ plugin entry points
// The exports are native entry stubs (jmp through a vtfixup slot) into these managed functions;
// decomp_native/I2SceneExport: PLUGIN_INIT 0x10004220, PLUGIN_CHANGED_CALLBACK 0x10004230,
// PLUGIN_GUI_STATUS 0x10004240, PLUGIN_INIT_FUNCTION 0x100043c0, PLUGIN_CLEANUP_FUNCTION
// 0x100043d0, PLUGIN_EXEC_ACTION 0x100043e0, PLUGIN_EXEC_PER_FIELD 0x10004500, PLUGIN_SAVE 0x10004510.

// IL: PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CSceneExport::Register();
}

// IL: PLUGIN_INIT_FUNCTION. The "initialized" flag guards every other entry point, so a
// constructor that threw leaves the instance inert.
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void* pData)
{
    try
    {
        static_cast<CSceneExport*>(pData)->m_bInitialized = false;
        new (pData) CSceneExport();
        CSceneExport* p = static_cast<CSceneExport*>(pData);
        p->m_bInitialized = true;
        char* metadata = p->GetMetadata();
        if (metadata != NULL && *metadata != '\0')
            p->SetAdvanced(true);
    }
    catch (Exception^ ex)
    {
        EVEREST::viz_printf("Error\n");
        EVEREST::viz_printf("%s\n", ex->ToString());
    }
}

// IL: PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void* pData)
{
    if (static_cast<CSceneExport*>(pData)->m_bInitialized)
        static_cast<CSceneExport*>(pData)->~CSceneExport();
}

// IL: PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void* pData)
{
    if (static_cast<CSceneExport*>(pData)->m_bInitialized)
        static_cast<CSceneExport*>(pData)->OnExecPerField();
}

// IL: PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void* pData, int nID)
{
    if (static_cast<CSceneExport*>(pData)->m_bInitialized)
        static_cast<CSceneExport*>(pData)->OnCommand(nID);
}

// IL: PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void* pData, int iVarID)
{
    if (static_cast<CSceneExport*>(pData)->m_bInitialized)
        static_cast<CSceneExport*>(pData)->OnChanged(iVarID);
}

// IL: PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void* pData)
{
    if (static_cast<CSceneExport*>(pData)->m_bInitialized)
        static_cast<CSceneExport*>(pData)->OnUpdateUI();
}

// IL: PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void* pData)
{
    if (static_cast<CSceneExport*>(pData)->m_bInitialized)
        static_cast<CSceneExport*>(pData)->OnSave();
}

// ------------------------------------------------------------------ CSceneExport

// IL: CSceneExport.fixPath - '/' -> '\'
char* CSceneExport::fixPath(char* path)
{
    for (char* p = strchr(path, '/'); p != NULL; p = strchr(path, '/'))
        *p = '\\';
    return path;
}

// IL: CSceneExport.SaveScreenshot. Reads the back buffer (GL_BACK = 0x405) as RGBA, swaps it to
// BGRA, flips it, saves it as the JPEG preview and returns the normalised bounding box of all
// pixels with alpha > 12 (the visible part of the scene).
bool CSceneExport::SaveScreenshot(char* outputPath, float* screen_x, float* screen_y, float* screen_width, float* screen_height)
{
    Bitmap^ bitmap = nullptr;
    Color^ pixel = nullptr;
    int width, height;
    OGL_CONTEXT::get_window_size(&width, &height);
    int stride = (width + 3) / 4 << 2;
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glPixelStorei(GL_PACK_ROW_LENGTH, stride);
    glPixelStorei(GL_PACK_SKIP_ROWS, 0);
    glPixelStorei(GL_PACK_SKIP_PIXELS, 0);
    glReadBuffer(GL_BACK);
    unsigned char* buffer = (unsigned char*)malloc(stride * 4 * height);
    if (buffer == NULL)
        return false;
    bool showBoundingBox = false;
    EVEREST::get_show_object_bounding_box(&showBoundingBox);
    EVEREST::set_show_object_bounding_box(false);
    glFinish();
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, buffer);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glPixelStorei(GL_PACK_ROW_LENGTH, 0);
    glPixelStorei(GL_PACK_SKIP_ROWS, 0);
    glPixelStorei(GL_PACK_SKIP_PIXELS, 0);
    if (showBoundingBox)
        EVEREST::set_show_object_bounding_box(true);
    try
    {
        for (int i = 0; i < stride * height; i++)
            std::swap(buffer[i * 4], buffer[i * 4 + 2]);
        bitmap = gcnew Bitmap(width, height, stride * 4, PixelFormat::Format32bppArgb, IntPtr(buffer));
        bitmap->RotateFlip(RotateFlipType::Rotate180FlipX);
        int top = bitmap->Height;
        int left = bitmap->Width;
        int right = 0;
        int bottom = 0;
        for (int y = 0; y < bitmap->Height; y++)
        {
            for (int x = 0; x < bitmap->Width; x++)
            {
                pixel = bitmap->GetPixel(x, y);
                if (pixel->A > 12)
                {
                    top = Math::Min(top, y);
                    bottom = Math::Max(bottom, y);
                    left = Math::Min(left, x);
                    right = Math::Max(right, x);
                }
            }
        }
        *screen_x = (float)left / (float)width;
        *screen_y = (float)top / (float)height;
        *screen_width = (float)(right - left) / (float)width;
        *screen_height = (float)(bottom - top) / (float)height;
        bitmap->Save(gcnew String(outputPath));
        delete bitmap;
        bitmap = nullptr;
        return true;
    }
    finally
    {
        free(buffer);
        buffer = NULL;
    }
}

// IL: CSceneExport.Register
int CSceneExport::Register()
{
    evRegisterPlugin(PLUGIN_NAME);
    evRegisterPluginFolder(PLUGIN_FOLDER);
    evRegisterPluginType(4);
    const char* resolutions[3];
    resolutions[0] = "HD (1920x1080)";
    resolutions[1] = "SD (720x486)";
    resolutions[2] = NULL;
    evRegisterParameterRadio("Resolution", "Resolution", 0, resolutions);
    evRegisterParameterResourcesList("Files");
    evRegisterParameterString("ScenePath", "Scene Path", "", 128, 512, " ");
    evRegisterParameterText("SceneInfo", "", 1024, 512);
    evRegisterParameterString("Metadata", "Metadata", "", 128, 1024, "");
    evRegisterPushButton("Advanced", "Advanced", 4);
    evRegisterPushButton("Dump", "Dump Scene", 1);
    evRegisterPushButton("DumpFull", "Dump Scene (Full)", 2);
    evRegisterPushButton("FixTextures", "Fix Textures", 3);
    evRegisterInfoText("info", PLUGIN_INFO);
    evRegisterTotalSize(sizeof(CSceneExport));   // 552
    return 0;
}

// IL: CSceneExport.AddFile
void CSceneExport::AddFile(char* file)
{
    int result = evResourceAdd(&m_pFiles, file);
    SCENEEXPORT_TRACE("evResourceAdd: %d\n", result);
}

// IL: CSceneExport.RemoveFile
void CSceneExport::RemoveFile(char* file)
{
    int result = evResourceRemove(&m_pFiles, file);
    SCENEEXPORT_TRACE("evResourceRemove: %d\n", result);
}

// IL: CSceneExport.RemoveAllFiles
void CSceneExport::RemoveAllFiles()
{
    evResourceRemoveAll(&m_pFiles);
}

// IL: CSceneExport.{ctor}. ScenePath becomes "data/scene/<scene name without the 6-character
// pool prefix>" unless the scene is unnamed or a "#..." object reference.
CSceneExport::CSceneExport()
{
    SCENEEXPORT_TRACE("CSceneExport::CSceneExport:\n");
    *m_szSceneInfo = '\0';
    m_szPreviewPath[0] = '\0';
    m_pFiles = NULL;
    m_exporter = nullptr;
    m_bDumpScene = false;
    m_bAdvanced = false;
    m_scene.local();
    if (m_scene.valid())
    {
        const char* name = NULL;
        m_scene.get_name(&name);
        if (name != NULL && *name != '\0' && name[6] != '#')
        {
            strcpy(m_szScenePath, "data/scene/");
            strcat(m_szScenePath, name + 6);
        }
        RemoveAllFiles();
        try
        {
            m_exporter = gcnew I2SceneExporter(this, m_szScenePath);
        }
        catch (Exception^ ex)
        {
            m_exporter = nullptr;
            EVEREST::viz_printf("Error\n");
            EVEREST::viz_printf("%s\n", ex->ToString());
        }
        evResourcePrintList(&m_pFiles);
        char* dump = getenv("TWC_DUMP_SCENE");
        if (dump != NULL && dump[0] == '1' && dump[1] == '\0')
            m_bDumpScene = true;
    }
    else
    {
        EVEREST::viz_printf("error: invalid scene\n");
    }
}

// IL: CSceneExport.{dtor}
CSceneExport::~CSceneExport()
{
    m_exporter = nullptr;
}

// IL: CSceneExport.OnSave. On scene save: ScenePath := saved name without the 2-character prefix
// and extension; writes <ScenePath>_ScenePreview.jpg (screenshot) and lets SharpSceneExport write
// the XML files, whose report goes into the SceneInfo parameter.
void CSceneExport::OnSave()
{
    String^ report = nullptr;
    SCENEEXPORT_TRACE("CSceneExport::OnSave:\n");
    RemoveAllFiles();
    const char* savedName = NULL;
    if (m_scene.getSavedName(&savedName) && savedName != NULL && *savedName != '\0')
    {
        strcpy(m_szScenePath, savedName + 2);
        char* ext = strrchr(m_szScenePath, '.');
        if (ext != NULL)
            *ext = '\0';
    }
    strcpy(m_szPreviewPath, m_szScenePath);
    strcat(m_szPreviewPath, "_ScenePreview.jpg");
    AddFile(m_szPreviewPath);
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    try
    {
        char path[260] = "";
        if (!SaveScreenshot(fixPath(strcpy(path, m_szPreviewPath)), &x, &y, &width, &height))
            EVEREST::viz_printf("Scene screenshot failed!");
    }
    catch (Exception^ ex)
    {
        EVEREST::viz_printf("\aScene screenshot failed!\n");
        EVEREST::viz_printf("%s\n", ex->ToString());
    }
    try
    {
        report = m_exporter->Save(gcnew String(m_szScenePath), x, y, width, height);
        if (report != nullptr)
        {
            m_exporter->Log(report);
            SetPluginObject(m_scene, "I2SceneExport", "SceneInfo", report);
        }
        else
        {
            m_exporter->Log(String::Empty);
            SetPluginObject(m_scene, "I2SceneExport", "SceneInfo", String::Empty);
        }
    }
    catch (Exception^ ex)
    {
        EVEREST::viz_printf("\aSharpSceneExport Error!\n");
        EVEREST::viz_printf("%s\n", ex->ToString());
    }
    SCENEEXPORT_TRACE("CSceneExport::OnSave:Done.\n");
}

// IL: CSceneExport.OnExecPerField - with TWC_DUMP_SCENE=1 the scene is dumped every field.
void CSceneExport::OnExecPerField()
{
    if (m_bDumpScene)
        OnCommand(1);
}

// IL: CSceneExport.OnCommand - push buttons 1 Dump, 2 DumpFull, 3 FixTextures, 4 Advanced.
void CSceneExport::OnCommand(int nID)
{
    try
    {
        switch (nID)
        {
        case 1:
            m_exporter->Dump();
            break;
        case 2:
            m_exporter->DumpFull();
            break;
        case 3:
            m_exporter->FixTextures();
            break;
        case 4:
            m_bAdvanced = !m_bAdvanced;
            PLUGIN_GUI_STATUS(this);
            break;
        }
    }
    catch (Exception^ ex)
    {
        EVEREST::viz_printf("\aError\n");
        EVEREST::viz_printf("%s\n", ex->ToString());
    }
}

// IL: CSceneExport.OnChanged
void CSceneExport::OnChanged(int iVarID)
{
}

// IL: CSceneExport.OnUpdateUI
void CSceneExport::OnUpdateUI()
{
    evSendGuiParameterShow("ScenePath", 0);
    evSendGuiParameterShow("Metadata", m_bAdvanced);
}

// IL: CSceneExport.FullPath - the container's position path "i/j/k" (1-based sibling indexes
// from the root), built right to left in the caller's buffer.
char* CSceneExport::FullPath(CONTAINER node, char* path, int length)
{
    if (!node.valid())
    {
        *path = '\0';
        return path;
    }
    length--;
    path[length] = '\0';
    char number[256];
    while (node.valid())
    {
        int index = 1;
        while (node.has_prev())
        {
            index++;
            node.prev();
        }
        itoa(index, number, 10);
        int n = (int)strlen(number);
        memcpy(path + length - n, number, n);
        length -= n;
        length--;
        path[length] = '/';
        node.level_up();
    }
    return path + length + 1;
}

// IL: CSceneExport.GetFontPath - "font/..." of the Text geometry's font parameter.
char* CSceneExport::GetFontPath(CONTAINER node, char* path, int length)
{
    *path = '\0';
    if (HasPlugin(node, "Text") && GetPluginValue(node, "Text", "font", path, length))
        strncpy(path, "font/", 5);
    return path;
}

// IL: CSceneExport.GetGeomPlugin - geometry plugin type name.
char* CSceneExport::GetGeomPlugin(CONTAINER node, char* path, int length)
{
    GEOMETRY geom;
    *path = '\0';
    char* type;
    if (node.get_geometry(geom) && geom.valid() && geom.get_type(&type))
    {
        strncpy(path, type, length);
        path[length - 1] = '\0';
    }
    return path;
}

// IL: CSceneExport.GetGeomPath - for a "Reference" geometry, "geom/<pool location>".
char* CSceneExport::GetGeomPath(CONTAINER node, char* path, int length)
{
    *path = '\0';
    const char* answer = NULL;
    GEOMETRY geom;
    char* type;
    if (node.valid() && node.get_geometry(geom) && geom.valid() && geom.get_type(&type) && stricmp(type, "Reference") == 0)
    {
        char command[256];
        _snprintf(command, 256, "1 GEOM*#%d*POOL_LOCATION GET", geom.id());
        if (!EVEREST::send_command(command, &answer))
            return path;
        if (answer == NULL || strncmp(answer, "1 GEOM*", 7) != 0)
            return path;
        _snprintf(path, length, "geom/%s", answer + 7);
        return path;
    }
    return path;
}

// IL: CSceneExport.GetScreenBoudingBox
bool CSceneExport::GetScreenBoudingBox(CONTAINER node, float* x, float* y, float* width, float* height)
{
    float z;
    if (node.get_screen_position(x, y, &z) && node.get_screen_size(width, height))
        return true;
    return false;
}

// IL: CSceneExport.FormatValue - a parameter value as text (float %f, int/radio %d, bool
// true/false, string, container as its position path).
bool CSceneExport::FormatValue(char* value, int value_length, PLUGIN_PARAMETER* param, FUNCTION func)
{
    *value = '\0';
    if (func.valid())
        func.get(*param);
    switch (param->get_data_type())
    {
    case PLUGIN_PARAMETER::EV_FLOAT:
        _snprintf(value, value_length, "%f", (double)param->get_data_float());
        break;
    case PLUGIN_PARAMETER::EV_INT:
    case PLUGIN_PARAMETER::EV_RADIO:
        _snprintf(value, value_length, "%d", param->get_data_int());
        break;
    case PLUGIN_PARAMETER::EV_BOOL:
        _snprintf(value, value_length, "%s", param->get_data_bool() ? "true" : "false");
        break;
    case PLUGIN_PARAMETER::EV_STRING:
        strncpy(value, param->get_data_charp(), value_length);
        value[value_length - 1] = '\0';
        break;
    case PLUGIN_PARAMETER::EV_CONT:
    {
        void* data = NULL;
        if (func.get_dataptr(&data))
        {
            char* reference = *(char**)((char*)data + param->get_byte_offset());
            if (*reference == '#')
            {
                CONTAINER target;
                target = atol(reference + 1);
                if (target.valid())
                {
                    char buffer[256];
                    strncpy(value, FullPath(target, buffer, 256), value_length);
                    value[value_length - 1] = '\0';
                    break;
                }
            }
        }
        return false;
    }
    default:
        return false;
    }
    return true;
}

// IL: CSceneExport.GetPluginValue (function plugin first, then geometry plugin)
bool CSceneExport::GetPluginValue(CONTAINER node, char* plugin_name, char* param_name, char* param_value, int param_value_length)
{
    GEOMETRY geom;
    FUNCTION func;
    bool result = false;
    if (HasFunction(node, plugin_name, &func))
    {
        PLUGIN_PARAMETER param(plugin_name, param_name);
        if (FormatValue(param_value, param_value_length, &param, func))
            result = true;
    }
    else if (HasGeometry(node, plugin_name, &geom))
    {
        PLUGIN_PARAMETER param(plugin_name, param_name);
        geom.get(param);
        if (FormatValue(param_value, param_value_length, &param, func))
            result = true;
    }
    return result;
}

// IL: CSceneExport.GetPluginObject(IScene, PLUGIN_PARAMETER*, FUNCTION)
Object^ CSceneExport::GetPluginObject(ISceneExport::IScene^ iScene, PLUGIN_PARAMETER* param, FUNCTION func)
{
    if (func.valid())
        func.get(*param);
    switch (param->get_data_type())
    {
    case PLUGIN_PARAMETER::EV_FLOAT:
        return param->get_data_float();
    case PLUGIN_PARAMETER::EV_INT:
    case PLUGIN_PARAMETER::EV_RADIO:
        return param->get_data_int();
    case PLUGIN_PARAMETER::EV_BOOL:
        return param->get_data_bool();
    case PLUGIN_PARAMETER::EV_FILE_SEL:
    case PLUGIN_PARAMETER::EV_STRING:
        return gcnew String(param->get_data_charp());
    case PLUGIN_PARAMETER::EV_TEXT:
        return gcnew String(param->get_data_charp());
    case PLUGIN_PARAMETER::EV_IMAGE:
        return nullptr;
    case PLUGIN_PARAMETER::EV_CONT:
    {
        void* data = NULL;
        if (func.get_dataptr(&data))
        {
            char* reference = *(char**)((char*)data + param->get_byte_offset());
            if (*reference == '#')
                return gcnew Container(iScene, atol(reference + 1));
        }
        return nullptr;
    }
    default:
        return nullptr;
    }
}

// IL: CSceneExport.GetPluginObject(IScene, CONTAINER, sbyte*, sbyte*) - function, geometry or
// shader plugin of that name on the container.
Object^ CSceneExport::GetPluginObject(ISceneExport::IScene^ iScene, CONTAINER node, char* plugin_name, char* param_name)
{
    GEOMETRY geom;
    FUNCTION func;
    SHADER shader;
    if (HasFunction(node, plugin_name, &func))
    {
        PLUGIN_PARAMETER param(plugin_name, param_name);
        return GetPluginObject(iScene, &param, func);
    }
    if (HasGeometry(node, plugin_name, &geom))
    {
        PLUGIN_PARAMETER param(plugin_name, param_name);
        geom.get(param);
        return GetPluginObject(iScene, &param, func);
    }
    if (HasShader(node, plugin_name, &shader))
    {
        PLUGIN_PARAMETER param(plugin_name, param_name);
        shader.get(param);
        return GetPluginObject(iScene, &param, func);
    }
    return nullptr;
}

// IL: CSceneExport.SetPluginObject(CONTAINER, sbyte*, sbyte*, object)
bool CSceneExport::SetPluginObject(CONTAINER node, char* plugin_name, char* param_name, Object^ value)
{
    GEOMETRY geom;
    FUNCTION func;
    SHADER shader;
    if (HasFunction(node, plugin_name, &func))
    {
        PLUGIN_PARAMETER param(plugin_name, param_name);
        param.setNotify();
        if (SetPluginObject(&param, func, value))
        {
            func.set(param);
            return true;
        }
        return false;
    }
    if (HasGeometry(node, plugin_name, &geom))
    {
        PLUGIN_PARAMETER param(plugin_name, param_name);
        param.setNotify();
        if (SetPluginObject(&param, func, value))
        {
            geom.set(param);
            return true;
        }
        return false;
    }
    if (HasShader(node, plugin_name, &shader))
    {
        PLUGIN_PARAMETER param(plugin_name, param_name);
        param.setNotify();
        if (SetPluginObject(&param, func, value))
        {
            shader.set(param);
            return true;
        }
        return false;
    }
    return false;
}

// IL: CSceneExport.SetPluginObject(PLUGIN_PARAMETER*, FUNCTION, object). Note: a value of the
// wrong boxed type unboxes a null handle (NullReferenceException), as in the original.
bool CSceneExport::SetPluginObject(PLUGIN_PARAMETER* param, FUNCTION func, Object^ value)
{
    Single^ f = nullptr;
    Int32^ i = nullptr;
    Boolean^ b = nullptr;
    String^ s = nullptr;
    if (func.valid())
        func.get(*param);
    switch (param->get_data_type())
    {
    case PLUGIN_PARAMETER::EV_FLOAT:
        f = dynamic_cast<Single^>(value);
        *param = (float)*f;
        return true;
    case PLUGIN_PARAMETER::EV_INT:
    case PLUGIN_PARAMETER::EV_RADIO:
        i = dynamic_cast<Int32^>(value);
        *param = (int)*i;
        return true;
    case PLUGIN_PARAMETER::EV_BOOL:
        b = dynamic_cast<Boolean^>(value);
        *param = (bool)*b;
        return true;
    case PLUGIN_PARAMETER::EV_FILE_SEL:
    case PLUGIN_PARAMETER::EV_STRING:
    case PLUGIN_PARAMETER::EV_TEXT:
        s = dynamic_cast<String^>(value);
        if (s == nullptr)
        {
            *param = (const char*)"";
        }
        else
        {
            char* buffer = (char*)_alloca(s->Length + 1);
            CopyString(buffer, s->Length + 1, s);
            *param = (const char*)buffer;
        }
        return true;
    case PLUGIN_PARAMETER::EV_IMAGE:
        return false;
    case PLUGIN_PARAMETER::EV_CONT:
        return false;
    case 25:
        return false;
    default:
        return false;
    }
}

// IL: CSceneExport.GetPluginObject(IScene, SCENE, sbyte*, sbyte*) - scene plugin parameter.
Object^ CSceneExport::GetPluginObject(ISceneExport::IScene^ iScene, SCENE scene, char* plugin_name, char* param_name)
{
    FUNCTION func;
    if (scene.get_function(func, plugin_name) && func.valid())
    {
        PLUGIN_PARAMETER param(plugin_name, param_name);
        return GetPluginObject(iScene, &param, func);
    }
    return nullptr;
}

// IL: CSceneExport.SetPluginObject(SCENE, sbyte*, sbyte*, object)
bool CSceneExport::SetPluginObject(SCENE scene, char* plugin_name, char* param_name, Object^ value)
{
    FUNCTION func;
    if (scene.get_function(func, plugin_name) && func.valid())
    {
        PLUGIN_PARAMETER param(plugin_name, param_name);
        if (SetPluginObject(&param, func, value))
        {
            func.set(param);
            return true;
        }
    }
    return false;
}

// IL: CSceneExport.HasGeometry
bool CSceneExport::HasGeometry(CONTAINER node, char* plugin_name, GEOMETRY* geom)
{
    char* type = NULL;
    if (node.get_geometry(*geom) && geom->valid() && geom->get_type(&type) && stricmp(type, plugin_name) == 0)
        return true;
    return false;
}

// IL: CSceneExport.HasFunction
bool CSceneExport::HasFunction(CONTAINER node, char* plugin_name, FUNCTION* func)
{
    if (node.get_function(*func, plugin_name) && func->valid())
        return true;
    return false;
}

// IL: CSceneExport.HasShader
bool CSceneExport::HasShader(CONTAINER node, char* plugin_name, SHADER* shader)
{
    if (node.get_shader(*shader, plugin_name) && shader->valid())
        return true;
    return false;
}

// IL: CSceneExport.HasPlugin(CONTAINER, sbyte*)
bool CSceneExport::HasPlugin(CONTAINER node, char* plugin_name)
{
    FUNCTION func;
    GEOMETRY geom;
    SHADER shader;
    if (!HasFunction(node, plugin_name, &func) && !HasGeometry(node, plugin_name, &geom) && !HasShader(node, plugin_name, &shader))
        return false;
    return true;
}

// IL: CSceneExport.HasPlugin(SCENE, sbyte*)
bool CSceneExport::HasPlugin(SCENE scene, char* plugin_name)
{
    FUNCTION func;
    if (scene.get_function(func, plugin_name) && func.valid())
        return true;
    return false;
}

// IL: CSceneExport.CopyString - managed string to an ANSI buffer, truncated and terminated.
char* CSceneExport::CopyString(char* buffer, int length, String^ string)
{
    IntPtr ansi = Marshal::StringToHGlobalAnsi(string);
    strncpy(buffer, (char*)ansi.ToPointer(), length - 1);
    buffer[length - 1] = '\0';
    Marshal::FreeHGlobal(ansi);
    return buffer;
}
