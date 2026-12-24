// stdafx.h -- original: workspace\i2\libtsii\libtsiinet\stdafx.h (libtsiinet.pdb module list).
// INFERRED: contents (the PDB keeps only the file name). The managed sources need the libtsii
// public headers, printf and msclr::interop::marshal_as<std::string>.
#pragma once

#include <stdio.h>
#include <string>
#include <vcclr.h>                  // PtrToStringChars
#include <msclr/marshal_cppstd.h>   // msclr::interop::marshal_as<std::string, System::String^>

// libtsii public headers. They share file names with the managed headers of this project, so they
// are reached through the libtsii repository root (original: workspace\i2\libtsii\include, a
// sibling of the libtsiinet folder; INFERRED: the original spelling of these includes).

#include "include/board.h"
#include "include/blender.h"
#include "include/switcher.h"
#include "include/offlinedecoder.h"
#include "include/fileplayer.h"
#include "include/timecode.h"
#include "include/performancestats.h"
#include "include/exception.h"
#include "include/mode.h"
