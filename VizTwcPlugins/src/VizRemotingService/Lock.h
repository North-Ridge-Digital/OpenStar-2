// Lock.h - a critical section (native class Lock, Size = 24 = sizeof(CRITICAL_SECTION)).
#pragma once

class Lock
{
public:
    Lock() { InitializeCriticalSection(&m_cs); }   // IL 0x100017a8
    ~Lock() { DeleteCriticalSection(&m_cs); }      // IL 0x100017bc
    void Enter() { EnterCriticalSection(&m_cs); }  // IL 0x100017d0
    void Exit() { LeaveCriticalSection(&m_cs); }   // IL 0x100017e4

private:
    CRITICAL_SECTION m_cs;
};
