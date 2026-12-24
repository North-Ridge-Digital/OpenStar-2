#include "videlicet/datapool_schema.hpp"
#include <algorithm>
#include <charconv>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <stdexcept>

namespace videlicet::datapool {
void Object::register_value_handler(std::string_view path,const std::shared_ptr<Handler>& handler) {
    if(!handler || path.empty()) throw std::invalid_argument("invalid DataObject path binding");
    if(get_field(path)) {Structure::register_value_handler(path,handler);return;}
    // DataObject::registerHandler 100117B0: missing members search ancestors,
    // then delegate to the DataPool root even if its field does not exist yet.
    // The reconstruction's selected pool is the terminal Structure.
    for(auto* node=parent();node;node=node->parent()) {
        if(node->get_field(path) || !node->parent()) {node->register_value_handler(path,handler);return;}
    }
    if(handler->field) handler->field->unregister_handler(handler);
}
void Object::unregister_value_handler(const std::shared_ptr<Handler>& handler) {
    // 1000E080: declared object fields survive the last observer's removal.
    if(handler && handler->field) handler->field->unregister_handler(handler);
}
bool Object::copy_from(Field& field,int,int,int) {
    auto source=dynamic_cast<Object*>(&field);
    if(!source || source->identity_!=identity_) return false;
    // Type identity survives owned schema snapshots. Layout changes after
    // instantiation require live type-change callbacks, not partial copies.
    if(source->size()!=size()) throw std::invalid_argument("DataPool copy schema mismatch");
    for(std::size_t i=0;i<size();++i) {
        auto target=by_index(static_cast<int>(i));
        auto value=source->by_index(static_cast<int>(i));
        if(value->name()!=target->name()) throw std::invalid_argument("DataPool copy schema mismatch");
    }
    for(std::size_t i=0;i<size();++i) {
        auto value=source->by_index(static_cast<int>(i));
        if(!value->name().starts_with('#')) by_index(static_cast<int>(i))->copy_from(*value);
    }
    return true;
}
namespace {
// DataPoolLib.dll's text helpers, ported as they are: they cut the buffer in place (a NUL where a delimiter was) and
// later steps read across those NULs, so the .dp grammar is whatever these pointer walks accept.
bool blank(char c) {return c==' ' || c=='\t' || c=='\n' || c=='\r';}
// skipSpaces 100163E0: never null for a non-null string (a NUL is not a blank)
char* skip_spaces(char* s) {
    if(!s) return nullptr;
    while(blank(*s)) ++s;
    return s;
}
// getToDelimiter 100163A0: the first `delimiter` becomes NUL and the text after it is returned; null when there is none
char* get_to_delimiter(char* s,char delimiter) {
    if(!s) return nullptr;
    while(*s && *s!=delimiter) ++s;
    if(!*s) return nullptr;
    *s=0;
    return s+1;
}
// removeSpaces 10016410: leading blanks skipped, trailing spaces and tabs only (not CR / LF) cut, the first character never cut
char* remove_spaces(char* s) {
    s=skip_spaces(s);
    if(!s) return nullptr;
    if(const auto n=std::strlen(s)) {
        for(char* i=s+n-1;i!=s;*i--=0)
            if(*i!=' ' && *i!='\t') break;
    }
    return s;
}
// getWord 10016360: the word ends at the first blank or NUL, which becomes NUL
char* get_word(char* s) {
    if(!s) return nullptr;
    char* p=s;
    while(*p && !blank(*p)) ++p;
    *p=0;
    return s;
}
// getNextCommand 10016620: the command ends at a `delimiter` outside braces and outside quoting; quoting is toggled only by
// two quotes in a row (`""`), after which the previous character counts as NUL (so `"""` toggles once); a `}` too many
// makes the depth negative and no later `;` ends the command. The cerr "Couldn't find closing bracket" branch is unreachable.
char* get_next_command(char* s,char delimiter) {
    if(!s) return nullptr;
    int depth=0;bool quoted=false;char previous=0;
    char* p=s;char c=*p;
    while(c) {
        if(c==delimiter && depth==0 && !quoted) break;
        if(c=='{') {if(!quoted) ++depth;}
        else if(c=='}') {if(!quoted) --depth;}
        else if(c=='"' && previous=='"') {c=0;quoted=!quoted;}
        ++p;previous=c;c=*p;
    }
    if(c==delimiter) *p=0;
    return c?p+1:nullptr;
}
}
bool is_type_file(const std::filesystem::path& file) {
    auto extension=file.extension().string();
    for(auto& c:extension) c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return extension==".dp";
}
void Schemas::load(std::string_view text) {
    // DataObject::readTypesTable 1000AB60 reads the file in binary (_open 0x8000) into a buffer of its size + 512 and copies it without
    // the comments: at `//` it skips to the next LF, which is kept. The text ends at its first NUL (C strings). A comment that is not ended
    // by a LF reads past the file's bytes into the uninitialised rest of the buffer in the original (undefined); here it ends the text.
    if(const auto nul=text.find('\0');nul!=text.npos) text=text.substr(0,nul);
    std::string clean;
    for(std::size_t i=0;i<text.size();) {
        if(text[i]=='/' && i+1<text.size() && text[i+1]=='/') {
            i+=2;
            while(i<text.size() && text[i]!='\n') ++i;
            if(i==text.size()) break;
        }
        clean+=text[i++];
    }
    // The parse works on a NUL padded copy (DataObjectTypesTable::parse copies the text into a std::string): a field without a name reads
    // the bytes after its own NUL (below), and past the end of the text those are 0 here, uninitialised in the original.
    std::vector<char> buffer(clean.begin(),clean.end());
    buffer.resize(clean.size()+512,0);
    auto pending=types_;
    auto identities=identities_;
    auto warnings=diagnostics_;
    // DataObjectTypesTable::alreadyDefinedType 100073C0: "string" or a name in m_sDataNames, the names addType 100081A0 added so far
    // (the constructor 10007B90 puts "string" there). A type is added after its body is parsed, so a field cannot have the type it is in
    // unless an earlier definition added it, and a field of a type defined further on is ignored.
    const auto defined=[&pending](const char* type) {return std::strcmp(type,"string")==0 || pending.contains(std::string_view(type));};
    // DataObjectField::parse 100079B0: `type name[size] = default`. The type is the first word (must be defined, case sensitive); the name is
    // the rest up to `[` or `=`, not trimmed at its end ("a " and "a" differ); size = atoi of the text after `[` up to `]` (1 without `[`);
    // the default is the text after the first `=` with leading blanks skipped. A word that ends the field leaves the name to the bytes after its NUL.
    const auto parse_field=[&](char* text,const std::string& type_name,std::vector<FieldDeclaration>& out) {
        const std::string original(text);
        char* assign=get_to_delimiter(text,'=');
        char* word=get_word(skip_spaces(text));
        if(word && *word && defined(word)) {
            FieldDeclaration field;
            field.type=word;
            char* name=skip_spaces(word+std::strlen(word)+1);
            char* bracket=get_to_delimiter(name,'[');
            field.name=name;
            if(bracket) {get_to_delimiter(bracket,']');field.count=std::atoi(bracket);}
            if(assign) field.initial=skip_spaces(assign);
            // The original's field table is a hash_map<const char*> compared by pointer (the _Hash lower_bound 10005CD0 compares the key
            // pointers, the hash 10005150 is FNV over the text), so every declaration is kept, a repeated name in the same bucket ordered by
            // the address of the name; DataStructure::addField 1000D4E0 (std::map insert) then keeps the first of them in the object.
            // INFERRED: the earlier declaration has the lower address (heap order), so the first declaration of a name wins.
            out.push_back(std::move(field));
            return;
        }
        // the original prints these two lines on cout for every field but an empty one
        if(!original.empty())
            warnings.push_back("The line below will be ignored. Probably the variable type is not defined. line : \""+original+";\" (type "+type_name+")");
    };
    // DataObjectTypesTable::parse 10008E80: commands end at `;` (getNextCommand); a command without `=` is skipped; the type name is the text
    // before the first `=` (removeSpaces), copied with strcpy_s into char[100]; an existing type (getObjectType 10005C10, strcmp) gets the new
    // fields, otherwise the type is created. DataObjectType::parse 10008D00 always succeeds, so the type exists even without `{`; its fields
    // are the text after the first `{` up to the first `}` (getToDelimiter, no nesting, no quoting), split at every `;`. Nothing is rejected.
    char* command=skip_spaces(buffer.data());
    while(command) {
        char* next=get_next_command(command,';');
        if(char* body=get_to_delimiter(command,'=')) {
            body=skip_spaces(body);
            const char* name=remove_spaces(command);
            // strcpy_s with a name of 100 characters or more calls the invalid parameter handler, which ends the process
            if(std::strlen(name)>=100) throw std::invalid_argument("DataPool type name of 100 or more characters (the original's strcpy_s into char[100] ends the process)");
            const std::string type(name);
            const bool existing=pending.contains(type);
            if(!existing) identities.emplace(type,std::make_shared<const int>(0));
            std::vector<FieldDeclaration> declared;  // the type is not in m_sDataNames until the body is parsed (addType after DataObjectType::parse)
            if(char* fields=get_to_delimiter(body,'{')) {
                get_to_delimiter(fields,'}');
                for(char* field=fields;field;) {
                    char* after=get_to_delimiter(field,';');
                    parse_field(field,type,declared);
                    field=skip_spaces(after);
                }
            }
            auto& table=pending[type];
            for(auto& field:declared) table.emplace(field.name,std::move(field));
        }
        command=skip_spaces(next);
    }
    types_=std::move(pending);identities_=std::move(identities);diagnostics_=std::move(warnings);
}
std::unique_ptr<Object> Schemas::create(std::string_view type,std::string name) const {
    std::vector<std::string> chain;
    auto object=create(type,std::move(name),chain);
    if(object) bind(*object);
    return object;
}
void Schemas::bind(Structure& pool) const {
    auto schema=std::make_shared<Schemas>(*this);
    pool.set_factory([schema](std::string_view type,std::string name)->std::unique_ptr<Field> {
        if(type.starts_with("DataHashTable:")) {
            std::string object_type(type.substr(14));
            if(!schema->types().contains(object_type)) return nullptr;
            return std::make_unique<HashTable>(std::move(name),object_type,
                [schema,object_type](std::string item){return schema->create(object_type,std::move(item));});
        }
        const auto bracket=type.find('[');
        if(bracket==type.npos) return schema->create(type,std::move(name));
        if(type.back()!=']') throw std::invalid_argument("invalid DataPool array type");
        const auto number=type.substr(bracket+1,type.size()-bracket-2);
        int count=0;
        auto [end,error]=std::from_chars(number.data(),number.data()+number.size(),count);
        if(error!=std::errc{} || end!=number.data()+number.size() || count<0)
            throw std::invalid_argument("invalid DataPool typed array count");
        std::string object_type(type.substr(0,bracket));
        if(!schema->types().contains(object_type)) return nullptr;
        auto array=std::make_unique<ObjectArray>(std::move(name),object_type,
            [schema,object_type](std::string item){return schema->create(object_type,std::move(item));});
        array->set_size(count);return array;
    });
}
std::unique_ptr<Object> Schemas::create(std::string_view type,std::string name,std::vector<std::string>& chain) const {
    const auto definition=types_.find(type);
    if(definition==types_.end()) return nullptr;
    if(std::find(chain.begin(),chain.end(),type)!=chain.end()) throw std::invalid_argument("recursive DataPool schema");
    chain.emplace_back(type);
    auto object=std::make_unique<Object>(std::move(name),std::string(type),identities_.at(std::string(type)));
    for(const auto& [key,field]:definition->second) {
        if(!field.initial.empty()) throw std::invalid_argument("DataPool default-value command execution not implemented");
        if(field.type=="string") {
            auto value=std::make_unique<Value>(key);value->set_size(field.count);object->add(std::move(value));
        } else {
            if(field.count==1) {
                auto child=create(field.type,key,chain);
                if(child) object->add(std::move(child));
            } else {
                // Own the schema snapshot: arrays may grow after the loader dies.
                auto schema=std::make_shared<Schemas>(*this);
                auto array=std::make_unique<ObjectArray>(key,field.type,
                    [schema,type=field.type,ancestors=chain](std::string name) {
                        auto path=ancestors;
                        return schema->create(type,std::move(name),path);
                    });
                array->set_size(field.count);object->add(std::move(array));
            }
        }
    }
    chain.pop_back();return object;
}
}
