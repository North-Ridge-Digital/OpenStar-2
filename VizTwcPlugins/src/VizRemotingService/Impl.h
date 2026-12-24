// Impl.h - the Viz.Remoting object model (G:\OS2\VizRemotingInterface, original
// E:\Program Files (x86)\vizrt\viz\VizRemotingInterface.dll 1.0.0.0) implemented over the SDK
// wrapper classes. Each object is a MarshalByRefObject carrying only a Viz object id; every call
// builds a temporary SDK object with that id and calls into viz.exe. Calls arrive on .NET
// remoting worker threads and call the SDK directly, except DirectoryImpl and
// SceneImpl::Functions, which go through CVizRemotingService::SendCommand (render thread).
//
// Members that throw NotImplementedException in the original are kept as such (they share three
// folded IL bodies: 0x100027b8 setters/void, 0x100027cc getters, 0x100027e0 bool/value getters).
// Constructors and the Id getters are defined in the class body (their IL bodies sit together at
// 0x100025cc..0x100028a4, before the out-of-line methods). INFERRED: file split.
#pragma once

#include "CString.h"

using namespace System;
using namespace System::Collections::Generic;
using namespace Viz::Remoting;

#define NOT_IMPLEMENTED { throw gcnew NotImplementedException(); }

// ---------------------------------------------------------------- Container
public ref class ContainerImpl : public Container
{
public:
    ContainerImpl(int id) { this->id = id; }                 // IL 0x10002784

    virtual property int Id { int get() override { return id; } }   // IL 0x100027a0
    virtual property bool Valid { bool get() override; }

    virtual property bool Edited { bool get() override; void set(bool value) override; }
    virtual property bool Active { bool get() override; void set(bool value) override; }
    virtual property bool Show { bool get() override; void set(bool value) override; }
    virtual property String^ Name { String^ get() override; void set(String^ value) override; }

    virtual property Container^ Next { Container^ get() override; }
    virtual property Container^ Previous { Container^ get() override; }
    virtual property Container^ Up { Container^ get() override; }
    virtual property Container^ Down { Container^ get() override; }
    virtual property Container^ ForceUp { Container^ get() override; }
    virtual property Container^ ForceDown { Container^ get() override; }

    virtual Container^ CreateNext() override;
    virtual Container^ CreatePrevious() override;
    virtual Container^ CreateDown() override;
    virtual void DeleteFromTree() override;
    virtual void DeleteChildrenFromTree() override;
    virtual void Move(Container^ target, Container::TargetLocation where) override NOT_IMPLEMENTED
    virtual void Copy(Container^ target, Container::TargetLocation where) override NOT_IMPLEMENTED
    virtual void Copy(Container^ target) override NOT_IMPLEMENTED

    virtual property Viz::Remoting::Position^ Position { Viz::Remoting::Position^ get() override; void set(Viz::Remoting::Position^ value) override; }
    virtual property Viz::Remoting::Rotation^ Rotation { Viz::Remoting::Rotation^ get() override; void set(Viz::Remoting::Rotation^ value) override; }
    virtual property Viz::Remoting::Scaling^ Scaling { Viz::Remoting::Scaling^ get() override; void set(Viz::Remoting::Scaling^ value) override; }
    virtual property Viz::Remoting::Center^ Center { Viz::Remoting::Center^ get() override; void set(Viz::Remoting::Center^ value) override; }
    virtual property Viz::Remoting::Alpha^ Alpha { Viz::Remoting::Alpha^ get() override; void set(Viz::Remoting::Alpha^ value) override; }
    virtual property Viz::Remoting::Key^ Key { Viz::Remoting::Key^ get() override NOT_IMPLEMENTED void set(Viz::Remoting::Key^) override NOT_IMPLEMENTED }
    virtual property Viz::Remoting::Material^ Material { Viz::Remoting::Material^ get() override NOT_IMPLEMENTED void set(Viz::Remoting::Material^) override NOT_IMPLEMENTED }
    virtual property Viz::Remoting::Geometry^ Geometry { Viz::Remoting::Geometry^ get() override NOT_IMPLEMENTED void set(Viz::Remoting::Geometry^) override NOT_IMPLEMENTED }
    virtual property Viz::Remoting::Texture^ Texture { Viz::Remoting::Texture^ get() override NOT_IMPLEMENTED void set(Viz::Remoting::Texture^) override NOT_IMPLEMENTED }
    virtual property Viz::Remoting::Projector^ Projector { Viz::Remoting::Projector^ get() override NOT_IMPLEMENTED void set(Viz::Remoting::Projector^) override NOT_IMPLEMENTED }
    virtual property Viz::Remoting::ProjectionTarget^ ProjectionTarget { Viz::Remoting::ProjectionTarget^ get() override NOT_IMPLEMENTED void set(Viz::Remoting::ProjectionTarget^) override NOT_IMPLEMENTED }
    virtual property Viz::Remoting::Expert^ Expert { Viz::Remoting::Expert^ get() override NOT_IMPLEMENTED void set(Viz::Remoting::Expert^) override NOT_IMPLEMENTED }
    virtual property Viz::Remoting::Mask^ Mask { Viz::Remoting::Mask^ get() override NOT_IMPLEMENTED void set(Viz::Remoting::Mask^) override NOT_IMPLEMENTED }
    virtual property Viz::Remoting::MaskTarget^ MaskTarget { Viz::Remoting::MaskTarget^ get() override NOT_IMPLEMENTED void set(Viz::Remoting::MaskTarget^) override NOT_IMPLEMENTED }
    virtual property Viz::Remoting::ClipperTarget^ ClipperTarget { Viz::Remoting::ClipperTarget^ get() override NOT_IMPLEMENTED void set(Viz::Remoting::ClipperTarget^) override NOT_IMPLEMENTED }
    virtual property Viz::Remoting::WindowMask^ WindowMask { Viz::Remoting::WindowMask^ get() override NOT_IMPLEMENTED void set(Viz::Remoting::WindowMask^) override NOT_IMPLEMENTED }
    virtual property Viz::Remoting::GeoReference^ GeoReference { Viz::Remoting::GeoReference^ get() override NOT_IMPLEMENTED void set(Viz::Remoting::GeoReference^) override NOT_IMPLEMENTED }
    virtual property Viz::Remoting::ContainerFx^ ContainerFx { Viz::Remoting::ContainerFx^ get() override NOT_IMPLEMENTED void set(Viz::Remoting::ContainerFx^) override NOT_IMPLEMENTED }

    virtual property bool AlphaActive { bool get() override NOT_IMPLEMENTED void set(bool) override NOT_IMPLEMENTED }
    virtual property bool KeyActive { bool get() override NOT_IMPLEMENTED void set(bool) override NOT_IMPLEMENTED }
    virtual property bool GeometryActive { bool get() override NOT_IMPLEMENTED void set(bool) override NOT_IMPLEMENTED }
    virtual property bool ExpertActive { bool get() override NOT_IMPLEMENTED void set(bool) override NOT_IMPLEMENTED }
    virtual property bool MaskActive { bool get() override NOT_IMPLEMENTED void set(bool) override NOT_IMPLEMENTED }
    virtual property bool MaskTargetActive { bool get() override NOT_IMPLEMENTED void set(bool) override NOT_IMPLEMENTED }
    virtual property bool ClipperTargetActive { bool get() override NOT_IMPLEMENTED void set(bool) override NOT_IMPLEMENTED }
    virtual property bool WindowMaskActive { bool get() override NOT_IMPLEMENTED void set(bool) override NOT_IMPLEMENTED }
    virtual property bool GeoReferenceActive { bool get() override NOT_IMPLEMENTED void set(bool) override NOT_IMPLEMENTED }
    virtual property bool ContainerFxActive { bool get() override NOT_IMPLEMENTED void set(bool) override NOT_IMPLEMENTED }

    virtual property Vector3f AbsolutePosition { Vector3f get() override NOT_IMPLEMENTED }
    virtual property Vector3f AbsoluteRotation { Vector3f get() override NOT_IMPLEMENTED }
    virtual property Vector3f AbsoluteScaling { Vector3f get() override NOT_IMPLEMENTED }
    virtual property Matrix4x4^ Transformation { Matrix4x4^ get() override NOT_IMPLEMENTED void set(Matrix4x4^) override NOT_IMPLEMENTED }
    virtual property Matrix4x4^ TransformationInverse { Matrix4x4^ get() override NOT_IMPLEMENTED }

    virtual property IEnumerable<Function^>^ Functions { IEnumerable<Function^>^ get() override; }
    virtual property bool Open { bool get() override NOT_IMPLEMENTED }

    virtual Viz::Remoting::GeoReference^ GetClosestGeoReference(bool searchTree) override NOT_IMPLEMENTED
    virtual void SetTexture(int id, Viz::Remoting::Texture^ texture) override NOT_IMPLEMENTED
    virtual Viz::Remoting::Texture^ GetTexture(int id) override NOT_IMPLEMENTED

    virtual Function^ GetFunction(String^ name) override;
    virtual Function^ CreateFunction(String^ name) override;
    virtual bool DeleteFunction(String^ name) override;
    virtual bool DeleteFunction(Function^ func) override;

private:
    CONTAINER container();
    int id;
};

// ---------------------------------------------------------------- Scene
public ref class SceneImpl : public Scene
{
public:
    SceneImpl(int id) { this->id = id; }                     // IL 0x10002830

    virtual property int Id { int get() override { return id; } }   // IL 0x1000284c
    virtual property bool Valid { bool get() override; }
    virtual property String^ Name { String^ get() override; }
    virtual property Container^ Root { Container^ get() override; }
    virtual property Viz::Remoting::Stage^ Stage { Viz::Remoting::Stage^ get() override NOT_IMPLEMENTED }
    virtual property Viz::Remoting::Material^ BackgroundColor { Viz::Remoting::Material^ get() override NOT_IMPLEMENTED void set(Viz::Remoting::Material^) override NOT_IMPLEMENTED }
    virtual property Viz::Remoting::Texture^ BackgroundImage { Viz::Remoting::Texture^ get() override NOT_IMPLEMENTED void set(Viz::Remoting::Texture^) override NOT_IMPLEMENTED }
    virtual property bool BackgroundImageActive { bool get() override; void set(bool value) override; }
    virtual property Scene::AlphaClearValues AlphaClearValue { Scene::AlphaClearValues get() override; void set(Scene::AlphaClearValues value) override; }
    virtual property float Alpha { void set(float value) override; }
    virtual property int CurrentCamera { int get() override; void set(int value) override; }
    virtual property IEnumerable<Function^>^ Functions { IEnumerable<Function^>^ get() override; }

    virtual String^ ToString() override;                       // IL 0x100038a4

    virtual Scene::VideoFormat GetVideoFormat(int video) override NOT_IMPLEMENTED
    virtual void SetVideoFormat(int video, Scene::VideoFormat format) override NOT_IMPLEMENTED
    virtual Scene::VideoDownload GetVideoDownload(int video) override NOT_IMPLEMENTED
    virtual void SetVideoDownload(int video, Scene::VideoDownload download) override NOT_IMPLEMENTED

    virtual Function^ GetFunction(String^ name) override;
    virtual Function^ CreateFunction(String^ name) override;
    virtual bool DeleteFunction(String^ name) override;
    virtual bool DeleteFunction(Function^ func) override;

private:
    SCENE scene();
    int id;
};

// ---------------------------------------------------------------- Function
public ref class FunctionImpl : public Function
{
public:
    FunctionImpl(int id) { this->id = id; }                  // IL 0x100026b4

    virtual property int Id { int get() override { return id; } }   // IL 0x100026d0
    virtual property bool Valid { bool get() override; }
    virtual property String^ Type { String^ get() override; }
    virtual property IEnumerable<String^>^ ParameterNames { IEnumerable<String^>^ get() override; }

    virtual bool Get(PluginParameter^ param) override NOT_IMPLEMENTED
    virtual bool Set(PluginParameter^ param) override NOT_IMPLEMENTED
    virtual Object^ Get(String^ param) override NOT_IMPLEMENTED
    virtual bool Set(String^ param, Object^ value) override NOT_IMPLEMENTED

private:
    FUNCTION function();
    int id;
};

// ---------------------------------------------------------------- Image / Font
public ref class ImageImpl : public Image
{
public:
    ImageImpl(int id) { this->id = id; }                     // IL 0x100025cc

    virtual property int Id { int get() override { return id; } }   // IL 0x1000260c
    virtual property bool Valid { bool get() override; }
    virtual property Vector2i Size { Vector2i get() override; }
    virtual property String^ Location { String^ get() override; }
    virtual void Close() override;

private:
    IMAGE image();
    int id;
};

public ref class FontImpl : public Font
{
public:
    FontImpl(int id, String^ loc) { this->id = id; this->loc = loc; }   // IL 0x10002624

    virtual property int Id { int get() override { return id; } }   // IL 0x1000266c
    virtual property bool Valid { bool get() override; }
    virtual property String^ Location { String^ get() override { return loc; } }   // IL 0x10002684
    virtual bool HasCharacter(wchar_t c) override;
    virtual void Close() override;

private:
    FONT font();
    int id;
    String^ loc;
};

// ---------------------------------------------------------------- transformation channels
public ref class PositionImpl : public Position
{
public:
    PositionImpl(int id) { this->id = id; }                  // IL 0x100026e8
    virtual property int Id { int get() override { return id; } }   // IL 0x10002704
    virtual property bool Valid { bool get() override; }
    virtual property Vector3f Value { Vector3f get() override; void set(Vector3f value) override; }
    virtual property Viz::Remoting::Animation^ Animation { Viz::Remoting::Animation^ get() override NOT_IMPLEMENTED }
private:
    VIZ_POSITION position();
    int id;
};

public ref class RotationImpl : public Rotation
{
public:
    RotationImpl(int id) { this->id = id; }                  // IL 0x1000271c
    virtual property int Id { int get() override { return id; } }   // IL 0x10002738
    virtual property bool Valid { bool get() override; }
    virtual property Vector3f Value { Vector3f get() override; void set(Vector3f value) override; }
    virtual property Viz::Remoting::Animation^ Animation { Viz::Remoting::Animation^ get() override NOT_IMPLEMENTED }
private:
    ROTATION rotation();
    int id;
};

public ref class ScalingImpl : public Scaling
{
public:
    ScalingImpl(int id) { this->id = id; }                   // IL 0x10002750
    virtual property int Id { int get() override { return id; } }   // IL 0x1000276c
    virtual property bool Valid { bool get() override; }
    virtual property Vector3f Value { Vector3f get() override; void set(Vector3f value) override; }
    virtual property Viz::Remoting::Animation^ Animation { Viz::Remoting::Animation^ get() override NOT_IMPLEMENTED }
private:
    SCALING scaling();
    int id;
};

public ref class CenterImpl : public Center
{
public:
    CenterImpl(int id) { this->id = id; }                    // IL 0x10003bd4
    virtual property int Id { int get() override { return id; } }   // IL 0x10003bf0
    virtual property bool Valid { bool get() override; }
    virtual property Vector3f Value { Vector3f get() override; void set(Vector3f value) override; }
    virtual property Viz::Remoting::Animation^ Animation { Viz::Remoting::Animation^ get() override NOT_IMPLEMENTED }   // IL 0x10003c08 (own body)
private:
    CENTER center();
    int id;
};

public ref class AlphaImpl : public Alpha
{
public:
    AlphaImpl(int id) { this->id = id; }                     // IL 0x10003b0c
    virtual property int Id { int get() override { return id; } }   // IL 0x10003b28
    virtual property bool Valid { bool get() override; }
    virtual property float Value { float get() override; void set(float value) override; }
private:
    ALPHA alpha();
    int id;
};

// ---------------------------------------------------------------- Current / Directory / File
public ref class CurrentImpl : public Current
{
public:
    CurrentImpl() {}                                          // IL 0x10002864
    virtual property Viz::Remoting::Scene^ Scene { Viz::Remoting::Scene^ get() override; }
    virtual property Viz::Remoting::Container^ Container { Viz::Remoting::Container^ get() override; }
};

public ref class FileImpl : public File
{
public:
    FileImpl(String^ path) { this->path = path; }            // IL 0x10003cd8
    virtual property String^ Name { String^ get() override { return nullptr; } }   // IL 0x10003d0c
    virtual property String^ Path { String^ get() override { return path; } }      // IL 0x10003cf4
private:
    String^ path;
};

public ref class DirectoryImpl : public Directory
{
public:
    DirectoryImpl(String^ path) { this->path = path; }       // IL 0x10003d1c
    virtual property String^ Name { String^ get() override { return nullptr; } }   // IL 0x10003d50
    virtual property String^ Path { String^ get() override { return path; } }      // IL 0x10003d38
    virtual property IEnumerable<Directory^>^ Directories { IEnumerable<Directory^>^ get() override; }
    virtual property IEnumerable<File^>^ Files { IEnumerable<File^>^ get() override; }
private:
    String^ path;
};
