// I2SceneExporter.h - the public ISceneExporter implementation handed to SharpSceneExport.
//
// INFERRED file name; decomp_raw/I2SceneExport/I2SceneExporter.cs (and
// decomp_raw/I2PathRename/I2SceneExporter.cs, which adds SDPath).
#pragma once

#include "SceneObjects.h"

#using <System.dll>

ref class CurrentScene;

public ref class I2SceneExporter : ISceneExport::ISceneExporter
{
private:
    CPluginHost* exporter;
    ::SharpSceneExport::SharpSceneExport^ sharpExporter;
    CurrentScene^ scene;

public:
    virtual property ISceneExport::IScene^ Scene { ISceneExport::IScene^ get(); }

    I2SceneExporter(CPluginHost* exporter, const char* scenePath);

    System::String^ Save(System::String^ path, float x, float y, float width, float height);
    void Dump();
    void DumpFull();
    void FixTextures();
#ifdef I2PATHRENAME
    System::String^ SDPath(System::String^ oldPath, System::String^ newPath);
#endif

    virtual ISceneExport::IScene^ GetScene(System::String^ path);
    virtual void Log(System::String^ msg);
};
