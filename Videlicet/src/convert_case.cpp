#include "videlicet/convert_case.hpp"
#include "videlicet/runtime.hpp"
#include <locale.h>
#include <ctype.h>
#include <stdexcept>
namespace videlicet::runtime {
namespace {
std::string legacy_latin1(std::string_view input) {
    // soul::utf8_length(begin,end), followed by utf8_readchar for that count.
    // Retain its nonvalidating masks and legacy 5/6-byte forms, but never read
    // outside the string. Even FE/FF forms use the native count/mask rules.
    std::size_t count=0;
    for(std::size_t at=0;at<input.size();++count) {
        const auto lead=static_cast<unsigned char>(input[at]);
        std::size_t length=1;
        if(lead>=0x80) for(unsigned bit=0x40;lead&bit;bit>>=1) ++length;
        if(length>input.size()-at) throw std::invalid_argument("truncated legacy UTF-8 sequence");
        at+=length;
    }
    std::string output;output.reserve(count);std::size_t at=0;
    constexpr unsigned masks[]{0x80,0x20,0x10,0x08,0x04,0x02,0};
    for(std::size_t n=0;n<count;++n) {
        if(at>=input.size()) throw std::invalid_argument("legacy UTF-8 read exceeds input");
        const auto lead=static_cast<unsigned char>(input[at++]);unsigned extra=0;
        while(lead&masks[extra]) ++extra;
        std::uint32_t value=lead&(masks[extra]-1);
        if(extra>input.size()-at) throw std::invalid_argument("legacy UTF-8 read exceeds input");
        while(extra--) value=(value<<6)|(static_cast<unsigned char>(input[at++])&0x3f);
        output+=value>255?'?':static_cast<char>(value);
    }
    // The plugin copies the result with a C-string operation before casing.
    if(const auto zero=output.find('\0');zero!=output.npos) output.resize(zero);
    return output;
}
std::string latin1_utf8(std::string_view input) {
    std::string output;
    for(unsigned char ch:input) {
        if(ch==0) break;
        if(ch<0x80) output+=char(ch);
        else {output+=char(0xc0|(ch>>6));output+=char(0x80|(ch&0x3f));}
    }
    return output;
}
struct CTypeLocale {
    _locale_t value=_create_locale(LC_CTYPE,"");
    CTypeLocale() {if(!value) throw std::runtime_error("ConvertCase locale unavailable");}
    ~CTypeLocale(){_free_locale(value);}
};
}
ConvertCaseContext::ConvertCaseContext(std::function<std::string()> query):query_(std::move(query)) {
    if(!query_) throw std::invalid_argument("ConvertCase requires font-code query");
}
const std::string& ConvertCaseContext::font_code() {
    if(cached_code_.empty()) cached_code_=query_();
    return cached_code_;
}
ConvertedCase ConvertCaseContext::convert(std::string_view input,std::int32_t mode) {
    if(input.find('\0')!=input.npos) throw std::invalid_argument("NUL in ConvertCase input");
    const bool temporary=font_code()!="DEFAULT";
    auto bytes=temporary?legacy_latin1(input):std::string(input);
    CTypeLocale locale;
    for(auto& ch:bytes) {
        // Native upper_str/lower_str pass sign-extended char to MSVCR80.
        const int value=static_cast<signed char>(ch);
        if(mode==0) ch=static_cast<char>(_toupper_l(value,locale.value));
        else if(mode==1) ch=static_cast<char>(_tolower_l(value,locale.value));
    }
    ConvertedCase result;result.stored_input=temporary?std::string(input):bytes;
    result.output=font_code()!="DEFAULT"?latin1_utf8(bytes):bytes;
    return result;
}
void validate_convert_case(const Instance& instance,std::size_t plugin) {
    const auto& p=instance.source().function_plugins.at(plugin);
    if(p.name!="ConvertCase" || !p.container || !p.parameter_channels.empty())
        throw std::invalid_argument("unsupported ConvertCase target/configuration");
    if(!instance.function_multiline(plugin,"text") || !instance.function_integer(plugin,"text_case"))
        throw std::invalid_argument("missing ConvertCase typed parameters");
    for(const auto& f:instance.source().function_plugins) if(f.container==p.container && f.name=="TFxWrite")
        throw std::invalid_argument("ConvertCase TFxWrite output callback not implemented");
    (void)instance.text(*p.container);
}
void update_convert_case_input(Instance& instance,std::size_t plugin,std::string input,ConvertCaseContext& context) {
    validate_convert_case(instance,plugin);
    auto result=context.convert(input,*instance.function_integer(plugin,"text_case"));
    instance.set_function_multiline(plugin,"text",result.stored_input);
    // GEOM_TEXT::set_text 49EAC0 guarantees a terminating line feed.
    if(result.output.empty() || result.output.back()!='\n') result.output+='\n';
    instance.set_text(*instance.source().function_plugins[plugin].container,result.output);
}
}
