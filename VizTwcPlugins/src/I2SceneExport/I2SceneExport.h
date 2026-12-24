// I2SceneExport.h - the native plugin class of I2SceneExport.evp (TWC i2 7.0.0.19713).
//
// Original: C++/CLI (VC9, /clr mixed image, .NET 2.0 runtime), no PDB. File names in this
// directory are INFERRED from the class names. The class is a native C++ class compiled to IL
// (all its methods are managed code in decomp_raw/I2SceneExport/-Module-.cs as
// CSceneExport.<method>); its size is 552 (metadata: struct CSceneExport, Size = 552, and
// evRegisterTotalSize(552)). Offsets below come from the IL field accesses.
#pragma once

#include <vcclr.h>
#include <evCommon.h>
#include <evObjects.h>

ref class I2SceneExporter;

class CSceneExport
{
public:
    static const char* const PLUGIN_NAME;     // ?PLUGIN_NAME@CSceneExport@@0PBDB   "I2SceneExport"
    static const char* const PLUGIN_FOLDER;   // ?PLUGIN_FOLDER@CSceneExport@@0PBDB "I2"
    static const char* const PLUGIN_INFO;     // ?PLUGIN_INFO@CSceneExport@@0PBDB

    CSceneExport();
    ~CSceneExport();

    static int Register();

    void OnUpdateUI();
    void OnChanged(int iVarID);
    void OnCommand(int nID);
    void OnExecPerField();
    void OnSave();

    // Scene resource list ("Files" parameter): the files Viz keeps with the scene.
    void AddFile(char* file);
    void RemoveFile(char* file);
    void RemoveAllFiles();

    char* GetMetadata() { return m_szMetadata; }
    void SetAdvanced(bool state) { m_bAdvanced = state; }

    // Helpers used by the managed scene wrappers (Container, Scene, ...).
    static char* fixPath(char* path);
    static bool SaveScreenshot(char* outputPath, float* screen_x, float* screen_y, float* screen_width, float* screen_height);
    static char* FullPath(CONTAINER node, char* path, int length);
    static char* GetFontPath(CONTAINER node, char* path, int length);
    static char* GetGeomPlugin(CONTAINER node, char* path, int length);
    static char* GetGeomPath(CONTAINER node, char* path, int length);
    static bool GetScreenBoudingBox(CONTAINER node, float* x, float* y, float* width, float* height);
    static bool FormatValue(char* value, int value_length, PLUGIN_PARAMETER* param, FUNCTION func);
    static bool GetPluginValue(CONTAINER node, char* plugin_name, char* param_name, char* param_value, int param_value_length);
    static System::Object^ GetPluginObject(ISceneExport::IScene^ iScene, PLUGIN_PARAMETER* param, FUNCTION func);
    static System::Object^ GetPluginObject(ISceneExport::IScene^ iScene, CONTAINER node, char* plugin_name, char* param_name);
    static System::Object^ GetPluginObject(ISceneExport::IScene^ iScene, SCENE scene, char* plugin_name, char* param_name);
    static bool SetPluginObject(CONTAINER node, char* plugin_name, char* param_name, System::Object^ value);
    static bool SetPluginObject(PLUGIN_PARAMETER* param, FUNCTION func, System::Object^ value);
    static bool SetPluginObject(SCENE scene, char* plugin_name, char* param_name, System::Object^ value);
    static bool HasGeometry(CONTAINER node, char* plugin_name, GEOMETRY* geom);
    static bool HasFunction(CONTAINER node, char* plugin_name, FUNCTION* func);
    static bool HasShader(CONTAINER node, char* plugin_name, SHADER* shader);
    static bool HasPlugin(CONTAINER node, char* plugin_name);
    static bool HasPlugin(SCENE scene, char* plugin_name);
    static char* CopyString(char* buffer, int length, System::String^ string);

public:
    // ---- plugin parameters, filled by Viz in registration order (see Register) ----
    int   m_iResolution;               // +0   radio "Resolution": 0 HD (1920x1080), 1 SD (720x486)
    void* m_pFiles;                    // +4   resources list "Files"
    char* m_szScenePath;               // +8   string "ScenePath" (hidden; the plugin writes it)
    char* m_szSceneInfo;               // +12  text "SceneInfo" (receives the export report)
    char* m_szMetadata;                // +16  string "Metadata"
    // ---- plugin state ----
    char  m_szScenePathBuffer[260];    // +20  INFERRED: never referenced by the code in the image
    char  m_szPreviewPath[260];        // +280 "<scene>_ScenePreview.jpg" (OnSave)
    SCENE m_scene;                     // +540
    gcroot<I2SceneExporter^> m_exporter; // +544
    bool  m_bDumpScene;                // +548 environment TWC_DUMP_SCENE=1: dump every field
    bool  m_bAdvanced;                 // +549 "Advanced" button toggles the Metadata field
    bool  m_bInitialized;              // +550 set by PLUGIN_INIT_FUNCTION after the constructor
};
