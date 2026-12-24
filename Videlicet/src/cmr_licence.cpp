#include "videlicet/cmr_licence.hpp"
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstring>
#include <ctime>
#include <fstream>
#include <map>
#include <memory>
#include <mutex>
#include <sstream>
#include <stdexcept>

namespace videlicet::cmr::licence {
namespace {
std::uint32_t rol(std::uint32_t x,int n) {return (x<<n)|(x>>(32-n));}
std::uint32_t ror(std::uint32_t x,int n) {return (x>>n)|(x<<(32-n));}

// ---- MD5 (1009AE40 transform, 1009B4E0 update, 1009B580 final) with the Curious initial state ----
struct Md5 {
    std::uint32_t state[4]{0x8479271Cu,0xA98BC1EAu,0x12457812u,0x31415926u};
    std::uint64_t bits=0;
    std::uint8_t buffer[64]{};
    void transform(const std::uint8_t* block) {
        static const std::uint32_t k[64]={
            0xd76aa478,0xe8c7b756,0x242070db,0xc1bdceee,0xf57c0faf,0x4787c62a,0xa8304613,0xfd469501,0x698098d8,0x8b44f7af,0xffff5bb1,0x895cd7be,
            0x6b901122,0xfd987193,0xa679438e,0x49b40821,0xf61e2562,0xc040b340,0x265e5a51,0xe9b6c7aa,0xd62f105d,0x02441453,0xd8a1e681,0xe7d3fbc8,
            0x21e1cde6,0xc33707d6,0xf4d50d87,0x455a14ed,0xa9e3e905,0xfcefa3f8,0x676f02d9,0x8d2a4c8a,0xfffa3942,0x8771f681,0x6d9d6122,0xfde5380c,
            0xa4beea44,0x4bdecfa9,0xf6bb4b60,0xbebfbc70,0x289b7ec6,0xeaa127fa,0xd4ef3085,0x04881d05,0xd9d4d039,0xe6db99e5,0x1fa27cf8,0xc4ac5665,
            0xf4292244,0x432aff97,0xab9423a7,0xfc93a039,0x655b59c3,0x8f0ccc92,0xffeff47d,0x85845dd1,0x6fa87e4f,0xfe2ce6e0,0xa3014314,0x4e0811a1,
            0xf7537e82,0xbd3af235,0x2ad7d2bb,0xeb86d391};
        static const int r[64]={7,12,17,22,7,12,17,22,7,12,17,22,7,12,17,22,5,9,14,20,5,9,14,20,5,9,14,20,5,9,14,20,
                                4,11,16,23,4,11,16,23,4,11,16,23,4,11,16,23,6,10,15,21,6,10,15,21,6,10,15,21,6,10,15,21};
        std::uint32_t x[16];
        for(int i=0;i<16;++i) x[i]=std::uint32_t(block[4*i])|std::uint32_t(block[4*i+1])<<8|std::uint32_t(block[4*i+2])<<16|std::uint32_t(block[4*i+3])<<24;
        std::uint32_t a=state[0],b=state[1],c=state[2],d=state[3];
        for(int i=0;i<64;++i) {
            std::uint32_t f;int g;
            if(i<16) {f=(b&c)|(~b&d);g=i;}
            else if(i<32) {f=(d&b)|(~d&c);g=(5*i+1)%16;}
            else if(i<48) {f=b^c^d;g=(3*i+5)%16;}
            else {f=c^(b|~d);g=(7*i)%16;}
            const std::uint32_t t=d;d=c;c=b;b=b+rol(a+f+k[i]+x[g],r[i]);a=t;
        }
        state[0]+=a;state[1]+=b;state[2]+=c;state[3]+=d;
    }
    void update(const std::uint8_t* data,std::size_t size) {
        std::size_t used=std::size_t(bits/8%64);
        bits+=std::uint64_t(size)*8;
        for(std::size_t i=0;i<size;++i) {
            buffer[used++]=data[i];
            if(used==64) {transform(buffer);used=0;}
        }
    }
    std::array<std::uint8_t,16> final() {
        const std::uint64_t length=bits;
        const std::uint8_t pad=0x80;update(&pad,1);
        const std::uint8_t zero=0;
        while(bits/8%64!=56) update(&zero,1);
        std::uint8_t count[8];
        for(int i=0;i<8;++i) count[i]=std::uint8_t(length>>(8*i));
        update(count,8);
        std::array<std::uint8_t,16> out{};
        for(int i=0;i<4;++i) for(int j=0;j<4;++j) out[4*i+j]=std::uint8_t(state[i]>>(8*j));
        return out;
    }
};

// ---- Twofish tables as CMRDLLWrapper builds them (1009E9C0 q permutations, 1009CE60 MDS columns) ----
const std::uint8_t ror4[16]={0,8,1,9,2,10,3,11,4,12,5,13,6,14,7,15};
const std::uint8_t ashx[16]={0,9,2,11,4,13,6,15,8,1,10,3,12,5,14,7};
const std::uint8_t qt[8][16]={  // 100F9194 .. 100F9204: the published Twofish q nibble tables
    {8,1,7,13,6,15,3,2,0,11,5,9,14,12,10,4},{2,8,11,13,15,7,6,14,3,1,9,4,0,10,12,5},
    {14,12,11,8,1,2,3,5,15,4,10,6,7,0,9,13},{1,14,2,11,4,12,3,7,6,13,10,5,15,9,0,8},
    {11,10,5,14,6,13,9,0,12,8,15,3,2,4,7,1},{4,12,7,5,1,6,9,10,0,14,13,8,2,11,3,15},
    {13,7,15,4,1,2,6,14,9,11,3,0,8,5,12,10},{11,9,5,1,12,3,13,14,6,4,7,15,2,0,8,10}};
const std::uint8_t ffm5b[4]={0x00,0x5a,0xb4,0xee},ffmef[4]={0x00,0xee,0xb4,0x5a};  // 100F916C / 100F9170
struct Tables {
    std::uint8_t q0[256],q1[256];
    std::uint32_t m0[256],m1[256],m2[256],m3[256];
    Tables() {
        for(unsigned x=0;x<256;++x) {
            const unsigned lo=x&15,hi=x>>4;
            const unsigned b=qt[2][ror4[lo]^ashx[hi]],a=qt[0][lo^hi];
            q0[x]=std::uint8_t(qt[4][b^a]|(16*qt[6][ror4[b]^ashx[a]]));
            const unsigned b1=qt[3][ror4[lo]^ashx[hi]],a1=qt[1][lo^hi];
            q1[x]=std::uint8_t(qt[5][b1^a1]|(16*qt[7][ror4[b1]^ashx[a1]]));
        }
        for(unsigned i=0;i<256;++i) {
            const std::uint32_t x=q1[i],f5=x^(x>>2)^ffm5b[x&3],fe=x^ffmef[x&3]^((x^(x>>1))>>1);
            m0[i]=x+((f5+0x10100u*fe)<<8);
            m2[i]=f5+0x1000100u*fe+(x<<16);
            const std::uint32_t y=q0[i],f5y=y^(y>>2)^ffm5b[y&3],fey=y^ffmef[y&3]^((y^(y>>1))>>1);
            m1[i]=257u*fey+((f5y+(y<<8))<<16);
            m3[i]=0x1000001u*f5y+((y+(fey<<8))<<8);
        }
    }
};
const Tables& tables() {static const Tables t;return t;}
// 1009CE00
std::uint32_t mds_rem(std::uint32_t even,std::uint32_t odd) {
    std::uint32_t result=odd,low=even;
    for(int i=0;i<8;++i) {
        const std::uint32_t top=result>>24,shifted=(low>>24)|(result<<8);
        low<<=8;
        std::uint32_t g2=2*top;
        if(top&0x80) g2^=0x14D;
        const std::uint32_t mixed=top^(g2<<16)^shifted;
        std::uint32_t g3=(top>>1)^g2;
        if(top&1) g3^=0xA6;
        result=((g3|(g3<<16))<<8)^mixed;
    }
    return result;
}
// 1009E890, k = 4
std::uint32_t h(const std::uint8_t* key,std::uint32_t x) {
    const auto& t=tables();
    std::uint32_t b0=x&255,b1=(x>>8)&255,b2=(x>>16)&255,b3=x>>24;
    b3=key[15]^t.q1[b3];b2=key[14]^t.q0[b2];b1=key[13]^t.q0[b1];b0=key[12]^t.q1[b0];
    b3=key[11]^t.q1[b3];b2=key[10]^t.q1[b2];b1=key[9]^t.q0[b1];b0=key[8]^t.q0[b0];
    b3=key[3]^t.q0[key[7]^t.q0[b3]];b2=key[2]^t.q0[key[6]^t.q1[b2]];b1=key[1]^t.q1[key[5]^t.q0[b1]];b0=key[0]^t.q1[key[4]^t.q1[b0]];
    return t.m0[b3]^t.m1[b2]^t.m2[b1]^t.m3[b0];
}

int month_number(const std::string& name) {
    static const char* months[]={"JAN","FEB","MAR","APR","MAY","JUN","JUL","AUG","SEP","OCT","NOV","DEC"};
    std::string upper=name;for(auto& c:upper) c=char(std::toupper(static_cast<unsigned char>(c)));
    for(int i=0;i<12;++i) if(upper==months[i]) return i+1;
    return 0;
}
// "26-JUL-2010" -> 20100726; nullopt for anything else
std::optional<int> parse_date(const std::string& text) {
    const auto first=text.find('-'),second=text.find('-',first==std::string::npos?0:first+1);
    if(first==std::string::npos || second==std::string::npos) return std::nullopt;
    try {
        const int day=std::stoi(text.substr(0,first)),month=month_number(text.substr(first+1,second-first-1)),year=std::stoi(text.substr(second+1));
        if(!month || day<1 || day>31) return std::nullopt;
        return year*10000+month*100+day;
    } catch(const std::exception&) {return std::nullopt;}
}
std::vector<std::string> tokens(const std::string& text) {
    std::vector<std::string> out;
    std::size_t i=0;
    while(i<text.size()) {
        while(i<text.size() && std::isspace(static_cast<unsigned char>(text[i]))) ++i;
        if(i>=text.size()) break;
        std::string token;
        while(i<text.size() && !std::isspace(static_cast<unsigned char>(text[i]))) {
            if(text[i]=='"') {
                ++i;
                while(i<text.size() && text[i]!='"') token+=text[i++];
                if(i<text.size()) ++i;
            } else token+=text[i++];
        }
        out.push_back(token);
    }
    return out;
}
std::unique_ptr<Context>& slot() {static std::unique_ptr<Context> context;return context;}
std::mutex& slot_lock() {static std::mutex lock;return lock;}
}  // namespace

std::array<std::uint8_t,16> curious_md5(std::string_view data) {
    Md5 md5;md5.update(reinterpret_cast<const std::uint8_t*>(data.data()),data.size());
    return md5.final();
}

// 1009EA90 (k = 4) and 1009E5A0
Twofish::Twofish(const std::array<std::uint8_t,32>& key) {
    const auto& t=tables();
    std::uint32_t words[8];
    std::memcpy(words,key.data(),32);
    std::uint8_t even[16],odd[16];
    std::uint32_t s[4];
    for(int i=0;i<4;++i) {
        std::memcpy(even+4*i,&words[2*i],4);
        std::memcpy(odd+4*i,&words[2*i+1],4);
        s[3-i]=mds_rem(words[2*i],words[2*i+1]);
    }
    for(std::uint32_t j=0,i=0;i<0x28282828u;i+=0x02020202u,++j) {
        const std::uint32_t a=h(even,i),b=rol(h(odd,i+0x01010101u),8);
        key_[2*j]=a+b;
        key_[2*j+1]=rol(a+2*b,9);
    }
    std::uint8_t r[16];
    std::memcpy(r,s,16);
    for(unsigned i=0;i<256;++i) {
        table_[0][i]=t.m0[r[3]^t.q0[r[7]^t.q0[r[11]^t.q1[r[15]^t.q1[i]]]]];
        table_[1][i]=t.m1[r[2]^t.q0[r[6]^t.q1[r[10]^t.q1[r[14]^t.q0[i]]]]];
        table_[2][i]=t.m2[r[1]^t.q1[r[5]^t.q0[r[9]^t.q0[r[13]^t.q0[i]]]]];
        table_[3][i]=t.m3[r[0]^t.q1[r[4]^t.q1[r[8]^t.q0[r[12]^t.q1[i]]]]];
    }
}
// 1009DB60
void Twofish::encrypt(const std::uint32_t in[4],std::uint32_t out[4]) const {
    const auto g0=[&](std::uint32_t x) {return table_[3][x&255]^table_[0][x>>24]^table_[1][(x>>16)&255]^table_[2][(x>>8)&255];};
    const auto g1=[&](std::uint32_t x) {return table_[0][x&255]^table_[1][x>>24]^table_[2][(x>>16)&255]^table_[3][(x>>8)&255];};
    std::uint32_t r0=in[0]^key_[0],r1=in[1]^key_[1],r2=in[2]^key_[2],r3=in[3]^key_[3];
    for(int i=0;i<8;++i) {
        std::uint32_t t1=g1(r1),t0=g0(r0);
        r2=ror(r2^(t0+t1+key_[8+4*i]),1);
        r3=(t0+key_[9+4*i]+2*t1)^rol(r3,1);
        t1=g1(r3);t0=g0(r2);
        r0=ror(r0^(t0+t1+key_[10+4*i]),1);
        r1=(t0+key_[11+4*i]+2*t1)^rol(r1,1);
    }
    out[0]=r2^key_[4];out[1]=r3^key_[5];out[2]=r0^key_[6];out[3]=r1^key_[7];
}

namespace {
std::array<std::uint8_t,32> cypher_key(std::string_view key) {
    std::array<std::uint8_t,32> out{};
    const auto maps=curious_md5(std::string(key)+"Curious Maps");
    const auto software=curious_md5("Curious Software"+std::string(key));
    std::copy(maps.begin(),maps.end(),out.begin());
    std::copy(software.begin(),software.end(),out.begin()+16);
    return out;
}
}
Cypher::Cypher(std::string_view key):twofish_(cypher_key(key)) {}
std::uint8_t Cypher::next() {
    if(position_>=16) {
        const std::uint32_t block[4]={counter_,counter_+13,counter_+29,counter_+37};
        std::uint32_t out[4];
        twofish_.encrypt(block,out);
        std::memcpy(stream_.data(),out,16);
        ++counter_;
        position_=0;
    }
    return stream_[std::size_t(position_++)];
}
std::uint8_t Cypher::decrypt(std::uint8_t cipher) {
    const std::uint8_t plain=cipher^next();
    counter_+=cipher;
    return plain;
}
std::uint8_t Cypher::encrypt(std::uint8_t plain) {
    const std::uint8_t cipher=plain^next();
    counter_+=cipher;
    return cipher;
}

// 100A1130: sprintf(string 7, name, version, expiry, start, hostid, vendor) [+ sprintf(string 8, ..., notice)], CuriousMD5
// (1009B4E0 / 1009B640, lower-case hex) compared with the record's last string. The two format strings are the
// DLL's obfuscated strings 7 and 8 (sub_100A87E0); the version is formatted after "CURIOUS" with its separating space.
std::string Feature::signed_text() const {
    std::string text="FEATURE \""+name+"\" CURIOUS "+version+" \""+expiry+"\" START=\""+start+"\" HOSTID=\""+hostid+"\" VENDOR_STRING=\""+vendor+"\"";
    if(has_notice) text+=" NOTICE=\""+notice+"\"";
    return text;
}
bool Feature::signature_valid() const {
    const auto digest=curious_md5(signed_text());
    static const char* digits="0123456789abcdef";
    std::string hex;
    for(const auto b:digest) {hex+=digits[b>>4];hex+=digits[b&15];}
    std::string given=signature;
    for(auto& c:given) c=char(std::tolower(static_cast<unsigned char>(c)));
    return given==hex;
}
bool Feature::permanent() const {
    std::string lower=expiry;for(auto& c:lower) c=char(std::tolower(static_cast<unsigned char>(c)));
    return lower=="permanent" || lower=="0" || lower=="1-jan-0" || lower=="01-jan-0000";
}

std::vector<Feature> read_features(const std::filesystem::path& directory) {
    std::vector<Feature> out;
    std::error_code ec;
    std::vector<std::filesystem::path> files;
    for(const auto& entry:std::filesystem::directory_iterator(directory,ec)) {
        auto extension=entry.path().extension().string();
        for(auto& c:extension) c=char(std::tolower(static_cast<unsigned char>(c)));
        if(entry.is_regular_file(ec) && extension==".lic") files.push_back(entry.path());
    }
    std::sort(files.begin(),files.end());
    for(const auto& file:files) {
        std::ifstream in(file,std::ios::binary);
        std::string line,record;
        const auto flush=[&] {
            const auto t=tokens(record);
            record.clear();
            if(t.size()<5 || t[0]!="FEATURE") return;
            Feature f;f.file=file;f.name=t[1];f.version=t[3];f.expiry=t[4];
            if(t.back().find('=')==std::string::npos && t.size()>5) f.signature=t.back();
            for(std::size_t i=5;i<t.size();++i) {
                const auto eq=t[i].find('=');
                if(eq==std::string::npos) continue;
                const auto key=t[i].substr(0,eq),value=t[i].substr(eq+1);
                if(key=="START") f.start=value;
                else if(key=="VENDOR_STRING") f.vendor=value;
                else if(key=="NOTICE") {f.notice=value;f.has_notice=true;}
                else if(key=="HOSTID") {
                    f.hostid=value;
                    const auto colon=value.find('=');
                    if(colon!=std::string::npos && value.substr(0,colon)=="VIZKEY") f.vizkey=value.substr(colon+1);
                }
            }
            out.push_back(std::move(f));
        };
        while(std::getline(in,line)) {
            if(!line.empty() && line.back()=='\r') line.pop_back();
            if(line.empty() || line[0]=='#') {flush();continue;}
            if(!std::isspace(static_cast<unsigned char>(line[0]))) flush();
            record+=" "+line;
        }
        flush();
    }
    return out;
}

Context load(const Options& options) {
    if(options.licences.empty() || !std::filesystem::is_directory(options.licences))
        throw std::runtime_error("CMR licences: not a directory: "+options.licences.string());
    Context context;
    context.features=read_features(options.licences);
    if(context.features.empty()) throw std::runtime_error("CMR licences: no FEATURE in "+options.licences.string());
    if(options.vizkey) context.vizkey=*options.vizkey;
    else {
        std::vector<std::string> keys;
        for(const auto& f:context.features)
            if(f.permanent() && !f.vizkey.empty() && std::find(keys.begin(),keys.end(),f.vizkey)==keys.end()) keys.push_back(f.vizkey);
        if(keys.size()!=1) throw std::runtime_error("CMR licences: "+std::to_string(keys.size())+" VIZKEYs hold permanent features; name one (--vizkey)");
        context.vizkey=keys.front();
    }
    // The header field's key is a string constant of CMRDLLWrapper.dll (sub_10002530); it is read from the owner's copy of the DLL.
    const auto dll=options.cmr_dll.empty()?options.licences.parent_path()/"CMRDLLWrapper.dll":options.cmr_dll;
    std::ifstream in(dll,std::ios::binary);
    if(!in) throw std::runtime_error("CMR licences: cannot read "+dll.string());
    in.seekg(0,std::ios::end);
    const auto size=std::uint64_t(in.tellg());
    constexpr std::uint64_t known_size=1376256,key_offset=0xE087C;  // CMRDLLWrapper 9.1 (RSDS 95a541e1fce49946a38906776b96380f)
    if(size!=known_size) throw std::runtime_error("CMR licences: "+dll.string()+" is not the CMRDLLWrapper build this reads");
    in.seekg(std::streamoff(key_offset));
    char text[64]{};
    in.read(text,sizeof text);
    const std::size_t length=strnlen(text,sizeof text);
    if(length<1 || length>=sizeof text) throw std::runtime_error("CMR licences: header key not found in "+dll.string());
    for(std::size_t i=0;i<length;++i) if(!std::isprint(static_cast<unsigned char>(text[i])))
        throw std::runtime_error("CMR licences: header key not found in "+dll.string());
    context.header_key.assign(text,length);
    return context;
}
void configure(const Options& options) {
    auto context=std::make_unique<Context>(load(options));
    std::scoped_lock guard(slot_lock());
    slot()=std::move(context);
}
const Context* configured() {
    std::scoped_lock guard(slot_lock());
    return slot().get();
}

std::string header_feature(const std::array<std::uint8_t,0xCC>& header,const std::string& header_key) {
    Cypher cypher(header_key);
    std::string out;
    for(std::size_t i=0;i<64;++i) out+=char(cypher.decrypt(header[0x8C+i]));
    out.resize(strnlen(out.c_str(),out.size()));
    return out;
}

const Feature* find_licence(const Context& context,const std::string& feature,int day) {
    for(const auto& f:context.features) {
        if(f.name!=feature || f.vizkey!=context.vizkey || !f.signature_valid()) continue;
        if(const auto start=parse_date(f.start); start && *start>day) continue;
        if(!f.permanent()) {
            const auto end=parse_date(f.expiry);
            if(!end || *end<day) continue;
        }
        return &f;
    }
    return nullptr;
}
int today() {
    const auto now=std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local,&now);
#else
    localtime_r(&now,&local);
#endif
    return (local.tm_year+1900)*10000+(local.tm_mon+1)*100+local.tm_mday;
}

}  // namespace videlicet::cmr::licence
