// log.h -- original: i2\libtsii\libtsii\log.h (PDB source list).
// Both overloads are present in board.obj with empty bodies (libtsii.dll 0x100129D0 and
// 0x10013FD0, 37 bytes each = debug prologue/epilogue only): the dispatcher's diagnostics are
// compiled out. The messages are kept at every call site so they can be re-enabled.
#pragma once

static void Log(const char* msg)
{
    (void)msg;
}

static void Log(const char* msg1, const char* msg2)
{
    (void)msg1;
    (void)msg2;
}
