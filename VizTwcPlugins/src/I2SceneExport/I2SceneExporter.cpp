// I2SceneExporter.cpp - bridge from the native plugin class to SharpSceneExport.
//
// INFERRED file name; its string literals are the ?A0x2a7f2f93.unnamed-global-0..2 items of
// decomp_raw/I2SceneExport/-Module-.cs ("Error\n", "%s\n", "%s"), so it is its own translation unit.
#include "I2SceneExporter.h"
#include "Common.h"

#include <evPlugin_EVEREST.h>

using namespace System;
using namespace System::Runtime::InteropServices;
using namespace ISceneExport;

// SharpSceneExport's constructor loads <scene>_SceneRefs.xml; a failure leaves sharpExporter null
// (and every later call then throws NullReferenceException, caught by the plugin class).
I2SceneExporter::I2SceneExporter(CPluginHost* exporter, const char* scenePath)
{
    scene = gcnew CurrentScene(exporter, scenePath);
    this->exporter = exporter;
    try
    {
        sharpExporter = gcnew ::SharpSceneExport::SharpSceneExport(this);
    }
    catch (Exception^ ex)
    {
        sharpExporter = nullptr;
        EVEREST::viz_printf("Error\n");
        EVEREST::viz_printf("%s\n", ex->ToString());
    }
}

IScene^ I2SceneExporter::Scene::get()
{
    return scene;
}

String^ I2SceneExporter::Save(String^ path, float x, float y, float width, float height)
{
    return sharpExporter->Save(path, x, y, width, height);
}

void I2SceneExporter::Dump()
{
    sharpExporter->Dump();
}

void I2SceneExporter::DumpFull()
{
    sharpExporter->DumpFull();
}

void I2SceneExporter::FixTextures()
{
    sharpExporter->FixTextures();
}

#ifdef I2PATHRENAME
// decomp_raw/I2PathRename/I2SceneExporter.cs
String^ I2SceneExporter::SDPath(String^ oldPath, String^ newPath)
{
    return sharpExporter->SDPath(oldPath, newPath);
}
#endif

IScene^ I2SceneExporter::GetScene(String^ path)
{
    return gcnew ::Scene(exporter, path);
}

void I2SceneExporter::Log(String^ msg)
{
    IntPtr ansi = Marshal::StringToHGlobalAnsi(msg);
    EVEREST::viz_printf("%s", (char*)ansi.ToPointer());
    Marshal::FreeHGlobal(ansi);
}
