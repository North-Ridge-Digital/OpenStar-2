#include "videlicet/narration.hpp"

#include <cstdio>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

// videlicet narration plan|batch|inventory (docs/NARRATION_EVIDENCE.md).
namespace videlicet::narration {
namespace {
namespace fs=std::filesystem;

std::string json_string(std::string_view text) {
    std::string out="\"";
    for(const unsigned char c:text) {
        switch(c) {
            case '"': out+="\\\"";break;
            case '\\': out+="\\\\";break;
            case '\n': out+="\\n";break;
            case '\r': out+="\\r";break;
            case '\t': out+="\\t";break;
            default:
                if(c<0x20) {char b[8];std::snprintf(b,sizeof b,"\\u%04x",c);out+=b;}
                else out+=char(c);
        }
    }
    return out+"\"";
}

std::string number(double v) {
    char t[48];
    std::snprintf(t,sizeof t,"%.3f",v);
    return t;
}

std::string narration_json(const Narration& n) {
    std::ostringstream o;
    o<<"{\"kind\":"<<json_string(kind_name(n.kind))<<",\"vocalCode\":"<<json_string(n.vocal_code)<<",\"seqs\":[";
    for(std::size_t i=0;i<n.seqs.size();++i) {
        if(i) o<<',';
        o<<"{\"code\":"<<json_string(n.seqs[i].code)<<",\"clips\":[";
        for(std::size_t j=0;j<n.seqs[i].clips.size();++j) {if(j) o<<',';o<<json_string(n.seqs[i].clips[j]);}
        o<<"]}";
    }
    o<<"],\"clips\":[";
    for(std::size_t i=0;i<n.built.clips.size();++i) {
        const auto& c=n.built.clips[i];
        if(i) o<<',';
        o<<"{\"index\":"<<c.index<<",\"maxDuration\":"<<c.max_duration<<",\"milliseconds\":"<<c.milliseconds
         <<",\"seconds\":"<<number(c.seconds())<<",\"length\":"<<json_string(format_seconds_n2(c.milliseconds))
         <<",\"shared\":"<<(c.shared?"true":"false")<<",\"channels\":"<<c.channels;
        if(i<n.files.size()) o<<",\"file\":"<<json_string(n.files[i].string());
        o<<",\"codes\":[";
        for(std::size_t j=0;j<c.codes.size();++j) {if(j) o<<',';o<<json_string(c.codes[j]);}
        o<<"],\"parts\":[";
        for(std::size_t j=0;j<c.parts.size();++j) {
            if(j) o<<',';
            o<<"{\"code\":"<<json_string(c.parts[j].code)<<",\"file\":"<<json_string(c.parts[j].file)
             <<",\"start\":"<<number(c.parts[j].start)<<",\"end\":"<<number(c.parts[j].end)<<"}";
        }
        o<<"]}";
    }
    o<<"],\"missing\":[";
    for(std::size_t i=0;i<n.built.missing.size();++i) {if(i) o<<',';o<<json_string(n.built.missing[i]);}
    o<<"],\"log\":[";
    for(std::size_t i=0;i<n.built.log.size();++i) {if(i) o<<',';o<<json_string(n.built.log[i]);}
    o<<"],\"error\":"<<json_string(n.built.error)<<"}";
    return o.str();
}

struct Options {
    Unit unit;
    std::optional<fs::path> out;
    std::string kind,code,prefix="VocalClip";
};

Options parse_options(int argc,char** argv,int first) {
    Options o;
    for(int i=first;i<argc;++i) {
        const std::string_view arg=argv[i];
        const auto value=[&]()->std::string {
            if(i+1>=argc) throw std::invalid_argument("missing value for "+std::string(arg));
            return argv[++i];
        };
        if(arg=="--managed") o.unit.managed=value();
        else if(arg=="--audio-root") o.unit.audio_root=value();
        else if(arg=="--kind") o.kind=value();
        else if(arg=="--code") o.code=value();
        else if(arg=="--out") o.out=fs::path(value());
        else if(arg=="--prefix") o.prefix=value();
        else if(arg=="--sd") o.unit.sd_universe=true;
        else if(arg=="--hd") o.unit.sd_universe=false;
        else throw std::invalid_argument("unknown narration option "+std::string(arg));
    }
    if(o.unit.managed.empty() || o.unit.audio_root.empty()) throw std::invalid_argument("--managed and --audio-root are required");
    return o;
}

} // namespace

int narration_main(int argc,char** argv) {
    if(argc<3) throw std::invalid_argument(
        "narration plan --managed <...\\TWC\\i2\\Managed> --audio-root <...\\viz\\data\\audio> --kind observation|daypart|composite|headline --code <vocal code> [--out DIR] [--sd|--hd]\n"
        "narration batch --managed .. --audio-root ..   (stdin: <kind><TAB><code> per line; one JSON object per line)\n"
        "narration inventory --managed .. --audio-root ..");
    const std::string_view command=argv[2];
    const auto options=parse_options(argc,argv,3);
    if(command=="plan") {
        const auto kind=parse_kind(options.kind);
        if(!kind) throw std::invalid_argument("--kind must be observation, daypart, composite or headline");
        const auto n=options.out?build_narration(options.unit,*kind,options.code,*options.out,options.prefix)
                                :plan_narration(options.unit,*kind,options.code);
        std::cout<<narration_json(n)<<'\n';
        return n.built.error.empty()?0:2;
    }
    if(command=="batch") {
        std::string line;
        Session session(options.unit);
        while(std::getline(std::cin,line)) {
            if(!line.empty() && line.back()=='\r') line.pop_back();
            const auto tab=line.find('\t');
            if(tab==std::string::npos) continue;
            const auto kind=parse_kind(line.substr(0,tab));
            if(!kind) {std::cout<<"{\"error\":\"bad kind\"}\n";continue;}
            const auto n=session.plan(*kind,line.substr(tab+1));
            std::cout<<narration_json(n)<<'\n';
        }
        return 0;
    }
    if(command=="inventory") {
        const auto inv=take_inventory(options.unit);
        std::ostringstream o;
        o<<"{\"rows\":[";
        for(std::size_t i=0;i<inv.rows.size();++i) {
            const auto& r=inv.rows[i];
            if(i) o<<',';
            o<<"{\"primary\":"<<json_string(r.primary)<<",\"secondary\":"<<json_string(r.secondary)<<",\"dir\":"<<json_string(r.dir)
             <<",\"mapping\":"<<json_string(r.mapping)<<",\"mappingFound\":"<<(r.mapping_found?"true":"false")
             <<",\"mapped\":"<<r.mapped<<",\"present\":"<<r.present<<",\"filesInDir\":"<<r.files_in_dir
             <<",\"unmappedFiles\":"<<r.unmapped_files<<",\"missing\":[";
            for(std::size_t j=0;j<r.missing.size();++j) {if(j) o<<',';o<<json_string(r.missing[j]);}
            o<<"]}";
        }
        o<<"],\"formats\":{";
        bool first=true;
        for(const auto& [k,v]:inv.formats) {if(!first) o<<',';first=false;o<<json_string(k)<<':'<<v;}
        o<<"},\"extensions\":{";
        first=true;
        for(const auto& [k,v]:inv.extensions) {if(!first) o<<',';first=false;o<<json_string(k)<<':'<<v;}
        o<<"},\"intro\":{\"total\":"<<inv.intro_total<<",\"present\":"<<inv.intro_present<<",\"missing\":[";
        for(std::size_t j=0;j<inv.intro_missing.size();++j) {if(j) o<<',';o<<json_string(inv.intro_missing[j]);}
        o<<"]}}";
        std::cout<<o.str()<<'\n';
        return 0;
    }
    throw std::invalid_argument("unknown narration command");
}

} // namespace videlicet::narration
