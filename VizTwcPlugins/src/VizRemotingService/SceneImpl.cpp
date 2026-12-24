// SceneImpl.cpp - Viz.Remoting.Scene over the SDK class SCENE.
// Addresses are the IL bodies of SceneImpl (decomp_raw/VizRemotingService/SceneImpl.cs).
#include "stdafx.h"
#include "Impl.h"
#include "VizRemotingService.h"

// IL 0x10002c3c (private helper)
SCENE SceneImpl::scene()
{
    SCENE s;
    s.id() = id;
    return s;
}

// IL 0x10003818
String^ SceneImpl::Name::get()
{
    char* value = NULL;
    if (scene().get_name((const char**)&value))
        return gcnew String(value);
    return nullptr;
}

// IL 0x10003844
bool SceneImpl::Valid::get()
{
    return scene().valid() != 0;
}

// IL 0x10003868
Container^ SceneImpl::Root::get()
{
    CONTAINER root;
    if (scene().get_root(root))
        return gcnew ContainerImpl(root.id());
    return nullptr;
}

// IL 0x100038a4
String^ SceneImpl::ToString()
{
    return Name;
}

// IL 0x100038bc
bool SceneImpl::BackgroundImageActive::get()
{
    bool result = false;
    scene().get_background_image_active(&result);
    return result;
}

// IL 0x100038e0
void SceneImpl::BackgroundImageActive::set(bool value)
{
    scene().set_background_image_active(value);
}

// IL 0x100038fc: SCENE::alpha_clear_value and Scene.AlphaClearValues share values
// (VIRTUAL/FULLSCREEN/OVERLAY = 0/1/2)
Scene::AlphaClearValues SceneImpl::AlphaClearValue::get()
{
    SCENE::alpha_clear_value value = (SCENE::alpha_clear_value)0;
    scene().get_alpha_clear_value((int*)&value);
    return (Scene::AlphaClearValues)value;
}

// IL 0x10003920
void SceneImpl::AlphaClearValue::set(Scene::AlphaClearValues value)
{
    scene().set_alpha_clear_value((int)value);
}

// IL 0x1000393c
void SceneImpl::Alpha::set(float value)
{
    scene().set_background_alpha(value);
}

// IL 0x10003958
int SceneImpl::CurrentCamera::get()
{
    int result = 0;
    scene().get_current_camera(&result);
    return result;
}

// IL 0x1000397c
void SceneImpl::CurrentCamera::set(int value)
{
    scene().set_current_camera(value);
}

// IL 0x10003998
Function^ SceneImpl::GetFunction(String^ name)
{
    FUNCTION f;
    int found;
    {
        CString n(name);
        found = scene().get_function(f, n);
    }
    if (found)
        return gcnew FunctionImpl(f.id());
    return nullptr;
}

// IL 0x10003a18
Function^ SceneImpl::CreateFunction(String^ name)
{
    int created;
    {
        CString n(name);
        created = scene().create_function(n);
    }
    if (created)
        return GetFunction(name);
    return nullptr;
}

// IL 0x10003af0
bool SceneImpl::DeleteFunction(Function^ func)
{
    return DeleteFunction(func->Type);
}

// IL 0x10003a88
bool SceneImpl::DeleteFunction(String^ name)
{
    CString n(name);
    return scene().delete_function(n) != 0;
}

// IL 0x10003f90 (own translation unit, literals ?A0x85e00097): the SCENE wrapper has no
// "list functions" call, so the scene plugins are listed with the Viz command
// "1 #<id>*FUNCTION GET" on the render thread; every "FUNCTION*<name>" token of the answer
// (name up to the next blank) is resolved with GetFunction. Unknown names are skipped.
IEnumerable<Function^>^ SceneImpl::Functions::get()
{
    List<Function^>^ list = nullptr;
    String^ name = nullptr;
    Function^ function = nullptr;
    CString* answer = NULL;
    char command[256];
    _snprintf(command, 256, "1 #%d*FUNCTION GET", id);
    if (!CVizRemotingService::SendCommand(command, &answer) || answer == NULL)
        throw gcnew Exception();
    list = gcnew List<Function^>();
    for (char* p = (char*)strstr((const char*)*answer, "FUNCTION*"); p != NULL; p = strstr(p + 9, "FUNCTION*"))
    {
        name = String::Empty;
        char* end = strchr(p, ' ');
        if (end == NULL)
            name = gcnew String(p + 9);
        else
            name = gcnew String(p, 9, (int)(end - p - 9));
        function = GetFunction(name);
        if (function != nullptr)
            list->Add(function);
    }
    delete answer;
    return list;
}
