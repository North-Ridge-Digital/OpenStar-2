// dllimportexport.h -- original: i2\libtsii\include\dllimportexport.h (PDB source list, MD5 1565D1EA...,
// identical in libtsii, libtsii-hd, libtsii-jr and libtsiinet).
//
// All three native DLLs export the same tsii classes (see docs/exports.md), so the header switches
// between dllexport (building any of the three DLLs) and dllimport (consumers such as libtsiinet).
// INFERRED: the macro names; only their effect (exported/imported classes) is visible in the binaries.
#pragma once

#ifdef LIBTSII_EXPORTS
#define DLLEXPORT __declspec(dllexport)
#else
#define DLLEXPORT __declspec(dllimport)
#endif
