// util.h -- original: workspace\i2\libtsii\libtsiinet\util.h
// Native helper (internal value type TWC.Tsii.Util, size 1, in the original metadata); its
// static members compile to the global methods TWC.Tsii.Util.toNative of <Module>.
#pragma once

#include "permissions.h"
#include "switcher.h"   // managed InputSource / SwitchProgramFlags

namespace TWC { namespace Tsii {

struct Util
{
    static tsii::Mode               toNative(Permissions i);
    static tsii::InputSource        toNative(InputSource i);
    static tsii::SwitchProgramFlags toNative(SwitchProgramFlags f);
};

}} // namespace TWC::Tsii
