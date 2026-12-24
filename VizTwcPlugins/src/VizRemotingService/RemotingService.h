// RemotingService.h - registers a well-known .NET remoting service type on a channel
// (internal ref class RemotingService, IL 0x100024a8..0x10002528).
#pragma once

ref class RemotingService
{
public:
    // IL 0x100024a8
    RemotingService(System::Type^ serviceType, System::String^ address,
                    System::Runtime::Remoting::Channels::IChannel^ channel)
    {
        this->serviceType = serviceType;
        this->address = address;
        this->channel = channel;
    }

    // IL 0x10002528: resolve the service assembly by name (the plugin is loaded from viz.exe's
    // plugin directory, outside the AppDomain's probing path), register the channel with
    // ensureSecurity = true and the type as a SingleCall well-known service under `address`.
    void Start()
    {
        System::AppDomain^ domain = nullptr;
        domain = System::AppDomain::CurrentDomain;
        domain->AssemblyResolve += gcnew System::ResolveEventHandler(this, &RemotingService::RemotingResolveEventHandler);
        System::Runtime::Remoting::Channels::ChannelServices::RegisterChannel(channel, true);
        System::Runtime::Remoting::RemotingConfiguration::RegisterWellKnownServiceType(
            serviceType, address, System::Runtime::Remoting::WellKnownObjectMode::SingleCall);
    }

    // IL 0x100024d0
    void Stop()
    {
        System::Runtime::Remoting::Channels::ChannelServices::UnregisterChannel(channel);
    }

    // IL 0x100024e8
    System::Reflection::Assembly^ RemotingResolveEventHandler(System::Object^ sender, System::ResolveEventArgs^ args)
    {
        if (args->Name->StartsWith(serviceType->Assembly->GetName()->Name))
            return serviceType->Assembly;
        return nullptr;
    }

private:
    System::String^ address;
    System::Type^ serviceType;
    System::Runtime::Remoting::Channels::IChannel^ channel;
};
