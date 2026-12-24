// ObjectImpl.cpp - Image, Font, Function, Position, Rotation and Scaling wrappers.
// INFERRED file grouping: their out-of-line IL bodies are contiguous (0x10002b08..0x10003034).
#include "stdafx.h"
#include "Impl.h"

// ---------------------------------------------------------------- ImageImpl

// IL 0x10002b08 (private helper)
IMAGE ImageImpl::image()
{
    IMAGE i;
    i.id() = id;
    return i;
}

// IL 0x10002c68
bool ImageImpl::Valid::get()
{
    return image().valid() != 0;
}

// IL 0x10002c8c
Vector2i ImageImpl::Size::get()
{
    Vector2i result = Vector2i();
    image().get_size(&result.X, &result.Y);
    return result;
}

// IL 0x10002cc0: "IMAGE*<location>", cut at the first '<' (Viz appends "<uuid>" to pool paths)
String^ ImageImpl::Location::get()
{
    char* location = NULL;
    char buffer[256];
    buffer[0] = 0;
    if (image().get_location(&location))
    {
        _snprintf(buffer, 256, "IMAGE*%s", location);
        char* uuid = strchr(buffer, '<');
        if (uuid != NULL)
            *uuid = 0;
        return gcnew String(buffer);
    }
    return nullptr;
}

// IL 0x10002d14
void ImageImpl::Close()
{
    image().close();
}

// ---------------------------------------------------------------- FontImpl

// IL 0x10002b34 (private helper)
FONT FontImpl::font()
{
    FONT f;
    f.id() = id;
    return f;
}

// IL 0x10002d30
bool FontImpl::Valid::get()
{
    return font().valid() != 0;
}

// IL 0x10002d54
void FontImpl::Close()
{
    font().close();
}

// IL 0x10002d70
bool FontImpl::HasCharacter(wchar_t c)
{
    bool result = false;
    font().get_char_used(c, &result);
    return result;
}

// ---------------------------------------------------------------- FunctionImpl

// IL 0x10002b60 (private helper)
FUNCTION FunctionImpl::function()
{
    FUNCTION f;
    f.id() = id;
    return f;
}

// IL 0x10002d94
bool FunctionImpl::Valid::get()
{
    return function().valid() != 0;
}

// IL 0x10002db8: the plugin name of the function ("DataText", "ControlObject", ...)
String^ FunctionImpl::Type::get()
{
    char* value = NULL;
    if (function().get_type(&value))
        return gcnew String(value);
    return nullptr;
}

// IL 0x10002de4: the registered parameter names of the function's plugin type
IEnumerable<String^>^ FunctionImpl::ParameterNames::get()
{
    List<String^>^ list = nullptr;
    list = gcnew List<String^>();
    PLUGIN_PARAMETER parameter(NULL, NULL);
    int count = 0;
    char* type = NULL;
    if (function().get_type(&type) && parameter.GetPluginParameterFieldsCount(type, &count))
    {
        char** names = new char*[count];
        if (parameter.GetPluginParameterFields(type, names, count, &count))
        {
            for (int i = 0; i < count; i++)
                list->Add(gcnew String(names[i]));
        }
        delete names;   // scalar delete of a new[] array, as in the IL (calls `delete`, not `delete[]`)
        names = NULL;
    }
    return list;
}

// ---------------------------------------------------------------- Position / Rotation / Scaling

// IL 0x10002b8c
VIZ_POSITION PositionImpl::position()
{
    VIZ_POSITION p;
    p.id() = id;
    return p;
}

// IL 0x10002eb4
bool PositionImpl::Valid::get()
{
    return position().valid() != 0;
}

// IL 0x10002ed8
Vector3f PositionImpl::Value::get()
{
    Vector3f result = Vector3f();
    position().get(&result.X, &result.Y, &result.Z);
    return result;
}

// IL 0x10002f14
void PositionImpl::Value::set(Vector3f value)
{
    position().set(value.X, value.Y, value.Z);
}

// IL 0x10002bb8
ROTATION RotationImpl::rotation()
{
    ROTATION r;
    r.id() = id;
    return r;
}

// IL 0x10002f44
bool RotationImpl::Valid::get()
{
    return rotation().valid() != 0;
}

// IL 0x10002f68
Vector3f RotationImpl::Value::get()
{
    Vector3f result = Vector3f();
    rotation().get(&result.X, &result.Y, &result.Z);
    return result;
}

// IL 0x10002fa4
void RotationImpl::Value::set(Vector3f value)
{
    rotation().set(value.X, value.Y, value.Z);
}

// IL 0x10002be4
SCALING ScalingImpl::scaling()
{
    SCALING s;
    s.id() = id;
    return s;
}

// IL 0x10002fd4
bool ScalingImpl::Valid::get()
{
    return scaling().valid() != 0;
}

// IL 0x10002ff8
Vector3f ScalingImpl::Value::get()
{
    Vector3f result = Vector3f();
    scaling().get(&result.X, &result.Y, &result.Z);
    return result;
}

// IL 0x10003034
void ScalingImpl::Value::set(Vector3f value)
{
    scaling().set(value.X, value.Y, value.Z);
}
