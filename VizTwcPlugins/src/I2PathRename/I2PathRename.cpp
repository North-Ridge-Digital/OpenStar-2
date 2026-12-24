// I2PathRename.cpp - CPathRename and the plugin entry points of I2PathRename.evp.
//
// Reconstructed from decomp_raw/I2PathRename/-Module-.cs (string constants: the
// ?A0x2b396835.unnamed-global-N items of that file). INFERRED: file name and grouping (one
// translation unit, anonymous namespace ?A0x2b396835). The helper functions below
// "CPathRename::fixPath" are the same code as CSceneExport's in ../I2SceneExport/I2SceneExport.cpp
// (verified by diffing the two ILSpy outputs) except for the diagnostic viz_printf calls in
// SetPluginObject(CONTAINER, ...).
//
// What the plugin does: the "Rename" button (and nothing else - OnExecPerField is gated on a flag
// that is never set) calls SharpSceneExport.SDPath(oldPath, newPath), which rewrites every font,
// image/texture, DataImage and Data3DObject path of the scene that starts with oldPath.
#include "I2PathRename.h"
#include "..\I2SceneExport\I2SceneExporter.h"
#include "..\I2SceneExport\SceneObjects.h"
#include "..\I2SceneExport\Common.h"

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

// ?PLUGIN_NAME@CPathRename@@0PBDB, ?PLUGIN_FOLDER@CPathRename@@0PBDB, ?PLUGIN_INFO@CPathRename@@0PBDB
const char* const CPathRename::PLUGIN_NAME = "I2PathRename";
const char* const CPathRename::PLUGIN_FOLDER = "I2";
const char* const CPathRename::PLUGIN_INFO =
    "Path Rename\n"
    "\n"
    "A plugin for the artists to easily change locations of assets from one catalog to another.\n";

// voidTrace: native vararg sink of the disabled trace macro (Common.h).
#pragma managed(push, off)
void voidTrace(const char*, ...)
{
}
#pragma managed(pop)

// ------------------------------------------------------------------ plugin entry points
// Native stubs (jmp through a vtfixup slot) into these managed functions; addresses in
// decomp_native/I2PathRename (see docs/SCENE_EXPORT.md).

// IL: PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CPathRename::Register();
}

// IL: PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void* pData)
{
    try
    {
        static_cast<CPathRename*>(pData)->m_bInitialized = false;
        new (pData) CPathRename();
        static_cast<CPathRename*>(pData)->m_bInitialized = true;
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
    if (static_cast<CPathRename*>(pData)->m_bInitialized)
        static_cast<CPathRename*>(pData)->~CPathRename();
}

// IL: PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void* pData)
{
    if (static_cast<CPathRename*>(pData)->m_bInitialized)
        static_cast<CPathRename*>(pData)->OnExecPerField();
}

// IL: PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void* pData, int nID)
{
    if (static_cast<CPathRename*>(pData)->m_bInitialized)
        static_cast<CPathRename*>(pData)->OnCommand(nID);
}

// IL: PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void* pData, int iVarID)
{
    if (static_cast<CPathRename*>(pData)->m_bInitialized)
        static_cast<CPathRename*>(pData)->OnChanged(iVarID);
}

// IL: PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void* pData)
{
    if (static_cast<CPathRename*>(pData)->m_bInitialized)
        static_cast<CPathRename*>(pData)->OnUpdateUI();
}

// IL: PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void* pData)
{
    if (static_cast<CPathRename*>(pData)->m_bInitialized)
        static_cast<CPathRename*>(pData)->OnSave();
}

// ------------------------------------------------------------------ CPathRename

// IL: CPathRename.Register
int CPathRename::Register()
{
    evRegisterPlugin(PLUGIN_NAME);
    evRegisterPluginFolder(PLUGIN_FOLDER);
    evRegisterPluginType(4);
    evRegisterParameterString("oldPath", "Old Path", "", 25, 30, "");
    evRegisterParameterString("newPath", "New Path", "", 25, 30, "");
    evRegisterPushButton("Rename", "Rename", 1);
    evRegisterParameterString("ScenePath", "Scene Path", "", 128, 512, " ");
    evRegisterInfoText("info", PLUGIN_INFO);
    evRegisterTotalSize(sizeof(CPathRename));   // 544
    return 0;
}

// IL: CPathRename.AddFile / RemoveFile / RemoveAllFiles - empty (no "Files" parameter).
void CPathRename::AddFile(char* file)
{
}

void CPathRename::RemoveFile(char* file)
{
}

void CPathRename::RemoveAllFiles()
{
}

// IL: CPathRename.{ctor}
CPathRename::CPathRename()
{
    SCENEEXPORT_TRACE("CPathRename::CPathRename:\n");
    m_szPreviewPath[0] = '\0';
    m_exporter = nullptr;
    m_bDumpScene = false;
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
    }
    else
    {
        EVEREST::viz_printf("error: invalid scene\n");
    }
}

// IL: CPathRename.{dtor}
CPathRename::~CPathRename()
{
    m_exporter = nullptr;
}

// IL: CPathRename.OnSave - only the (disabled) trace remains.
void CPathRename::OnSave()
{
    SCENEEXPORT_TRACE("CPathRename::OnSave:\n");
}

// IL: CPathRename.OnExecPerField - m_bDumpScene is never set, so this never runs.
void CPathRename::OnExecPerField()
{
    if (m_bDumpScene)
        OnCommand(1);
}

// IL: CPathRename.OnCommand - 1 Rename (SDPath, report printed to the console); 2 and 3 are
// leftovers of CSceneExport (no buttons are registered for them).
void CPathRename::OnCommand(int nID)
{
    String^ text = nullptr;
    try
    {
        switch (nID)
        {
        case 1:
            text = m_exporter->SDPath(gcnew String(m_szOldPath), gcnew String(m_szNewPath));
            EVEREST::viz_printf("%s\n", text);
            break;
        case 2:
            m_exporter->DumpFull();
            break;
        case 3:
            m_exporter->FixTextures();
            break;
        }
    }
    catch (Exception^ ex)
    {
        EVEREST::viz_printf("\aError\n");
        EVEREST::viz_printf("%s\n", ex->ToString());
    }
}

// IL: CPathRename.OnChanged
void CPathRename::OnChanged(int iVarID)
{
}

// IL: CPathRename.OnUpdateUI
void CPathRename::OnUpdateUI()
{
    evSendGuiParameterShow("ScenePath", 0);
}

// IL: CPathRename.fixPath - '/' -> '\'
char* CPathRename::fixPath(char* path)
{
    for (char* p = strchr(path, '/'); p != NULL; p = strchr(path, '/'))
        *p = '\\';
    return path;
}

// IL: CPathRename.SaveScreenshot. Reads the back buffer (GL_BACK = 0x405) as RGBA, swaps it to
// BGRA, flips it, saves it as the JPEG preview and returns the normalised bounding box of all
// pixels with alpha > 12 (the visible part of the scene).
bool CPathRename::SaveScreenshot(char* outputPath, float* screen_x, float* screen_y, float* screen_width, float* screen_height)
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

// IL: CPathRename.FullPath - the container's position path "i/j/k" (1-based sibling indexes
// from the root), built right to left in the caller's buffer.
char* CPathRename::FullPath(CONTAINER node, char* path, int length)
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

// IL: CPathRename.GetFontPath - "font/..." of the Text geometry's font parameter.
char* CPathRename::GetFontPath(CONTAINER node, char* path, int length)
{
    *path = '\0';
    if (HasPlugin(node, "Text") && GetPluginValue(node, "Text", "font", path, length))
        strncpy(path, "font/", 5);
    return path;
}

// IL: CPathRename.GetGeomPlugin - geometry plugin type name.
char* CPathRename::GetGeomPlugin(CONTAINER node, char* path, int length)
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

// IL: CPathRename.GetGeomPath - for a "Reference" geometry, "geom/<pool location>".
char* CPathRename::GetGeomPath(CONTAINER node, char* path, int length)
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

// IL: CPathRename.GetScreenBoudingBox
bool CPathRename::GetScreenBoudingBox(CONTAINER node, float* x, float* y, float* width, float* height)
{
    float z;
    if (node.get_screen_position(x, y, &z) && node.get_screen_size(width, height))
        return true;
    return false;
}

// IL: CPathRename.FormatValue - a parameter value as text (float %f, int/radio %d, bool
// true/false, string, container as its position path).
bool CPathRename::FormatValue(char* value, int value_length, PLUGIN_PARAMETER* param, FUNCTION func)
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

// IL: CPathRename.GetPluginValue (function plugin first, then geometry plugin)
bool CPathRename::GetPluginValue(CONTAINER node, char* plugin_name, char* param_name, char* param_value, int param_value_length)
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

// IL: CPathRename.GetPluginObject(IScene, PLUGIN_PARAMETER*, FUNCTION)
Object^ CPathRename::GetPluginObject(ISceneExport::IScene^ iScene, PLUGIN_PARAMETER* param, FUNCTION func)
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

// IL: CPathRename.GetPluginObject(IScene, CONTAINER, sbyte*, sbyte*) - function, geometry or
// shader plugin of that name on the container.
Object^ CPathRename::GetPluginObject(ISceneExport::IScene^ iScene, CONTAINER node, char* plugin_name, char* param_name)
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

// IL: CPathRename.SetPluginObject(CONTAINER, sbyte*, sbyte*, object) - as CSceneExport's, plus
// console diagnostics (?A0x2b396835.unnamed-global-44..47).
bool CPathRename::SetPluginObject(CONTAINER node, char* plugin_name, char* param_name, Object^ value)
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
            EVEREST::viz_printf("Set function\n");
            return true;
        }
        return false;
    }
    if (HasGeometry(node, plugin_name, &geom))
    {
        PLUGIN_PARAMETER param(plugin_name, param_name);
        param.setNotify();
        EVEREST::viz_printf("Plugin name: %s, Param name: %s\n", plugin_name, param_name);
        if (SetPluginObject(&param, func, value))
        {
            geom.set(param);
            EVEREST::viz_printf("Set geom\n");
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
            EVEREST::viz_printf("Set shader\n");
            return true;
        }
        return false;
    }
    return false;
}

// IL: CPathRename.SetPluginObject(PLUGIN_PARAMETER*, FUNCTION, object). Note: a value of the
// wrong boxed type unboxes a null handle (NullReferenceException), as in the original.
bool CPathRename::SetPluginObject(PLUGIN_PARAMETER* param, FUNCTION func, Object^ value)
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

// IL: CPathRename.GetPluginObject(IScene, SCENE, sbyte*, sbyte*) - scene plugin parameter.
Object^ CPathRename::GetPluginObject(ISceneExport::IScene^ iScene, SCENE scene, char* plugin_name, char* param_name)
{
    FUNCTION func;
    if (scene.get_function(func, plugin_name) && func.valid())
    {
        PLUGIN_PARAMETER param(plugin_name, param_name);
        return GetPluginObject(iScene, &param, func);
    }
    return nullptr;
}

// IL: CPathRename.SetPluginObject(SCENE, sbyte*, sbyte*, object)
bool CPathRename::SetPluginObject(SCENE scene, char* plugin_name, char* param_name, Object^ value)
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

// IL: CPathRename.HasGeometry
bool CPathRename::HasGeometry(CONTAINER node, char* plugin_name, GEOMETRY* geom)
{
    char* type = NULL;
    if (node.get_geometry(*geom) && geom->valid() && geom->get_type(&type) && stricmp(type, plugin_name) == 0)
        return true;
    return false;
}

// IL: CPathRename.HasFunction
bool CPathRename::HasFunction(CONTAINER node, char* plugin_name, FUNCTION* func)
{
    if (node.get_function(*func, plugin_name) && func->valid())
        return true;
    return false;
}

// IL: CPathRename.HasShader
bool CPathRename::HasShader(CONTAINER node, char* plugin_name, SHADER* shader)
{
    if (node.get_shader(*shader, plugin_name) && shader->valid())
        return true;
    return false;
}

// IL: CPathRename.HasPlugin(CONTAINER, sbyte*)
bool CPathRename::HasPlugin(CONTAINER node, char* plugin_name)
{
    FUNCTION func;
    GEOMETRY geom;
    SHADER shader;
    if (!HasFunction(node, plugin_name, &func) && !HasGeometry(node, plugin_name, &geom) && !HasShader(node, plugin_name, &shader))
        return false;
    return true;
}

// IL: CPathRename.HasPlugin(SCENE, sbyte*)
bool CPathRename::HasPlugin(SCENE scene, char* plugin_name)
{
    FUNCTION func;
    if (scene.get_function(func, plugin_name) && func.valid())
        return true;
    return false;
}

// IL: CPathRename.CopyString - managed string to an ANSI buffer, truncated and terminated.
char* CPathRename::CopyString(char* buffer, int length, String^ string)
{
    IntPtr ansi = Marshal::StringToHGlobalAnsi(string);
    strncpy(buffer, (char*)ansi.ToPointer(), length - 1);
    buffer[length - 1] = '\0';
    Marshal::FreeHGlobal(ansi);
    return buffer;
}
