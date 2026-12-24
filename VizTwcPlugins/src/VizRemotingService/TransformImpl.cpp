// TransformImpl.cpp - Alpha and Center wrappers. INFERRED file grouping: their IL bodies are
// contiguous and separate from the other channel wrappers (0x10003b0c..0x10003ca8), and
// CenterImpl::Animation has a body of its own (0x10003c08) instead of the folded one.
#include "stdafx.h"
#include "Impl.h"

// IL 0x10003b40 (private helper)
ALPHA AlphaImpl::alpha()
{
    ALPHA a;
    a.id() = id;
    return a;
}

// IL 0x10003b6c
bool AlphaImpl::Valid::get()
{
    return alpha().valid() != 0;
}

// IL 0x10003b90
float AlphaImpl::Value::get()
{
    float result = 0.0f;
    alpha().get(&result);
    return result;
}

// IL 0x10003bb8
void AlphaImpl::Value::set(float value)
{
    alpha().set(value);
}

// IL 0x10003c1c (private helper)
CENTER CenterImpl::center()
{
    CENTER c;
    c.id() = id;
    return c;
}

// IL 0x10003c48
bool CenterImpl::Valid::get()
{
    return center().valid() != 0;
}

// IL 0x10003c6c
Vector3f CenterImpl::Value::get()
{
    Vector3f result = Vector3f();
    center().get(&result.X, &result.Y, &result.Z);
    return result;
}

// IL 0x10003ca8
void CenterImpl::Value::set(Vector3f value)
{
    center().set(value.X, value.Y, value.Z);
}
