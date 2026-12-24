// Licensed CMR files (src/cmr_licence.cpp, docs/CMR_FORMAT.md). The cipher vectors were produced by the original CMRDLLWrapper.dll
// (its Twofish key setup 1009ECC0 and block encrypt 1009DB60, called in a 32-bit harness) for synthetic keys; the file tests build a
// synthetic licensed CMR, licence and DLL stand-in with synthetic keys. Optional argument pair <Viz Licenses directory> <maps directory>:
// the owner's licensed maps open (skipped, exit 77 after the synthetic checks, when absent).
#include "videlicet/cmr.hpp"
#include "videlicet/cmr_licence.hpp"
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace videlicet;
namespace fs=std::filesystem;
namespace {
void require(bool ok,const std::string& what) {if(!ok) throw std::runtime_error(what);}
std::string hex(const std::uint8_t* p,std::size_t n) {std::string s;char b[3];for(std::size_t i=0;i<n;++i) {std::snprintf(b,3,"%02x",p[i]);s+=b;}return s;}
std::string block_hex(const cmr::licence::Twofish& tf,std::uint32_t a,std::uint32_t b,std::uint32_t c,std::uint32_t d) {
    const std::uint32_t in[4]={a,b,c,d};std::uint32_t out[4];tf.encrypt(in,out);
    std::uint8_t bytes[16];std::memcpy(bytes,out,16);return hex(bytes,16);
}

void test_cipher() {
    std::array<std::uint8_t,32> zero{};
    require(block_hex(cmr::licence::Twofish(zero),0,0,0,0)=="8b0bda8dfcb10e1036f9f61ca9a430fb","DLL Twofish, zero key and block");
    std::array<std::uint8_t,32> counting{};
    for(int i=0;i<32;++i) counting[std::size_t(i)]=std::uint8_t(i);
    require(block_hex(cmr::licence::Twofish(counting),0,0,0,0)=="1cac4d11d6c7164356ef53e4c16fa699","DLL Twofish, key 00..1f");
    // the CMRCypher key derivation (1009ECC0: CuriousMD5(key + "Curious Maps") || CuriousMD5("Curious Software" + key)), first counter block
    const auto maps=cmr::licence::curious_md5("Videlicet synthetic keyCurious Maps"),software=cmr::licence::curious_md5("Curious SoftwareVidelicet synthetic key");
    std::array<std::uint8_t,32> key{};
    std::copy(maps.begin(),maps.end(),key.begin());std::copy(software.begin(),software.end(),key.begin()+16);
    require(block_hex(cmr::licence::Twofish(key),0,13,29,37)=="7a7b05cf9afee9ee406f399ad3f1e8c4","DLL key setup for a string key");
    // the stream as the DLL's CMRCypher decrypt (vtable 100E25B8 +4, 1009EF50) produces it for ciphertext bytes (37 i + 5) mod 256
    {
        cmr::licence::Cypher c("Videlicet synthetic key");
        std::uint8_t plain[40];
        for(int i=0;i<40;++i) plain[i]=c.decrypt(std::uint8_t(i*37+5));
        require(hex(plain,40)=="7f514abb03400ae66d3d4e061217e3f478f05da5dcf46b91566ec55c237aace8c840c028eb3f9b2b","DLL CMRCypher stream");
    }
    // the stream: decrypt inverts encrypt, and the counter follows the ciphertext
    cmr::licence::Cypher a("k"),b("k");
    for(int i=0;i<100;++i) require(b.decrypt(a.encrypt(std::uint8_t(i*7)))==std::uint8_t(i*7),"decrypt(encrypt(x)) == x");
}

// ---- a synthetic licensed CMR ----
void put32(std::vector<std::uint8_t>& v,std::size_t at,std::int32_t x) {for(int i=0;i<4;++i) v[at+std::size_t(i)]=std::uint8_t(std::uint32_t(x)>>(8*i));}
const char* run_name="synthetic";
struct Synthetic {fs::path root,licences,maps,file;};
Synthetic make(const std::string& feature,const std::string& vizkey,const std::string& expiry,bool tamper,bool bad_signature=false) {
    Synthetic s;
    s.root=fs::temp_directory_path()/("videlicet_cmr_licence_tests_"+std::string(run_name));  // one per ctest entry (they run in parallel)
    fs::remove_all(s.root);
    s.licences=s.root/"viz"/"Licenses";s.maps=s.root/"maps";
    fs::create_directories(s.licences);fs::create_directories(s.maps);
    const std::string header_key="synthetic header key";
    {   // the DLL stand-in: the reader takes the header key from the DLL's fixed offset
        std::vector<char> dll(1376256,0);
        std::memcpy(dll.data()+0xE087C,header_key.c_str(),header_key.size()+1);
        std::ofstream(s.root/"viz"/"CMRDLLWrapper.dll",std::ios::binary).write(dll.data(),std::streamsize(dll.size()));
    }
    {   // a synthetic licence, signed as 100A1130 checks it
        cmr::licence::Feature f;f.name="SyntheticFeature";f.version="1.00";f.expiry=expiry;f.start="01-JAN-2000";
        f.hostid="VIZKEY="+vizkey;f.vendor="Test";
        const auto digest=cmr::licence::curious_md5(f.signed_text());
        std::string signature=hex(digest.data(),16);
        if(bad_signature) signature[0]=signature[0]=='0'?'1':'0';
        std::ofstream(s.licences/"synthetic.lic")<<"# synthetic\nFEATURE \"SyntheticFeature\" CURIOUS 1.00 \""<<expiry<<"\" START=\"01-JAN-2000\"\n HOSTID=\"VIZKEY="<<vizkey
            <<"\" VENDOR_STRING=\"Test\"\n \""<<signature<<"\"\n";
    }
    // 1024 x 512, 512-pixel tiles: level 0 has 2 entries, level 1 (1024 > 1024? no: 1024 x 1024 span) stops -> 2 entries
    std::vector<std::uint8_t> h(0xCC,0);
    std::memcpy(h.data(),"Licensed Curious MultiRes Image",31);
    put32(h,0x20,0xCC);put32(h,0x24,1024);put32(h,0x28,512);put32(h,0x2C,32);put32(h,0x30,512);put32(h,0x34,512);put32(h,0x38,2);
    put32(h,0x3C,19);put32(h,0x40,3);put32(h,0x44,1);
    put32(h,0x48,10);put32(h,0x4C,10);put32(h,0x50,9);put32(h,0x54,9);   // latitude integers
    put32(h,0x68,-11);put32(h,0x6C,-9);put32(h,0x70,-11);put32(h,0x74,-9); // longitude integers
    put32(h,0x88,1);
    {
        cmr::licence::Cypher c(header_key);
        std::string field=feature;field.resize(64,'\0');
        for(std::size_t i=0;i<64;++i) h[0x8C+i]=c.encrypt(std::uint8_t(field[i]));
    }
    std::vector<std::uint64_t> entries{0xCC+2*8+8,0xCC+2*8+8+4};
    std::uint64_t sum=0;
    cmr::licence::Cypher c(feature);
    for(auto e:entries) {
        sum=e+sum*11;
        for(int b=7;b>=0;--b) h.push_back(c.encrypt(std::uint8_t(e>>(8*b))));
    }
    if(tamper) sum+=1;
    for(int b=7;b>=0;--b) h.push_back(std::uint8_t(sum>>(8*b)));
    h.resize(h.size()+8,0);  // two (empty) tiles
    s.file=s.maps/"synthetic.cmr";
    std::ofstream(s.file,std::ios::binary).write(reinterpret_cast<const char*>(h.data()),std::streamsize(h.size()));
    return s;
}
std::string open_error(const fs::path& file) {
    try {cmr::File f(file);return "";} catch(const std::exception& e) {return e.what();}
}
void test_synthetic() {
    auto s=make("SyntheticFeature","1234ABCD","permanent",false);
    // unconfigured: refused, as before
    require(open_error(s.file).find("no licence directory configured")!=std::string::npos,"unconfigured: refused: "+open_error(s.file));
    cmr::licence::Options options;options.licences=s.licences;
    cmr::licence::configure(options);
    require(cmr::licence::configured()->vizkey=="1234ABCD","the one permanent VIZKEY is the default");
    require(cmr::licence::configured()->header_key=="synthetic header key","the header key from the DLL");
    {
        cmr::File f(s.file);
        require(f.feature()=="SyntheticFeature","the header names the feature");
        require(f.max_level()==0,"one level");
    }
    // another VIZKEY: no licence
    options.vizkey="FFFF";cmr::licence::configure(options);
    require(open_error(s.file).find("no valid licence for feature SyntheticFeature")!=std::string::npos,"wrong VIZKEY refused: "+open_error(s.file));
    // expired
    s=make("SyntheticFeature","1234ABCD","01-JAN-2001",false);
    options.vizkey.reset();options.licences=s.licences;
    bool refused=false;
    try {cmr::licence::configure(options);} catch(const std::exception&) {refused=true;}
    require(refused,"no permanent feature: the VIZKEY must be named");
    options.vizkey="1234ABCD";
    cmr::licence::configure(options);
    require(open_error(s.file).find("no valid licence")!=std::string::npos,"expired licence refused: "+open_error(s.file));
    // a feature the licence does not hold
    s=make("OtherFeature","1234ABCD","permanent",false);
    cmr::licence::configure(options);
    require(open_error(s.file).find("no valid licence for feature OtherFeature")!=std::string::npos,"unlicensed feature refused");
    // a licence whose signature does not match its record
    s=make("SyntheticFeature","1234ABCD","permanent",false,true);
    cmr::licence::configure(options);
    require(open_error(s.file).find("no valid licence")!=std::string::npos,"bad signature refused: "+open_error(s.file));
    // a damaged index fails its check
    s=make("SyntheticFeature","1234ABCD","permanent",true);
    cmr::licence::configure(options);
    require(open_error(s.file).find("index check failed")!=std::string::npos,"checksum: "+open_error(s.file));
    fs::remove_all(s.root);
}

int test_owner(const fs::path& licences,const fs::path& maps) {
    const auto topo=maps/"i2_HI_30m_Topo_EC.cmr";
    if(!fs::is_directory(licences) || !fs::exists(topo)) {std::cout<<"owner licences or maps not mounted; skipped\n";return 77;}
    cmr::licence::Options options;options.licences=licences;
    cmr::licence::configure(options);
    unsigned valid=0;
    for(const auto& f:cmr::licence::configured()->features) valid+=f.signature_valid();
    std::cout<<"licence features "<<cmr::licence::configured()->features.size()<<", signatures valid "<<valid<<"\n";
    require(valid==cmr::licence::configured()->features.size(),"every licence record verifies");
    cmr::File f(topo);
    require(f.header().licensed,"licensed file");
    std::vector<std::uint8_t> rgba(512*512*4);
    int error=0;
    require(f.read_tile(rgba,0,0,f.max_level(),error) && error==0,"a tile of the top level decodes");
    std::size_t opaque=0;
    for(std::size_t i=3;i<rgba.size();i+=4) opaque+=rgba[i]!=0;
    std::cout<<"i2_HI_30m_Topo_EC.cmr: feature "<<f.feature()<<", levels "<<f.max_level()+1<<", top tile opaque pixels "<<opaque<<"\n";
    require(opaque>0,"the tile has imagery");
    return 0;
}
}

int main(int argc,char** argv) {
    try {
        if(argc==3) run_name="owner";
        test_cipher();
        test_synthetic();
        if(argc==3) return test_owner(argv[1],argv[2]);
        std::cout<<"cmr licence: ok\n";
    } catch(const std::exception& e) {std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
    return 0;
}
