// SceneObjects.h - managed wrappers that expose the Viz scene to SharpSceneExport through the
// ISceneExport interfaces (ISceneExport.dll).
//
// INFERRED file name. All classes are `internal` ref classes in the original image
// (decomp_raw/I2SceneExport/<Class>.cs); each wraps a Viz object id and re-creates the SDK
// handle on demand (private container()/image()/... helpers), so no native handle is kept in the
// managed objects.
//
// This header and SceneObjects.cpp / Director.cpp / I2SceneExporter.cpp are shared by
// I2SceneExport.evp and I2PathRename.evp: the two images contain the same classes, differing only
// in the native plugin class they call (CSceneExport / CPathRename; decomp_raw diff shows only
// attribute order changes) and in I2SceneExporter::SDPath (I2PathRename only). The original
// projects most likely carried copies; sharing them through CPluginHost is a reconstruction choice.
#pragma once

#ifdef I2PATHRENAME
#include "..\I2PathRename\I2PathRename.h"
typedef CPathRename CPluginHost;
#else
#include "I2SceneExport.h"
typedef CSceneExport CPluginHost;
#endif

#using <System.dll>

using namespace System;
using namespace System::Collections::Generic;
using namespace ISceneExport;

// decomp_raw/I2SceneExport/Image.cs
ref class Image : IImage
{
private:
    int id;

public:
    virtual property int Id { int get() { return id; } }
    virtual property int Height { int get(); }
    virtual property int Width { int get(); }
    virtual property String^ DynamicScenePath { String^ get(); }
    virtual property String^ BlendPath { String^ get(); }
    virtual property String^ AlphaPath { String^ get(); }
    virtual property String^ Path { String^ get(); }
    virtual property bool Valid { bool get(); }

    Image(IMAGE image);
    Image(int id);
    virtual String^ ToString() override;

private:
    IMAGE image();
};

// decomp_raw/I2SceneExport/Texture.cs
ref class Texture : ITexture
{
private:
    int id;

public:
    virtual property int Id { int get() { return id; } }
    virtual property IImage^ Image { IImage^ get(); }
    virtual property int ImageHeight { int get(); }
    virtual property int ImageWidth { int get(); }
    virtual property TextureCompression Compression { TextureCompression get(); void set(TextureCompression value); }
    virtual property TextureOptimization Optimization { void set(TextureOptimization value); }
    virtual property bool Valid { bool get(); }

    Texture(TEXTURE texture);
    Texture(int id);
    virtual String^ ToString() override;

private:
    TEXTURE texture();
};

// decomp_raw/I2SceneExport/DirectorSoundClip.cs
ref class DirectorSoundClip : IDirectorSoundClip
{
private:
    unsigned int frame;
    float start;
    float end;
    String^ filename;

public:
    virtual property float ClipEndOffset { float get() { return end; } }
    virtual property float ClipStartOffset { float get() { return start; } }
    virtual property unsigned int Duration { unsigned int get(); }
    virtual property unsigned int Frame { unsigned int get() { return frame; } }
    virtual property String^ FileName { String^ get() { return filename; } }

    DirectorSoundClip(int id, float frame, float start, float end, String^ filename);
    virtual String^ ToString() override;
};

// decomp_raw/I2SceneExport/DirectorSoundClipReader.cs
ref class DirectorSoundClipReader
{
private:
    int index;
    String^ data;

public:
    DirectorSoundClipReader(String^ data);
    DirectorSoundClip^ Read();
    int ReadInt();
    float ReadFloat();
    String^ ReadFilename();
};

// decomp_raw/I2SceneExport/DirectorSoundTrack.cs
ref class DirectorSoundTrack : IDirectorSoundTrack
{
private:
    int channel;
    int id;
    List<IDirectorSoundClip^>^ clips;

public:
    virtual property IList<IDirectorSoundClip^>^ Clips { IList<IDirectorSoundClip^>^ get() { return clips; } }
    virtual property int Channel { int get() { return channel; } }
    virtual property String^ Name { String^ get(); }

    DirectorSoundTrack(int channel, int id, const char* clipString);
    virtual String^ ToString() override;
};

// decomp_raw/I2SceneExport/DirectorEvent.cs
ref class DirectorEvent : IDirectorEvent
{
private:
    int id;

public:
    virtual property DirectorEventDirection Direction { DirectorEventDirection get(); }
    virtual property DirectorEventType Type { DirectorEventType get(); }
    virtual property unsigned int Duration { unsigned int get(); }
    virtual property unsigned int Frame { unsigned int get(); }
    virtual property String^ Name { String^ get(); }

    DirectorEvent(int id);
    virtual String^ ToString() override;

private:
    bool GetData(String^% name, unsigned int% start, DirectorEventType% type, DirectorEventDirection% direction, unsigned int% duration);
};

// decomp_raw/I2SceneExport/Director.cs
ref class Director : IDirector
{
private:
    IScene^ scene;
    int id;

public:
    virtual property IList<IDirectorSoundTrack^>^ Tracks { IList<IDirectorSoundTrack^>^ get(); }
    virtual property IList<IDirectorEvent^>^ Events { IList<IDirectorEvent^>^ get(); }
    virtual property unsigned int Duration { unsigned int get(); }
    virtual property unsigned int Start { unsigned int get(); }
    virtual property IScene^ Scene { IScene^ get() { return scene; } }
    virtual property String^ Name { String^ get(); }
    virtual property bool Valid { bool get(); }

    Director(IScene^ scene, DIRECTOR director);
    virtual String^ ToString() override;

private:
    DIRECTOR director();
};

// decomp_raw/I2SceneExport/Stage.cs
ref class Stage : IStage
{
private:
    int id;
    IScene^ scene;

public:
    virtual property IScene^ Scene { IScene^ get() { return scene; } }
    virtual property IList<IDirector^>^ Directors { IList<IDirector^>^ get(); }
    virtual property bool Valid { bool get(); }

    Stage(IScene^ scene, STAGE stage);
    virtual IDirector^ FindDirector(String^ name);

private:
    STAGE stage();
};

// decomp_raw/I2SceneExport/Container.cs
ref class Container : IContainer
{
private:
    int id;
    IScene^ scene;

public:
    virtual property int Id { int get() { return id; } }
    virtual property ITexture^ Texture { ITexture^ get(); }
    virtual property int ImageHeight { int get(); }
    virtual property int ImageWidth { int get(); }
    virtual property ::ISceneExport::ScreenBoudingBox ScreenBoudingBox { ::ISceneExport::ScreenBoudingBox get(); }
    virtual property IDirector^ Director { IDirector^ get(); }
    virtual property IContainer^ Parent { IContainer^ get(); }
    virtual property IList<String^>^ FunctionPlugins { IList<String^>^ get(); }
    virtual property IList<IContainer^>^ Children { IList<IContainer^>^ get(); }
    virtual property IContainer^ NextSibling { IContainer^ get(); }
    virtual property IContainer^ FirstChild { IContainer^ get(); }
    virtual property String^ DynamicTextureScenePath { String^ get(); }
    virtual property String^ GeomPlugin { String^ get(); }
    virtual property String^ GeomPath { String^ get(); }
    virtual property String^ FontPath { String^ get(); }
    virtual property String^ ImageBlendPath { String^ get(); }
    virtual property String^ ImageAlphaPath { String^ get(); }
    virtual property String^ ImagePath { String^ get(); }
    virtual property String^ Path { String^ get(); }
    virtual property IScene^ Scene { IScene^ get() { return scene; } }
    virtual property bool Visible { bool get(); }
    virtual property bool Valid { bool get(); }
    virtual property String^ Name { String^ get(); }

    Container(IScene^ scene, CONTAINER container);
    Container(IScene^ scene, int id);
    Container(IScene^ scene);

    virtual bool SendCmd(String^ cmd);
    virtual bool HasPlugin(String^ pluginName);
    virtual Object^ GetPluginValue(String^ pluginName, String^ paramName);
    virtual bool SetPluginValue(String^ pluginName, String^ paramName, Object^ value);
    virtual String^ ToString() override;

private:
    CONTAINER container();
};

// decomp_raw/I2SceneExport/CurrentScene.cs - the scene the plugin lives in (ISceneExporter.Scene).
ref class CurrentScene : IScene
{
private:
    int id;
    CPluginHost* exporter;
    String^ scenePath;

public:
    virtual property ::ISceneExport::WindowSize WindowSize { ::ISceneExport::WindowSize get(); }
    virtual property IStage^ Stage { IStage^ get(); }
    virtual property IContainer^ Root { IContainer^ get(); }
    virtual property bool Valid { bool get(); }
    virtual property String^ Path { String^ get() { return scenePath; } }
    virtual property String^ Name { String^ get(); }

    CurrentScene(CPluginHost* exporter, const char* savedScenePath);

    virtual bool HasPlugin(String^ pluginName);
    virtual Object^ GetPluginValue(String^ pluginName, String^ paramName);
    virtual bool SetPluginValue(String^ pluginName, String^ paramName, Object^ value);
    virtual String^ ToString() override;
    virtual IContainer^ GetContainer(String^ path);
    virtual void AddFile(String^ fileName);
    virtual void RemoveFile(String^ fileName);
    virtual void RemoveAllFiles();
    virtual void Close();

private:
    SCENE scene();
};

// decomp_raw/I2SceneExport/Scene.cs - another scene addressed by path (ISceneExporter.GetScene);
// only Root/GetContainer/WindowSize/Close are functional, everything goes through send_command.
ref class Scene : IScene
{
private:
    CPluginHost* exporter;
    String^ scenePath;

public:
    virtual property ::ISceneExport::WindowSize WindowSize { ::ISceneExport::WindowSize get(); }
    virtual property IStage^ Stage { IStage^ get() { return nullptr; } }
    virtual property IContainer^ Root { IContainer^ get(); }
    virtual property bool Valid { bool get() { return true; } }
    virtual property String^ Path { String^ get() { return scenePath; } }
    virtual property String^ Name { String^ get() { return scenePath; } }

    Scene(CPluginHost* exporter, String^ scenePath);

    virtual bool HasPlugin(String^ pluginName);
    virtual Object^ GetPluginValue(String^ pluginName, String^ paramName);
    virtual bool SetPluginValue(String^ pluginName, String^ paramName, Object^ value);
    virtual String^ ToString() override;
    virtual IContainer^ GetContainer(String^ path);
    virtual void AddFile(String^ fileName);
    virtual void RemoveFile(String^ fileName);
    virtual void RemoveAllFiles();
    virtual void Close();
};
