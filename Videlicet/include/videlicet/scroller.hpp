#pragma once
#include "videlicet/runtime.hpp"

#include <array>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// Scroller.evp 1.6 (Scroller.pdb symbols), docs/SCROLLER_EVIDENCE.md. The
// plugin's own geometry is empty on air; all visible content is copies of
// design containers that it creates, positions and retires in the live tree.
namespace videlicet::runtime::scroller {

// StaticSource 10001850/10001A70/10001E30: "(design (part,attribute,value) ...)".
// Cycles back to the beginning after the end, exactly like the original.
class StaticSource {
public:
    explicit StaticSource(std::string data):data_(std::move(data)) {}
    bool next_design(std::string& design);
    bool property(std::string& part,std::string& attribute,std::string& value);
    bool has_next_design() const {return pos_!=data_.size();}
    void reset() {}
private:
    std::string data_;
    std::size_t pos_=0;
    bool in_parameters_=false;
};

// Hooks for engine services the plugin reaches through the SDK.
struct Hooks {
    // CONTAINER::get_bounding_box (api 5EB0A0 -> calculate_bounding_box 58AB30):
    // lbb xyz, rtf xyz in the container's local space. nullopt = no bounds.
    std::function<std::optional<std::array<float,6>>(std::size_t container)> bounds;
    // sendToDP 100090B0: scene DataPool plugin dispatcher ("DATA"/"LINK"/"COPY").
    std::function<void(std::string_view token,std::string_view command)> send_to_dp;
    // FUNCTION::dispatcher 'FIEL' on a DataObject/DataStructure plugin.
    std::function<void(std::size_t plugin,const std::string& field)> bind_field;
    // EVEREST::send_command / vizutil::execute.
    std::function<void(const std::string& command)> execute;
    std::function<void(const std::string& message)> log;
    // vizutil::location of the local SCENE, e.g. "SCENE*domesticSD/Azul/AdCrawl/AdCrawl".
    std::string scene_location;
};

struct Element {
    std::string design;
    float front=0,back=0,bottom=0,top=0;
    std::optional<std::size_t> object;
    float min_spacing=0,padding=0;
    int duration=0;
    std::map<std::string,std::size_t> parts;
    std::vector<std::string> on_enter,on_inside,on_exit;
};

class Session;

// ScrollGroup: one "SrcGrp" container plus its insert-phase state machine.
class Group {
public:
    // scroll_direction: LEFT=1, RIGHT=-1, UP=-2, DOWN=2 (resetInsertPoint 10007EB0).
    int direction=1;
    bool vertical=false;
    int mode=0; // 0 scrolling, 1 flipping
    int state=6;
    int counter=0;
    bool ready=false,can_retire=false,try_insert=false,source_down=false;
    std::optional<std::size_t> group;
    std::deque<std::shared_ptr<Element>> onscreen,awaiting_on_inside;
    std::array<float,3> insert_point{};
    float x=0,y=0;
    std::shared_ptr<Element> next;
    int should_retire_limit=0;
};

class Session {
public:
    // PLUGIN_INIT_FUNCTION 10007BE0: constructs and runs init() at load.
    Session(Instance& instance,std::size_t container,Hooks hooks);
    void field();              // PLUGIN_EXEC_PER_FIELD, one engine field
    void action(int which);    // PLUGIN_EXEC_ACTION: 1 reinit, 2 clear, 3 softInit, 4 trigger
    std::size_t container() const {return container_;}
    const Group& current() const {return *current_;}
    const Group& other() const {return *other_;}
private:
    Instance& instance_;
    std::size_t container_;
    Hooks hooks_;
    std::unique_ptr<StaticSource> source_;
    std::multimap<std::string,std::shared_ptr<Element>> reuse_pool_;
    std::map<std::string,std::size_t> cache_;
    std::optional<std::size_t> cache_group_;
    bool check_for_trigger_=false;
    int frames_since_trigger_=0;
    std::unique_ptr<Group> current_,other_;
    std::vector<std::string> logged_;

    float number(const char* name,float fallback) const;
    std::string text(const char* name) const;
    void log(const std::string& message);
    void execute(const std::string& command);
    void init();
    void connect_to_source();
    void check_trigger();
    void exec_while_active();
    std::optional<std::size_t> lookup(const std::string& name);
    std::optional<std::size_t> global_search(const std::string& name) const;
    void preload_cache(std::size_t subtree,const std::string& prefix);
    void precreate(std::size_t design);
    std::shared_ptr<Element> create_element(Group& g,std::size_t design);
    void index_parts(std::size_t subtree,std::map<std::string,std::size_t>& parts);
    void set_position(std::size_t container,float x,float y,float z);
    void set_active(std::size_t container,bool active);

    void group_init(Group& g);
    void prepare_group(Group& g);
    void reset_insert_point(Group& g);
    void move_to(Group& g,int state);
    void tick(Group& g,bool try_insert);
    void scroll(Group& g,unsigned delta);
    void slide(Group& g,float delta);
    bool should_retire(const Group& g) const;
    void splice_in_after(Group& g,const Group& other);
    void clear(Group& g);
    void try_evict(Group& g);
    void try_insert_after_insert_point(Group& g);
    void try_flip(Group& g);
    bool insert_next_element(Group& g);
    void move_insert_point_forward(Group& g,float distance);
    void configure_element(Group& g,const std::shared_ptr<Element>& element);
    bool set_property(Group& g,std::optional<std::size_t> part,const std::string& attribute,std::string value);
    void set_dp_variable(std::size_t part,const std::string& value,bool link);
    void place_insert_point_after_last_element(Group& g);
    void check_for_on_inside(Group& g);
    void unclean_jump_to_ready(Group& g);
};

// Containers whose geometry plugin is Scroller, in index order.
std::vector<std::size_t> containers(const Instance& instance);
// Fields executed by a still at scene time t, matching the RFxSmoke preroll
// convention: floor(t * field rate) + 1.
std::uint64_t fields_at(double seconds,double field_rate);

} // namespace videlicet::runtime::scroller
