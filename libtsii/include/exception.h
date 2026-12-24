// exception.h -- original: i2\libtsii\include\exception.h (PDB source list).
// PDB UDT tsii::Exception: base std::exception, private std::string reason_ at +12 (VC10: sizeof 44).
// Not exported: every module that throws or catches it has its own copy (libtsii.dll, -hd, -jr
// and libtsiinet each contain ??_R0?AVException@tsii@@@8 and their own Exception code).
#pragma once

#include <exception>
#include <string>

namespace tsii {

class Exception : public std::exception
{
public:
    // 0x10013960 (libtsii.dll), 0x10012550 (-hd), 0x10016B10 (-jr)
    Exception(std::string reason)
        : std::exception(), reason_(reason)
    {
    }

    // 0x10013A80 (libtsii.dll), 0x10012670 (-hd), 0x10016C30 (-jr)
    virtual const char* what() const
    {
        return reason_.c_str();
    }

private:
    std::string reason_;
};

} // namespace tsii
