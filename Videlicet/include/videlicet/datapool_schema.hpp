#pragma once
#include "videlicet/datapool.hpp"
#include <filesystem>

namespace videlicet::datapool {
struct FieldDeclaration {
    std::string type,name,initial;
    int count=1;
};
class Object : public Structure {
public:
    Object(std::string name,std::string type,std::shared_ptr<const int> identity=std::make_shared<const int>(0))
        :Structure(std::move(name)),type_(std::move(type)),identity_(std::move(identity)) {}
    const std::string& type_name() const {return type_;}
    void register_value_handler(std::string_view path,const std::shared_ptr<Handler>& handler) override;
    void unregister_value_handler(const std::shared_ptr<Handler>& handler) override;
    bool copy_from(Field& source,int source_first=0,int target_first=0,int count=-1) override;
private:
    std::string type_;
    std::shared_ptr<const int> identity_;
};
// DataObject::readConfigFilesDir 1000AD10: FindFirstFileA("<dir>\\*.dp"), so the extension is matched without case
bool is_type_file(const std::filesystem::path& file);
class Schemas {
public:
    // One .dp file's text (DataObject::readTypesTable / DataObjectTypesTable::parse): definitions extend existing types; nothing is rejected
    // but a type name of 100 or more characters (throws); ignored field lines are in diagnostics().
    void load(std::string_view text);
    const auto& types() const {return types_;}
    const auto& diagnostics() const {return diagnostics_;}
    std::unique_ptr<Object> create(std::string_view type,std::string name) const;
    void bind(Structure& pool) const;
private:
    std::unique_ptr<Object> create(std::string_view type,std::string name,
                                    std::vector<std::string>& chain) const;
    std::map<std::string,std::map<std::string,FieldDeclaration>,std::less<>> types_;
    std::map<std::string,std::shared_ptr<const int>,std::less<>> identities_;
    std::vector<std::string> diagnostics_;
};
}
