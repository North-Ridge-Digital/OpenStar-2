#pragma once
#include <string_view>

namespace videlicet::runtime {
// 665F60 strips GL_ from driver tokens; 6651E0 compares complete entries.
// Input is the space-separated GL_EXTENSIONS string, query omits GL_.
// This implements valid driver-string behavior, not malformed OTC_Record input.
inline bool has_opengl_extension(std::string_view extensions,std::string_view name) {
    while(!extensions.empty()) {
        const auto end=extensions.find(' ');
        const auto token=extensions.substr(0,end);
        if(token.starts_with("GL_") && token.substr(3)==name) return true;
        if(end==std::string_view::npos) break;
        extensions.remove_prefix(end+1);
    }
    return false;
}
}
