// util.cpp -- original: workspace\i2\libtsii\libtsiinet\util.cpp
// Bodies from the original IL (<Module>::TWC.Tsii.Util.toNative overloads).
#include "stdafx.h"
#include "util.h"

namespace TWC { namespace Tsii {

tsii::Mode Util::toNative(Permissions i)
{
    switch (i)
    {
    case Permissions::Status:
        return tsii::Status;
    case Permissions::Control:
        return tsii::Control;
    }
    throw gcnew System::Exception("BUG: unhandled permission type");
}

tsii::InputSource Util::toNative(InputSource i)
{
    switch (i)
    {
    case InputSource::Null:
        return tsii::NullInputSrc;
    case InputSource::HdSdi:
        return tsii::HdSdiInputSrc;
    case InputSource::OnlineDecoder:
        return tsii::OnlineDecoderInputSrc;
    case InputSource::OfflineDecoder:
        return tsii::OfflineDecoderInputSrc;
    case InputSource::OfflineDecoderFlush:
        return tsii::OfflineDecoderFlush;
    }
    throw gcnew System::Exception("BUG: unhandled input-src type");
}

tsii::SwitchProgramFlags Util::toNative(SwitchProgramFlags f)
{
    return (tsii::SwitchProgramFlags)f;
}

}} // namespace TWC::Tsii
