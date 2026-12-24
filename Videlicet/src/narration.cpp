#include "videlicet/narration.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <memory>
#include <set>
#include <sstream>
#include <stdexcept>

namespace videlicet::narration {
namespace fs=std::filesystem;

// ---- XML ----------------------------------------------------------------------------------------
namespace {

struct XmlReader {
    std::string_view s;
    std::size_t p=0;
    [[noreturn]] void fail(const char* what) const {
        throw std::runtime_error(std::string("xml: ")+what+" at offset "+std::to_string(p));
    }
    bool eof() const {return p>=s.size();}
    bool starts(std::string_view t) const {return s.substr(p,t.size())==t;}
    void skip_space() {while(p<s.size() && (s[p]==' ' || s[p]=='\t' || s[p]=='\r' || s[p]=='\n')) ++p;}
    void skip_until(std::string_view end) {
        const auto at=s.find(end,p);
        if(at==std::string_view::npos) fail("unterminated construct");
        p=at+end.size();
    }
    static bool name_char(char c) {
        return std::isalnum(static_cast<unsigned char>(c)) || c=='_' || c==':' || c=='-' || c=='.';
    }
    std::string name() {
        const auto from=p;
        while(p<s.size() && name_char(s[p])) ++p;
        if(p==from) fail("name expected");
        return std::string(s.substr(from,p-from));
    }
    static std::string unescape(std::string_view t) {
        std::string out;
        for(std::size_t i=0;i<t.size();++i) {
            if(t[i]!='&') {out+=t[i];continue;}
            const auto semi=t.find(';',i);
            if(semi==std::string_view::npos) {out+=t[i];continue;}
            const auto e=t.substr(i+1,semi-i-1);
            if(e=="amp") out+='&';
            else if(e=="lt") out+='<';
            else if(e=="gt") out+='>';
            else if(e=="quot") out+='"';
            else if(e=="apos") out+='\'';
            else if(!e.empty() && e[0]=='#') {
                const long v=e.size()>1 && (e[1]=='x' || e[1]=='X')?std::strtol(std::string(e.substr(2)).c_str(),nullptr,16)
                                                                       :std::strtol(std::string(e.substr(1)).c_str(),nullptr,10);
                if(v>0 && v<128) out+=char(v);
                else out+='?';
            } else {out+=t.substr(i,semi-i+1);}
            i=semi;
        }
        return out;
    }
    void skip_misc() {
        for(;;) {
            skip_space();
            if(starts("<?")) skip_until("?>");
            else if(starts("<!--")) skip_until("-->");
            else if(starts("<!DOCTYPE")) skip_until(">");
            else return;
        }
    }
    XmlElement element() {
        if(eof() || s[p]!='<') fail("element expected");
        ++p;
        XmlElement e;
        e.name=name();
        for(;;) {
            skip_space();
            if(eof()) fail("unterminated tag");
            if(s[p]=='/') {
                ++p;
                if(eof() || s[p]!='>') fail("'>' expected");
                ++p;
                return e;
            }
            if(s[p]=='>') {++p;break;}
            auto key=name();
            skip_space();
            if(eof() || s[p]!='=') fail("'=' expected");
            ++p;
            skip_space();
            if(eof() || (s[p]!='"' && s[p]!='\'')) fail("quote expected");
            const char quote=s[p++];
            const auto close=s.find(quote,p);
            if(close==std::string_view::npos) fail("unterminated attribute");
            e.attributes.emplace_back(std::move(key),unescape(s.substr(p,close-p)));
            p=close+1;
        }
        std::string text;
        for(;;) {
            if(eof()) fail("unterminated element");
            if(starts("</")) {
                p+=2;
                const auto close=name();
                if(close!=e.name) fail("mismatched end tag");
                skip_space();
                if(eof() || s[p]!='>') fail("'>' expected");
                ++p;
                break;
            }
            if(starts("<!--")) {skip_until("-->");continue;}
            if(starts("<![CDATA[")) {
                p+=9;
                const auto end=s.find("]]>",p);
                if(end==std::string_view::npos) fail("unterminated CDATA");
                text.append(s.substr(p,end-p));
                p=end+3;
                continue;
            }
            if(starts("<?")) {skip_until("?>");continue;}
            if(s[p]=='<') {e.children.push_back(element());continue;}
            const auto next=s.find('<',p);
            const auto end=next==std::string_view::npos?s.size():next;
            text+=unescape(s.substr(p,end-p));
            p=end;
        }
        // .NET InnerText of an element without children is its text; with children it is the
        // concatenation, which is not needed here. Trim nothing: values are compared as written.
        e.text=std::move(text);
        return e;
    }
};

std::string lower(std::string s) {
    for(auto& c:s) c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

void collect(const XmlElement& e,std::string_view tag,std::vector<const XmlElement*>& out) {
    for(const auto& c:e.children) {
        if(c.name==tag) out.push_back(&c);
        collect(c,tag,out);
    }
}

std::string trim(std::string_view t) {
    while(!t.empty() && std::isspace(static_cast<unsigned char>(t.front()))) t.remove_prefix(1);
    while(!t.empty() && std::isspace(static_cast<unsigned char>(t.back()))) t.remove_suffix(1);
    return std::string(t);
}

std::string replace_all(std::string s,std::string_view from,std::string_view to) {
    for(std::size_t at=0;(at=s.find(from,at))!=std::string::npos;at+=to.size()) s.replace(at,from.size(),to);
    return s;
}

std::optional<std::string> read_file(const fs::path& path) {
    // A read that returns fewer bytes than the file holds (a transient error on a mounted unit image)
    // is retried rather than treated as a short file.
    for(int attempt=0;attempt<4;++attempt) {
        std::error_code ec;
        const auto size=fs::file_size(path,ec);
        if(ec) return std::nullopt;
        std::ifstream in(path,std::ios::binary);
        if(!in) return std::nullopt;
        std::string data(std::size_t(size),'\0');
        in.read(data.data(),std::streamsize(data.size()));
        if(std::uint64_t(in.gcount())==size) return data;
    }
    return std::nullopt;
}

} // namespace

const std::string* XmlElement::attribute(std::string_view key) const {
    for(const auto& [k,v]:attributes) if(k==key) return &v;
    return nullptr;
}
const XmlElement* XmlElement::child(std::string_view tag) const {
    for(const auto& c:children) if(c.name==tag) return &c;
    return nullptr;
}
std::vector<const XmlElement*> XmlElement::descendants(std::string_view tag) const {
    std::vector<const XmlElement*> out;
    collect(*this,tag,out);
    return out;
}

XmlElement parse_xml(std::string_view text) {
    if(text.size()>=3 && static_cast<unsigned char>(text[0])==0xEF && static_cast<unsigned char>(text[1])==0xBB &&
       static_cast<unsigned char>(text[2])==0xBF) text.remove_prefix(3);
    XmlReader r{text};
    r.skip_misc();
    auto root=r.element();
    return root;
}

// ---- AudioConfig --------------------------------------------------------------------------------
AudioConfig::AudioConfig(FileReader reader,bool sd_universe):reader_(std::move(reader)),sd_(sd_universe) {
    if(const auto text=reader_("AudioClipConfig.xml")) {
        const auto root=parse_xml(*text);
        for(const auto* e:root.descendants("Entry")) {
            const auto* primary=e->attribute("primary");const auto* secondary=e->attribute("secondary");
            const auto* dir=e->attribute("dir");const auto* mapping=e->attribute("mapping");
            if(!primary || !dir || !mapping) continue;
            Entry entry{*primary,secondary?*secondary:std::string(),*dir,*mapping};
            // AudioClipConfigLoader: dictionary[key] = entry, so a later duplicate replaces an earlier one.
            const auto key=std::make_pair(entry.primary,entry.secondary);
            const auto found=index_.find(key);
            if(found!=index_.end()) entries_[found->second]=entry;
            else {index_[key]=entries_.size();entries_.push_back(entry);}
        }
    }
    if(const auto text=reader_("AudioIntroConfig.xml")) {
        const auto root=parse_xml(*text);
        for(const auto& section:root.children) {
            for(const auto& intro:section.children) {
                if(intro.name!="intro") continue;
                const auto* code=intro.child("code");const auto* clip=intro.child("clipPath");
                if(code && clip) intros_[section.name].emplace_back(trim(code->text),trim(clip->text));
            }
        }
    }
}

AudioConfig AudioConfig::from_directory(const fs::path& dir,bool sd_universe) {
    auto reader=[dir](const std::string& name)->std::optional<std::string> {
        if(auto text=read_file(dir/name)) return text;
        std::error_code ec;
        const auto wanted=lower(name);
        for(const auto& item:fs::directory_iterator(dir,ec)) {
            if(!item.is_regular_file(ec)) continue;
            if(lower(item.path().filename().string())==wanted) return read_file(item.path());
        }
        return std::nullopt;
    };
    return AudioConfig(std::move(reader),sd_universe);
}

bool AudioConfig::sd_universe_from_star_flags(const fs::path& star_flags_xml) {
    const auto text=read_file(star_flags_xml);
    if(!text) return false;
    try {
        const auto root=parse_xml(*text);
        for(const auto* flag:root.descendants("Flag")) if(lower(trim(flag->text))=="domestic_sd_universe") return true;
    } catch(const std::exception&) {}
    return false;
}

const std::map<std::string,std::string>* AudioConfig::mapping(const std::string& file_name) const {
    auto found=mappings_.find(file_name);
    if(found==mappings_.end()) {
        std::optional<std::map<std::string,std::string>> table;
        if(const auto text=reader_(file_name)) {
            std::map<std::string,std::string> values;
            try {
                const auto root=parse_xml(*text);
                for(const auto* e:root.descendants("Entry")) {
                    const auto* key=e->attribute("key");const auto* value=e->attribute("value");
                    if(key && value) values[*key]=*value; // AudioMappingTableLoader: last key wins
                }
                table=std::move(values);
            } catch(const std::exception&) {}
        }
        found=mappings_.emplace(file_name,std::move(table)).first;
    }
    return found->second?&*found->second:nullptr;
}

std::optional<std::string> AudioConfig::clip_path(const std::string& primary,const std::string& secondary,
                                                  const std::string& value,std::vector<std::string>* log) const {
    const auto at=index_.find({primary,secondary});
    if(at==index_.end()) return std::nullopt;
    const auto& entry=entries_[at->second];
    const auto* table=mapping(entry.mapping);
    if(!table) {
        if(log) log->push_back("AudioMappingTable '"+entry.mapping+"' file corresponding to primary code '"+primary+
                               "' and secondary code '"+secondary+"' is missing.");
        return std::nullopt;
    }
    const auto found=table->find(value);
    if(found==table->end()) return std::nullopt;
    // Path.Combine(dir, value): dir does not end with a separator, so '\' is inserted.
    std::string path=entry.dir;
    if(!path.empty() && path.back()!='/' && path.back()!='\\') path+='\\';
    path+=found->second;
    return sd_?replace_all(std::move(path),"domestic/","domesticSD/"):path;
}

std::vector<AudioSeq> AudioConfig::intro(const std::string& section) const {
    std::vector<AudioSeq> out;
    const auto found=intros_.find(section);
    if(found==intros_.end()) return out;
    for(const auto& [code,clip]:found->second) {
        AudioSeq seq;
        seq.code=code;
        seq.clips.push_back(sd_?replace_all(clip,"domestic/","domesticSD/"):clip);
        out.push_back(std::move(seq));
    }
    return out;
}

std::vector<std::string> AudioConfig::sections() const {
    std::vector<std::string> out;
    for(const auto& [name,_]:intros_) out.push_back(name);
    return out;
}

namespace {
struct CodeValue {std::string code,value;};
// Regex "(?<Code>[a-zA-Z]+)(?<Value>-?[0-9]+)" over the part, Matches() semantics (leftmost, non-overlapping).
std::vector<CodeValue> scan_pairs(std::string_view part) {
    std::vector<CodeValue> out;
    const auto alpha=[](char c){return std::isalpha(static_cast<unsigned char>(c))!=0;};
    const auto digit=[](char c){return std::isdigit(static_cast<unsigned char>(c))!=0;};
    std::size_t i=0;
    while(i<part.size()) {
        if(!alpha(part[i])) {++i;continue;}
        std::size_t j=i;
        while(j<part.size() && alpha(part[j])) ++j;
        std::size_t k=j;
        if(k<part.size() && part[k]=='-') ++k;
        const auto digits_from=k;
        while(k<part.size() && digit(part[k])) ++k;
        if(k>digits_from) {
            out.push_back({std::string(part.substr(i,j-i)),std::string(part.substr(j,k-j))});
            i=k;
        } else {
            // letters not followed by digits: the regex engine retries from the next position, which
            // can only start a shorter letter run that is also not followed by digits.
            i=j;
        }
    }
    return out;
}
} // namespace

std::vector<AudioSeq> seqs_from_vocal_code(const AudioConfig& config,std::string_view vocal_code,std::vector<std::string>* log) {
    std::vector<AudioSeq> out;
    std::size_t at=0;
    while(at<=vocal_code.size()) {
        const auto colon=vocal_code.find(':',at);
        const auto part=vocal_code.substr(at,colon==std::string_view::npos?std::string_view::npos:colon-at);
        at=colon==std::string_view::npos?vocal_code.size()+1:colon+1;
        if(part.empty()) continue; // StringSplitOptions.RemoveEmptyEntries
        const auto pairs=scan_pairs(part);
        std::string primary1,primary2,primary_value;
        std::string code;
        std::vector<std::string> secondary_clips;
        std::size_t resolved=0;
        for(std::size_t i=0;i<pairs.size();++i) {
            if(i==0) {
                primary1=primary2=pairs[0].code;
                primary_value=pairs[0].value;
                code=pairs[0].code;
            } else {
                primary2+="-"+pairs[i].code;
                const auto clip=config.clip_path(pairs[0].code,pairs[i].code,pairs[i].value,log);
                if(clip && !clip->empty()) {secondary_clips.push_back(*clip);++resolved;}
            }
        }
        const auto full=config.clip_path(primary2,"",primary_value,log);
        if(full) {
            if(resolved+1==pairs.size()) {
                AudioSeq seq;
                seq.code=code;
                seq.clips.push_back(*full); // the primary clip is inserted before the secondaries
                for(auto& c:secondary_clips) seq.clips.push_back(std::move(c));
                out.push_back(std::move(seq));
            } else if(log) {
                log->push_back("The following audio sequence '"+std::string(part)+"' could not be resolved because at least one of the secondary codes was invalid.");
            }
        } else if(const auto fallback=config.clip_path(primary1,"",primary_value,log)) {
            if(log) log->push_back("Full code could not be resolved for the '"+std::string(part)+"' audio sequence. Falling back to primary code '"+primary1+"' only.");
            AudioSeq seq;
            seq.code=primary1;
            seq.clips.push_back(*fallback);
            out.push_back(std::move(seq));
        }
    }
    return out;
}

// ---- VocalSequence ------------------------------------------------------------------------------
VocalSequence parse_vocal_sequence(std::string_view xml) {
    const auto root=parse_xml(xml);
    VocalSequence out;
    if(const auto* e=root.child("srcRec")) out.src_rec=trim(e->text);
    if(const auto* e=root.child("dstRec")) out.dst_rec=trim(e->text);
    for(const auto* e:root.descendants("vocalClip")) {
        if(const auto* max=e->attribute("maxDuration")) out.max_durations.push_back(std::atoi(max->c_str()));
    }
    // SortVocalClips: descending by MaxDuration (y - x).
    std::stable_sort(out.max_durations.begin(),out.max_durations.end(),[](int a,int b){return a>b;});
    for(const auto* g:root.descendants("clipGroup")) {
        ClipGroup group;
        for(const auto* e:g->descendants("entry")) {
            GroupEntry entry;
            if(const auto* code=e->attribute("code")) entry.code=*code;
            if(const auto* req=e->attribute("required")) entry.required=lower(*req)=="true";
            group.entries.push_back(std::move(entry));
        }
        out.groups.push_back(std::move(group));
    }
    return out;
}

// ---- audio files --------------------------------------------------------------------------------
std::int64_t WavInfo::milliseconds() const {
    const auto bytes_per_second=std::uint64_t(rate)*channels*(bits/8u);
    if(!bytes_per_second) return 0;
    const double seconds=double(data_bytes)/double(bytes_per_second);
    // TimeSpan.FromSeconds (.NET Framework): value*1000 + 0.5 truncated to whole milliseconds.
    return static_cast<std::int64_t>(seconds*1000.0+(seconds>=0?0.5:-0.5));
}

namespace {
std::uint32_t u32(const std::string& b,std::size_t at) {
    return std::uint32_t(static_cast<unsigned char>(b[at]))|std::uint32_t(static_cast<unsigned char>(b[at+1]))<<8|
           std::uint32_t(static_cast<unsigned char>(b[at+2]))<<16|std::uint32_t(static_cast<unsigned char>(b[at+3]))<<24;
}
std::uint16_t u16(const std::string& b,std::size_t at) {
    return std::uint16_t(static_cast<unsigned char>(b[at])|static_cast<unsigned char>(b[at+1])<<8);
}

struct WavFile {
    WavInfo info;
    std::size_t data_at=0;
};

WavFile parse_wav(const std::string& bytes,bool header_only_check) {
    WavFile out;
    out.info.exists=true;
    if(bytes.size()<24 || std::memcmp(bytes.data(),"RIFF",4)!=0 || std::memcmp(bytes.data()+8,"WAVE",4)!=0) {
        out.info.error="File type not supported or recognized";
        return out;
    }
    // WaveSourceFactory.IsSupported inspects bytes 22/23 (the channel count of a canonical header).
    const auto channels_at_22=u16(bytes,22);
    out.info.supported=channels_at_22==2 || channels_at_22==6;
    if(!out.info.supported) out.info.error="File type not supported or recognized";
    std::size_t pos=12;
    bool have_fmt=false;
    while(pos+8<=bytes.size()) {
        const auto size=u32(bytes,pos+4);
        if(std::memcmp(bytes.data()+pos,"fmt ",4)==0 && pos+8+16<=bytes.size()) {
            out.info.channels=u16(bytes,pos+10);
            out.info.rate=u32(bytes,pos+12);
            out.info.bits=u16(bytes,pos+22);
            have_fmt=true;
        } else if(std::memcmp(bytes.data()+pos,"data",4)==0) {
            out.data_at=pos+8;
            out.info.data_bytes=size; // as declared; callers clamp to the file they actually hold
            if(have_fmt || header_only_check) break;
        }
        pos+=8+size+(size&1u);
    }
    if(!have_fmt || !out.data_at) {out.info.supported=false;out.info.error="Not a PCM wave file";}
    return out;
}
} // namespace

WavInfo read_wav_info(const fs::path& path) {
    std::error_code ec;
    if(!fs::is_regular_file(path,ec)) return {};
    std::ifstream in(path,std::ios::binary);
    if(!in) return {};
    // The header and the chunk list sit in the first bytes of these files; read what the scan needs.
    std::string head(4096,'\0');
    in.read(head.data(),std::streamsize(head.size()));
    head.resize(std::size_t(in.gcount()));
    auto file=parse_wav(head,false);
    if(!file.data_at && head.size()==4096) {
        // 'data' chunk beyond the first 4 KiB (large LIST chunks): scan the whole file.
        in.clear();in.seekg(0);
        std::string all((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
        file=parse_wav(all,false);
    }
    if(file.data_at) {
        // data chunk sizes beyond the file (truncated writers) are clamped to what exists.
        const auto total=std::uint64_t(fs::file_size(path,ec));
        if(total>file.data_at) file.info.data_bytes=std::min<std::uint64_t>(file.info.data_bytes,total-file.data_at);
    }
    return file.info;
}

// ---- GenerateVocalClips --------------------------------------------------------------------------
namespace {

// .NET Framework 2.0-4.0 ArraySortHelper<T>.QuickSort (List<T>.Sort(Comparison)): median-of-three
// partitioning with no insertion-sort cut-off. Unstable, which is visible in the order of
// zero-ordered group entries, so the derived record text is reproduced with the same algorithm.
template<class T,class Cmp>
void swap_if_greater(std::vector<T>& a,std::size_t i,std::size_t j,Cmp cmp) {
    if(i!=j && cmp(a[i],a[j])>0) std::swap(a[i],a[j]);
}
template<class T,class Cmp>
void quick_sort(std::vector<T>& keys,long left,long right,Cmp cmp) {
    do {
        long a=left,b=right;
        const long mid=a+((b-a)>>1);
        swap_if_greater(keys,std::size_t(a),std::size_t(mid),cmp);
        swap_if_greater(keys,std::size_t(a),std::size_t(b),cmp);
        swap_if_greater(keys,std::size_t(mid),std::size_t(b),cmp);
        const T pivot=keys[std::size_t(mid)];
        do {
            while(cmp(keys[std::size_t(a)],pivot)<0) ++a;
            while(cmp(pivot,keys[std::size_t(b)])<0) --b;
            if(a>b) break;
            if(a<b) std::swap(keys[std::size_t(a)],keys[std::size_t(b)]);
            ++a;--b;
        } while(a<=b);
        if(b-left<=right-a) {
            if(left<b) quick_sort(keys,left,b,cmp);
            left=a;
        } else {
            if(a<right) quick_sort(keys,a,right,cmp);
            right=b;
        }
    } while(left<right);
}

struct LiveEntry {
    std::string code;
    bool required=false;
    int order=0;                    // ClipGroupEntry.Order (0 until an audioSeq matches)
    std::vector<std::string> files; // ClipGroupEntry.FileNames
};
struct LiveGroup {std::vector<LiveEntry> entries;};

std::string join_path(const std::string& root,const std::string& rel) {
    if(root.empty()) return rel;
    if(root.back()=='/' || root.back()=='\\') return root+rel;
    return root+"\\"+rel;
}

} // namespace

BuildResult build_vocal_clips(const VocalSequence& table,const std::vector<AudioSeq>& seqs,
                              const std::string& audio_root,const InfoProvider& info) {
    BuildResult result;
    std::vector<LiveGroup> groups;
    for(const auto& g:table.groups) {
        LiveGroup live;
        for(const auto& e:g.entries) live.entries.push_back({e.code,e.required,0,{}});
        groups.push_back(std::move(live));
    }
    // The front group object persists between slots; BuiltClip.codes is read from it at the end
    // (WriteVocalClipRecords), so every slot that used a group sees its final entry order.
    std::vector<std::shared_ptr<LiveGroup>> queue;
    for(auto& g:groups) queue.push_back(std::make_shared<LiveGroup>(std::move(g)));
    std::vector<std::shared_ptr<LiveGroup>> clip_group;
    std::int64_t previous_ms=0;
    int index=0;
    std::set<std::string> missing;
    try {
        for(const int max_duration:table.max_durations) {
            while(!queue.empty()) {
                const std::int64_t max_ms=std::int64_t(max_duration)*1000;
                if(max_ms<previous_ms || previous_ms==0) {
                    auto group=queue.front();
                    // ClipGroupIsValid: every audioSeq whose code names an entry re-fills it.
                    int number=0;
                    for(const auto& seq:seqs) {
                        auto entry=std::find_if(group->entries.begin(),group->entries.end(),[&](const LiveEntry& e){return e.code==seq.code;});
                        if(entry==group->entries.end()) continue; // FindEntry returns the first match
                        entry->files.clear();
                        for(const auto& clip:seq.clips) entry->files.push_back(join_path(audio_root,clip));
                        entry->order=number++;
                    }
                    bool valid=true;
                    for(const auto& entry:group->entries) {
                        bool exists=!entry.files.empty();
                        for(const auto& f:entry.files) if(!info(f).exists) exists=false;
                        if(!exists && entry.required) {valid=false;break;}
                    }
                    if(!valid) {queue.erase(queue.begin());continue;}
                    // ClipGroup.Valid sorts in place only after the validity check passed.
                    quick_sort(group->entries,0,long(group->entries.size())-1,[](const LiveEntry& x,const LiveEntry& y){return x.order-y.order;});
                    // BuildVocalClip: AudioComposer.AddClip for every file (a missing or unsupported
                    // file throws and aborts the record), total checked after each entry.
                    std::int64_t total_ms=0;
                    bool fits=true;
                    std::vector<PhraseClip> parts;
                    unsigned channels=0;
                    for(const auto& entry:group->entries) {
                        for(const auto& f:entry.files) {
                            const auto wav=info(f);
                            if(!wav.exists) {
                                missing.insert(f);
                                throw std::runtime_error("Could not find file '"+f+"'.");
                            }
                            if(!wav.supported) throw std::runtime_error("File type not supported or recognized: "+f);
                            PhraseClip part;
                            part.code=entry.code;
                            part.file=f;
                            part.start=double(total_ms)/1000.0;
                            total_ms+=wav.milliseconds();
                            part.end=double(total_ms)/1000.0;
                            channels=std::max(channels,wav.channels);
                            parts.push_back(std::move(part));
                        }
                        if(total_ms>max_ms) {fits=false;break;}
                    }
                    if(fits && total_ms>0) {
                        BuiltClip clip;
                        clip.index=index++;
                        clip.max_duration=max_duration;
                        clip.milliseconds=total_ms;
                        clip.parts=std::move(parts);
                        clip.channels=channels;
                        result.clips.push_back(std::move(clip));
                        clip_group.push_back(group);
                        previous_ms=total_ms;
                        break;
                    }
                    queue.erase(queue.begin());
                } else if(previous_ms>0) {
                    BuiltClip clip=result.clips.back();
                    clip.index=index++;
                    clip.max_duration=max_duration;
                    clip.shared=true;
                    result.clips.push_back(std::move(clip));
                    clip_group.push_back(queue.front());
                    break;
                }
            }
        }
    } catch(const std::exception& ex) {
        result.error=ex.what();
        result.log.push_back(ex.what());
        result.clips.clear();
        clip_group.clear();
    }
    for(std::size_t i=0;i<result.clips.size();++i) {
        for(const auto& e:clip_group[i]->entries) result.clips[i].codes.push_back(e.code);
    }
    result.missing.assign(missing.begin(),missing.end());
    return result;
}

bool write_phrase_wav(const BuiltClip& clip,const fs::path& out,std::string* error) {
    const auto fail=[&](std::string message) {if(error) *error=std::move(message);return false;};
    if(clip.parts.empty()) return fail("no clips");
    const unsigned channels=clip.channels;
    std::string pcm;
    for(const auto& part:clip.parts) {
        const auto bytes=read_file(fs::path(part.file));
        if(!bytes) return fail("cannot read "+part.file);
        const auto wav=parse_wav(*bytes,false);
        if(!wav.info.supported || !wav.data_at) return fail("unsupported wave file "+part.file);
        if(wav.info.rate!=48000 || wav.info.bits!=16 || wav.info.channels!=channels)
            return fail("WaveFormatConversionStream (ACM) conversion not reconstructed: "+part.file);
        pcm.append(*bytes,wav.data_at,std::size_t(std::min<std::uint64_t>(wav.info.data_bytes,bytes->size()-wav.data_at)));
    }
    std::error_code ec;
    fs::create_directories(out.parent_path(),ec);
    std::ofstream o(out,std::ios::binary|std::ios::trunc);
    if(!o) return fail("cannot write "+out.string());
    const auto put32=[&](std::uint32_t v){char b[4]={char(v),char(v>>8),char(v>>16),char(v>>24)};o.write(b,4);};
    const auto put16=[&](std::uint16_t v){char b[2]={char(v),char(v>>8)};o.write(b,2);};
    // NAudio WaveFileWriter: RIFF, 18-byte fmt chunk (cbSize 0), data.
    o.write("RIFF",4);put32(std::uint32_t(4+8+18+8+pcm.size()));o.write("WAVE",4);
    o.write("fmt ",4);put32(18);put16(1);put16(std::uint16_t(channels));put32(48000);
    put32(48000u*channels*2u);put16(std::uint16_t(channels*2u));put16(16);put16(0);
    o.write("data",4);put32(std::uint32_t(pcm.size()));
    o.write(pcm.data(),std::streamsize(pcm.size()));
    o.close();
    // The file must be exactly header + the clips' PCM; anything else is reported, never left behind silently.
    std::error_code size_ec;
    if(!o || fs::file_size(out,size_ec)!=46u+pcm.size() || size_ec) return fail("short write to "+out.string());
    return true;
}

std::string format_seconds_n2(std::int64_t milliseconds) {
    // double.ToString("N2") on a millisecond-exact value: the shortest 15-digit decimal is the
    // millisecond figure, rounded half away from zero at the second decimal.
    const bool negative=milliseconds<0;
    const std::int64_t m=negative?-milliseconds:milliseconds;
    const std::int64_t centis=(m+5)/10;
    char text[48];
    std::snprintf(text,sizeof text,"%s%lld.%02lld",negative?"-":"",static_cast<long long>(centis/100),static_cast<long long>(centis%100));
    return text;
}

namespace {
std::string escape(std::string_view t) {
    std::string out;
    for(const char c:t) {
        switch(c) {
            case '&': out+="&amp;";break;
            case '<': out+="&lt;";break;
            case '>': out+="&gt;";break;
            default: out+=c;
        }
    }
    return out;
}
} // namespace

std::string derived_record_xml(const std::string& record_name,const std::string& key,const std::string& proc_tm,
                               const std::string& vocal_code,const BuildResult& built,
                               const std::function<std::string(const BuiltClip&)>& clip_file) {
    std::string xml="<"+record_name+"><key>"+escape(key)+"</key><procTm>"+escape(proc_tm)+"</procTm><vocalCd>"+
                    escape(vocal_code)+"</vocalCd><vocalClips>";
    for(const auto& c:built.clips) {
        xml+="<vocalClip index=\""+std::to_string(c.index)+"\" duration=\""+format_seconds_n2(c.milliseconds)+"\">"+
             escape(clip_file(c))+"</vocalClip>";
    }
    xml+="</vocalClips><audioClipGroups>";
    for(const auto& c:built.clips) {
        xml+="<audioCodes index=\""+std::to_string(c.index)+"\">";
        for(const auto& code:c.codes) xml+="<audioCode>"+escape(code)+"</audioCode>";
        xml+="</audioCodes>";
    }
    xml+="</audioClipGroups></"+record_name+">";
    return xml;
}

// ---- products -----------------------------------------------------------------------------------
const char* kind_name(Kind k) {
    switch(k) {
        case Kind::observation: return "observation";
        case Kind::daypart: return "daypart";
        case Kind::daypart_composite: return "composite";
        case Kind::headline: return "headline";
    }
    return "";
}

std::optional<Kind> parse_kind(std::string_view text) {
    const auto t=lower(std::string(text));
    if(t=="observation" || t=="obs") return Kind::observation;
    if(t=="daypart" || t=="dd") return Kind::daypart;
    if(t=="composite" || t=="daypart_composite" || t=="daypartcomposite") return Kind::daypart_composite;
    if(t=="headline" || t=="he") return Kind::headline;
    return std::nullopt;
}

KindInfo kind_info(Kind k) {
    switch(k) {
        case Kind::observation: return {"LocalObsAudio.xml","MORecord","DerivedObsVocalClips"};
        case Kind::daypart: return {"LocalDaypartFcstAudio.xml","DDRecord","DerivedDaypartFcstVocalClips"};
        case Kind::daypart_composite: return {"LocalDaypartCompositeFcstAudio.xml","DDRecord","DerivedDaypartCompositeFcstVocalClips"};
        case Kind::headline: return {"LocalHeadlineAudio.xml","","HeadlineVocalClips"};
    }
    return {"","",""};
}

namespace {
bool unit_sd(const Unit& unit) {
    if(unit.sd_universe) return *unit.sd_universe;
    return AudioConfig::sd_universe_from_star_flags(unit.managed/"Config"/"StarFlags.xml");
}
} // namespace

Session::Session(Unit unit):unit_(std::move(unit)),config_(AudioConfig::from_directory(unit_.managed/"AudioConfig",unit_sd(unit_))) {}

Narration Session::plan(Kind kind,std::string_view vocal_code) {
    Narration n;
    n.kind=kind;
    n.vocal_code=std::string(vocal_code);
    const auto info=kind_info(kind);
    if(info.intro_section[0]) n.seqs=config_.intro(info.intro_section);
    auto coded=seqs_from_vocal_code(config_,vocal_code,&n.built.log);
    for(auto& s:coded) n.seqs.push_back(std::move(s));
    auto table=tables_.find(int(kind));
    if(table==tables_.end()) {
        std::optional<VocalSequence> parsed;
        if(const auto text=read_file(unit_.managed/"DataCuts"/"VocalSequence"/info.sequence_file)) parsed=parse_vocal_sequence(*text);
        table=tables_.emplace(int(kind),std::move(parsed)).first;
    }
    if(!table->second) {n.built.error="missing VocalSequence table "+std::string(info.sequence_file);return n;}
    auto log=std::move(n.built.log);
    n.built=build_vocal_clips(*table->second,n.seqs,unit_.audio_root.string(),[this](const std::string& path)->WavInfo {
        auto found=info_.find(path);
        if(found==info_.end()) found=info_.emplace(path,read_wav_info(fs::path(path))).first;
        return found->second;
    });
    n.built.log.insert(n.built.log.begin(),log.begin(),log.end());
    return n;
}

Narration plan_narration(const Unit& unit,Kind kind,std::string_view vocal_code) {
    Session session(unit);
    return session.plan(kind,vocal_code);
}

Narration build_narration(const Unit& unit,Kind kind,std::string_view vocal_code,const fs::path& out_dir,const std::string& prefix) {
    Session session(unit);
    return session.build(kind,vocal_code,out_dir,prefix);
}

Narration Session::build(Kind kind,std::string_view vocal_code,const fs::path& out_dir,const std::string& prefix) {
    auto n=plan(kind,vocal_code);
    std::map<std::string,fs::path> by_content;
    for(auto& clip:n.built.clips) {
        std::string signature;
        for(const auto& p:clip.parts) signature+=p.file+"|";
        auto known=by_content.find(signature);
        if(known==by_content.end()) {
            std::uint32_t hash=2166136261u;
            for(const unsigned char c:signature) hash=(hash^c)*16777619u;
            char name[64];
            std::snprintf(name,sizeof name,"%s%08X.wav",prefix.c_str(),hash);
            const auto path=out_dir/name;
            std::string error;
            if(!write_phrase_wav(clip,path,&error)) {
                n.built.error=error;
                n.built.log.push_back(error);
                n.built.clips.clear();
                n.files.clear();
                return n;
            }
            known=by_content.emplace(signature,path).first;
        }
        n.files.push_back(known->second);
    }
    return n;
}

std::optional<std::size_t> pick_variant(const std::vector<double>& lengths_seconds,double span_frames,bool allow_truncate) {
    for(std::size_t i=0;i<lengths_seconds.size();++i) {
        if(!(lengths_seconds[i]>=0)) continue; // empty entries are skipped (IsNullOrEmpty)
        if(allow_truncate || lengths_seconds[i]*30.0<=span_frames) return i;
    }
    return std::nullopt;
}

// ---- inventory ----------------------------------------------------------------------------------
Inventory take_inventory(const Unit& unit) {
    Inventory inv;
    const auto config=AudioConfig::from_directory(unit.managed/"AudioConfig",unit_sd(unit));
    std::set<std::string> counted;
    const auto note_file=[&](const std::string& rel,bool& present) {
        const auto path=fs::path(join_path(unit.audio_root.string(),rel));
        const auto wav=read_wav_info(path);
        present=wav.exists;
        if(!wav.exists || !counted.insert(lower(path.lexically_normal().string())).second) return;
        char text[96];
        std::snprintf(text,sizeof text,"wav %u Hz %u-bit %uch%s",wav.rate,wav.bits,wav.channels,wav.supported?"":" (unsupported by WaveSourceFactory)");
        ++inv.formats[text];
    };
    std::set<std::string> dirs_counted;
    for(const auto& e:config.entries()) {
        InventoryRow row;
        row.primary=e.primary;row.secondary=e.secondary;row.dir=e.dir;row.mapping=e.mapping;
        if(config.sd_universe()) row.dir=replace_all(row.dir,"domestic/","domesticSD/");
        const auto* table=config.mapping(e.mapping);
        row.mapping_found=table!=nullptr;
        std::set<std::string> mapped_names;
        if(table) {
            for(const auto& [key,value]:*table) {
                ++row.mapped;
                mapped_names.insert(lower(value));
                bool present=false;
                note_file(row.dir+"\\"+value,present);
                if(present) ++row.present;
                else row.missing.push_back(row.dir+"\\"+value);
            }
        }
        std::error_code ec;
        const auto dir=fs::path(join_path(unit.audio_root.string(),row.dir));
        if(fs::is_directory(dir,ec)) {
            for(const auto& item:fs::directory_iterator(dir,ec)) {
                if(!item.is_regular_file(ec)) continue;
                ++row.files_in_dir;
                if(!mapped_names.count(lower(item.path().filename().string()))) ++row.unmapped_files;
                if(dirs_counted.insert(lower(dir.string()+"|"+item.path().filename().string())).second)
                    ++inv.extensions[lower(item.path().extension().string())];
            }
        }
        inv.rows.push_back(std::move(row));
    }
    for(const auto& section:config.sections()) {
        for(const auto& seq:config.intro(section)) {
            ++inv.intro_total;
            bool present=false;
            note_file(seq.clips.front(),present);
            if(present) ++inv.intro_present;
            else inv.intro_missing.push_back(section+":"+seq.code+" "+seq.clips.front());
        }
    }
    return inv;
}

} // namespace videlicet::narration
