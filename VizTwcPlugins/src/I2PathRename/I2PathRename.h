// I2PathRename.h - the native plugin class of I2PathRename.evp (TWC i2 7.0.0.19713).
//
// Original: C++/CLI (VC9, /clr mixed image, .NET 2.0 runtime), no PDB; file names INFERRED.
// A copy of I2SceneExport's CSceneExport, renamed CPathRename and cut down to a "rename asset
// paths" tool: decomp_raw/I2PathRename/-Module-.cs has the same helper set minus
// GetMetadata/SetAdvanced; its resource-list functions are empty and OnSave does nothing.
// Size 544 (struct CPathRename, Size = 544; evRegisterTotalSize(544)).
#pragma once

#include <vcclr.h>
#include <evCommon.h>
#include <evObjects.h>

ref class I2SceneExporter;

class CPathRename
{
public:
    static const char* const PLUGIN_NAME;     // ?PLUGIN_NAME@CPathRename@@0PBDB   "I2PathRename"
    static const char* const PLUGIN_FOLDER;   // ?PLUGIN_FOLDER@CPathRename@@0PBDB "I2"
    static const char* const PLUGIN_INFO;     // ?PLUGIN_INFO@CPathRename@@0PBDB

    CPathRename();
    ~CPathRename();

    static int Register();

    void OnUpdateUI();
    void OnChanged(int iVarID);
    void OnCommand(int nID);
    void OnExecPerField();
    void OnSave();

    void AddFile(char* file);
    void RemoveFile(char* file);
    void RemoveAllFiles();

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
    // ---- plugin parameters, in registration order ----
    char* m_szOldPath;                 // +0   string "oldPath"
    char* m_szNewPath;                 // +4   string "newPath"
    char* m_szScenePath;               // +8   string "ScenePath" (hidden)
    // ---- plugin state ----
    char  m_szScenePathBuffer[260];    // +12  INFERRED: never referenced
    char  m_szPreviewPath[260];        // +272 only cleared by the constructor (left over from CSceneExport)
    SCENE m_scene;                     // +532
    gcroot<I2SceneExporter^> m_exporter; // +536
    bool  m_bDumpScene;                // +540 cleared, never set: OnExecPerField's rename never fires
    bool  m_bInitialized;              // +541 set by PLUGIN_INIT_FUNCTION after the constructor
};
