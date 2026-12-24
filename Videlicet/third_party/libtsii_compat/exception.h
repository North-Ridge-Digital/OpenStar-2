// Compiler shadow of G:\OS2\libtsii\include\exception.h for the GCC build of the libtsii-jr backend that Videlicet links
// (docs/TSII_OUTPUT.md). Same class as the original (0x10016B10 / 0x10016C30 in libtsii-jr); what() is declared noexcept
// because GCC rejects an override looser than std::exception::what(), which MSVC accepts.
#pragma once

#include <exception>
#include <string>

namespace tsii {

class Exception : public std::exception
{
public:
    Exception(std::string reason)
        : std::exception(), reason_(reason)
    {
    }

    virtual const char* what() const noexcept
    {
        return reason_.c_str();
    }

private:
    std::string reason_;
};

} // namespace tsii
