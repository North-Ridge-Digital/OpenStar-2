// ContainerImpl.cpp - Viz.Remoting.Container over the SDK class CONTAINER.
// Addresses are the IL bodies of ContainerImpl (decomp_raw/VizRemotingService/ContainerImpl.cs).
#include "stdafx.h"
#include "Impl.h"

// IL 0x10002c10 (private helper): a CONTAINER bound to this object's id
CONTAINER ContainerImpl::container()
{
    CONTAINER c;
    c.id() = id;
    return c;
}

// IL 0x10003064 get_Valid
bool ContainerImpl::Valid::get()
{
    return container().valid() != 0;
}

// IL 0x10003088 get_Edited
bool ContainerImpl::Edited::get()
{
    bool result = false;
    container().get_edited(&result);
    return result;
}

// IL 0x100030ac: only "true" is supported (CONTAINER::set_edited has no argument)
void ContainerImpl::Edited::set(bool value)
{
    if (value)
    {
        container().set_edited();
        return;
    }
    throw gcnew Exception();
}

// IL 0x100030d4 get_Active
bool ContainerImpl::Active::get()
{
    int value = 0;
    container().get_active(&value);
    return value != 0;
}

// IL 0x100030fc
void ContainerImpl::Active::set(bool value)
{
    container().set_active(value ? 1 : 0);
}

// IL 0x10003118 get_Show
bool ContainerImpl::Show::get()
{
    int value = 0;
    container().get_show(&value);
    return value != 0;
}

// IL 0x10003140
void ContainerImpl::Show::set(bool value)
{
    container().set_show(value ? 1 : 0);
}

// IL 0x1000315c
String^ ContainerImpl::Name::get()
{
    char* value = NULL;
    if (container().get_name(&value))
        return gcnew String(value);
    return nullptr;
}

// IL 0x10003188
void ContainerImpl::Name::set(String^ value)
{
    CString name(value);
    container().set_name(name);
}

// IL 0x100031e8 Next, 0x1000321c Previous, 0x10003250 Up, 0x10003284 Down, 0x100032b8 ForceUp,
// 0x100032ec ForceDown: tree navigation, each on a copy of this container
Container^ ContainerImpl::Next::get()
{
    CONTAINER c = container();
    if (c.next())
        return gcnew ContainerImpl(c.id());
    return nullptr;
}

Container^ ContainerImpl::Previous::get()
{
    CONTAINER c = container();
    if (c.prev())
        return gcnew ContainerImpl(c.id());
    return nullptr;
}

Container^ ContainerImpl::Up::get()
{
    CONTAINER c = container();
    if (c.level_up())
        return gcnew ContainerImpl(c.id());
    return nullptr;
}

Container^ ContainerImpl::Down::get()
{
    CONTAINER c = container();
    if (c.level_down())
        return gcnew ContainerImpl(c.id());
    return nullptr;
}

// "_2" variants also travel into merged objects (evPlugin_CONTAINER.h)
Container^ ContainerImpl::ForceUp::get()
{
    CONTAINER c = container();
    if (c.level_up_2())
        return gcnew ContainerImpl(c.id());
    return nullptr;
}

Container^ ContainerImpl::ForceDown::get()
{
    CONTAINER c = container();
    if (c.level_down_2())
        return gcnew ContainerImpl(c.id());
    return nullptr;
}

// IL 0x10003320
Container^ ContainerImpl::CreateNext()
{
    CONTAINER c = container();
    if (c.add_next())
        return gcnew ContainerImpl(c.id());
    return nullptr;
}

// IL 0x10003354
Container^ ContainerImpl::CreatePrevious()
{
    CONTAINER c = container();
    if (c.add_prev())
        return gcnew ContainerImpl(c.id());
    return nullptr;
}

// IL 0x10003388
Container^ ContainerImpl::CreateDown()
{
    CONTAINER c = container();
    if (c.add_level_down())
        return gcnew ContainerImpl(c.id());
    return nullptr;
}

// IL 0x100033bc
void ContainerImpl::DeleteFromTree()
{
    CONTAINER c = container();
    c.delete_all();
}

// IL 0x100033dc
void ContainerImpl::DeleteChildrenFromTree()
{
    CONTAINER c = container();
    c.delete_under();
}

// IL 0x100033fc / 0x10003438 and the same pattern for rotation, scaling, center, alpha
// (0x1000346c .. 0x100035f8): get returns a wrapper of the channel object's id, set binds the
// given wrapper's id to this container.
Viz::Remoting::Position^ ContainerImpl::Position::get()
{
    VIZ_POSITION p;
    if (container().get_position(p))
        return gcnew PositionImpl(p.id());
    return nullptr;
}

void ContainerImpl::Position::set(Viz::Remoting::Position^ value)
{
    VIZ_POSITION p;
    p.id() = value->Id;
    container().set_position(p);
}

Viz::Remoting::Rotation^ ContainerImpl::Rotation::get()
{
    ROTATION r;
    if (container().get_rotation(r))
        return gcnew RotationImpl(r.id());
    return nullptr;
}

void ContainerImpl::Rotation::set(Viz::Remoting::Rotation^ value)
{
    ROTATION r;
    r.id() = value->Id;
    container().set_rotation(r);
}

Viz::Remoting::Scaling^ ContainerImpl::Scaling::get()
{
    SCALING s;
    if (container().get_scaling(s))
        return gcnew ScalingImpl(s.id());
    return nullptr;
}

void ContainerImpl::Scaling::set(Viz::Remoting::Scaling^ value)
{
    SCALING s;
    s.id() = value->Id;
    container().set_scaling(s);
}

Viz::Remoting::Center^ ContainerImpl::Center::get()
{
    CENTER c;
    if (container().get_center(c))
        return gcnew CenterImpl(c.id());
    return nullptr;
}

void ContainerImpl::Center::set(Viz::Remoting::Center^ value)
{
    CENTER c;
    c.id() = value->Id;
    container().set_center(c);
}

Viz::Remoting::Alpha^ ContainerImpl::Alpha::get()
{
    ALPHA a;
    if (container().get_alpha(a))
        return gcnew AlphaImpl(a.id());
    return nullptr;
}

void ContainerImpl::Alpha::set(Viz::Remoting::Alpha^ value)
{
    ALPHA a;
    a.id() = value->Id;
    container().set_alpha(a);
}

// IL 0x1000362c get_Functions: up to 128 function plugins of the container. The loop tests valid() before
// the bound, exactly as the IL does.
IEnumerable<Function^>^ ContainerImpl::Functions::get()
{
    List<Function^>^ list = nullptr;
    FUNCTION functions[128];
    list = gcnew List<Function^>();
    if (container().get_functions(functions, 128))
    {
        for (int i = 0; functions[i].valid() && i < 128; i++)
            list->Add(gcnew FunctionImpl(functions[i].id()));
    }
    return list;
}

// IL 0x100036a4 GetFunction, 0x10003724 CreateFunction, 0x100037fc DeleteFunction(Function),
// 0x10003794 DeleteFunction(String)
Function^ ContainerImpl::GetFunction(String^ name)
{
    FUNCTION f;
    int found;
    {
        CString n(name);
        found = container().get_function(f, n);
    }
    if (found)
        return gcnew FunctionImpl(f.id());
    return nullptr;
}

Function^ ContainerImpl::CreateFunction(String^ name)
{
    int created;
    {
        CString n(name);
        created = container().create_function(n);
    }
    if (created)
        return GetFunction(name);
    return nullptr;
}

bool ContainerImpl::DeleteFunction(Function^ func)
{
    return DeleteFunction(func->Type);
}

bool ContainerImpl::DeleteFunction(String^ name)
{
    CString n(name);
    return container().delete_function(n) != 0;
}
