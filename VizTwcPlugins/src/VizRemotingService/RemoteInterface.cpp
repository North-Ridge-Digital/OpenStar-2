// RemoteInterface.cpp - VizRemotingService (the remoting entry object) and CurrentImpl.
#include "stdafx.h"
#include "RemoteInterface.h"

using namespace System::Diagnostics;

// IL 0x100028d0
VizRemotingService::VizRemotingService()
{
    Debug::WriteLine("VizRemotingService::VizRemotingService");
}

// IL 0x10002a68
Viz::Remoting::Current^ VizRemotingService::Current::get()
{
    return gcnew CurrentImpl();
}

// IL 0x10002a7c .. 0x10002aec: the Viz database roots
Directory^ VizRemotingService::ImageRoot::get() { return gcnew DirectoryImpl("IMAGE"); }
Directory^ VizRemotingService::SceneRoot::get() { return gcnew DirectoryImpl("SCENE"); }
Directory^ VizRemotingService::GeometryRoot::get() { return gcnew DirectoryImpl("GEOM"); }
Directory^ VizRemotingService::FontRoot::get() { return gcnew DirectoryImpl("FONT"); }
Directory^ VizRemotingService::MaterialRoot::get() { return gcnew DirectoryImpl("MATERIAL"); }

// IL 0x10002904
PluginParameter^ VizRemotingService::CreatePluginParameter(String^ pluginName, String^ pluginParam)
{
    throw gcnew NotImplementedException();
}

// IL 0x100028f0
void VizRemotingService::Log(String^ msg)
{
    Debug::WriteLine(msg);
}

// IL 0x10002918: IMAGE::operator=(char*) loads (or finds) the image by database path
Image^ VizRemotingService::OpenImage(String^ path)
{
    IMAGE image;
    {
        CString p(path);
        image = (char*)p;
    }
    return gcnew ImageImpl(image.id());
}

// IL 0x10002988
Font^ VizRemotingService::OpenFont(String^ path)
{
    FONT font;
    {
        CString p(path);
        font = (char*)p;
    }
    return gcnew FontImpl(font.id(), path);
}

// IL 0x100029f8: BASE::LoadFromLocation
Scene^ VizRemotingService::OpenScene(String^ path)
{
    SCENE scene;
    {
        CString p(path);
        scene.LoadFromLocation(p);
    }
    return gcnew SceneImpl(scene.id());
}

// ---------------------------------------------------------------- CurrentImpl

// IL 0x10002878: the scene the plugin's Viz instance has loaded
Viz::Remoting::Scene^ CurrentImpl::Scene::get()
{
    SCENE scene;
    scene.local();
    return gcnew SceneImpl(scene.id());
}

// IL 0x100028a4: CONTAINER::local() - the container a container plugin sits on; for this
// scene-less device plugin the id is not a container (README: "If you use this call in a
// Sceneplugin, the container will be invalid").
Viz::Remoting::Container^ CurrentImpl::Container::get()
{
    CONTAINER container;
    container.local();
    return gcnew ContainerImpl(container.id());
}
