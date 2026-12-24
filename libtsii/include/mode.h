// mode.h -- original: i2\libtsii\include\mode.h (PDB source list).
// Values from PDB enum tsii::Mode (libtsii.pdb type 0x45C0).
#pragma once

namespace tsii {

// Access mode a component is opened with. Status opens the TS_II_BUS device objects read-only
// and shared; Control opens them read/write (see BoardImpl::BoardImpl in libtsii-hd).
enum Mode
{
    Status  = 0,
    Control = 1
};

} // namespace tsii
