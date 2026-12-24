// RemoteInterface.h - the well-known remoting object (public ref class VizRemotingService :
// Viz.Remoting.VizRemoteInterface), published SingleCall at tcp://<host>:2901/Viz by
// CVizRemotingService. SingleCall: a new instance serves every call.
#pragma once

#include "Impl.h"

public ref class VizRemotingService : public VizRemoteInterface
{
public:
    VizRemotingService();

    virtual property Viz::Remoting::Current^ Current { Viz::Remoting::Current^ get() override; }
    virtual property Directory^ ImageRoot { Directory^ get() override; }
    virtual property Directory^ SceneRoot { Directory^ get() override; }
    virtual property Directory^ GeometryRoot { Directory^ get() override; }
    virtual property Directory^ FontRoot { Directory^ get() override; }
    virtual property Directory^ MaterialRoot { Directory^ get() override; }

    virtual PluginParameter^ CreatePluginParameter(String^ pluginName, String^ pluginParam) override;
    virtual Image^ OpenImage(String^ path) override;
    virtual Font^ OpenFont(String^ path) override;
    virtual Scene^ OpenScene(String^ path) override;
    virtual void Log(String^ msg) override;
};
