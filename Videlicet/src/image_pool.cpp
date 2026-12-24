#include "videlicet/image_pool.hpp"
#include <algorithm>
#include <cstring>
#include <exception>
#include <mutex>
#include <utility>
#ifdef __MINGW32__
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
namespace videlicet::runtime {
#ifdef __MINGW32__
// The deployed MinGW runtime retains an event per std::recursive_mutex.
// A pool is created per render pass. Keep recursive locking for cleanup ->
// close and save -> find, with explicit ownership of the native lock.
class PoolMutex {
    CRITICAL_SECTION section;
public:
    PoolMutex(){InitializeCriticalSection(&section);}
    ~PoolMutex(){DeleteCriticalSection(&section);}
    PoolMutex(const PoolMutex&)=delete;
    PoolMutex& operator=(const PoolMutex&)=delete;
    void lock(){EnterCriticalSection(&section);}
    void unlock() noexcept {LeaveCriticalSection(&section);}
};
#else
using PoolMutex=std::recursive_mutex;
#endif
class ImagePoolState final:public PicturePoolMembership,public std::enable_shared_from_this<ImagePoolState> {
public:
    ImagePoolState(std::shared_ptr<ObjectRegistry> registry,ImagePool::Hooks callbacks):objects(std::move(registry)),hooks(std::move(callbacks)) {
        if(!objects)throw std::invalid_argument("image pool needs an engine registry");
        entries.reserve(8);saved_changes.reserve(8);
        id=objects->insert(this);
    }
    ~ImagePoolState() {
        // Host-context GL teardown is separate. Retire remaining CPU identities
        // so diagnostic pins never leave dangling registry/parent pointers.
        for(auto& image:entries)image->retire_from_pool();
        objects->erase(id,this);
    }
    void mutation() const {if(in_callback)throw std::logic_error("reentrant image-pool mutation is not supported");}
    template<class F> void notify(F fn) {
        in_callback=true;try{fn();}catch(...){in_callback=false;throw;}in_callback=false;
    }
    int locate(const StillPicture* image) const {
        for(std::size_t i=0;i<entries.size();++i)if(entries[i].get()==image)return int(i);
        return -1;
    }
    std::shared_ptr<StillPicture> create(bool capability0) {
        std::lock_guard lock(mutex);mutation();
        auto image=std::make_shared<StillPicture>(capability0,objects);
        image->set_location("#"+std::to_string(image->system_number()));image->set_name(image->location());
        image->set_is_db(false);image->change_state().set_parent(&change);image->pool_=shared_from_this();
        const auto index=entries.size();if(saved_changes.size()<=index)saved_changes.resize(index+1);
        entries.push_back(image);which=int(index);saved_changes[index]=image->change_state().value();return image;
    }
    bool close(StillPicture* image,bool force,bool cleanup=false) {
        std::unique_lock lock(mutex);mutation();
        if(background && !force)return false;
        const auto index=locate(image);if(index<0)return false;
        if(image->texture_handles().record_count() && !hooks.retire_image)
            throw std::runtime_error("pool image has texture records but no texture-manager retirement hook");
        if(!image->is_db() && (cleanup || image->has_icon()) && hooks.command) {
            const auto message="ICON_DELETE IMAGE*"+image->location();notify([&]{hooks.command(message);});
        }
        auto retained=entries[index];
        if(std::size_t(index)+1<entries.size())entries[index]=std::move(entries.back());
        entries.pop_back();
        // Native element_close does not compact save_changed or change which.
        std::exception_ptr failure;
        try{if(hooks.remove_image_item)notify([&]{hooks.remove_image_item(*retained);});}catch(...){failure=std::current_exception();}
        // PICTURE::~PICTURE frees CPU storage before Remove_Texture dispatch,
        // while its global object ID still resolves during both callbacks.
        retained->release_destroyed_pixels();
        try{if(hooks.retire_image)notify([&]{hooks.retire_image(*retained);});}catch(...){if(!failure)failure=std::current_exception();}
        retained->retire_from_pool();
        lock.unlock();
        // Original memory notification occurs after destruction and unlock.
        if(!cleanup && hooks.memory_update)hooks.memory_update();
        if(failure)std::rethrow_exception(failure);
        return true;
    }
    bool cleanup() {
        std::unique_lock lock(mutex);mutation();
        if(background)return false;
        for(std::size_t index=0;index<entries.size();) {
            if(entries[index]->reference_count()==0)close(entries[index].get(),true,true);
            else ++index; // Revisit the swapped-in last element after removal.
        }
        // IMAGE invokes cleanUpTextureMemory 670080 here; that function is empty.
        lock.unlock();
        if(hooks.memory_update)hooks.memory_update();
        return true;
    }
    void last_reference(StillPicture& image) noexcept override {
        try {
            {std::lock_guard lock(mutex);if(!auto_free)return;}
            close(&image,false);
        }catch(...){std::lock_guard lock(mutex);if(!pending)pending=std::current_exception();}
    }
    std::shared_ptr<ObjectRegistry> objects;
    ImagePool::Hooks hooks;
    mutable PoolMutex mutex;
    std::vector<std::shared_ptr<StillPicture>> entries;
    std::vector<std::uint32_t> saved_changes;
    ObjectChange change;
    std::int32_t id=-1;int which=0;
    bool auto_free=true,background=false,in_callback=false;
    std::exception_ptr pending;
};
ImagePool::ImagePool(std::shared_ptr<ObjectRegistry> objects,Hooks hooks):state_(std::make_shared<ImagePoolState>(std::move(objects),std::move(hooks))) {}
const std::shared_ptr<ObjectRegistry>& ImagePool::objects() const {return state_->objects;}
std::int32_t ImagePool::system_number() const {return state_->id;}
std::shared_ptr<StillPicture> ImagePool::create(bool capability0){return state_->create(capability0);}
std::shared_ptr<StillPicture> ImagePool::create_api_image(unsigned width,unsigned height,unsigned format,bool capability0) {
    auto image=create(capability0);image->set_name("");image->set_free_policy(false,false);
    try{image->set_format(format,[]{});image->set_size(width,height,[]{});}catch(...){state_->close(image.get(),true);throw;}
    return image;
}
std::shared_ptr<StillPicture> ImagePool::find(std::int32_t id) const {
    if(id<=0)return {};
    std::lock_guard lock(state_->mutex);
    for(const auto& image:state_->entries)if(image->system_number()==id)return image;
    return {};
}
int ImagePool::has_location(std::string_view value) const {
    std::string location(value);std::lock_guard lock(state_->mutex);
    for(std::size_t i=0;i<state_->entries.size();++i)if(std::strcmp(state_->entries[i]->location().c_str(),location.c_str())==0)return int(i);
    return -1;
}
int ImagePool::has_location(const StillPicture* image) const {std::lock_guard lock(state_->mutex);return state_->locate(image);}
std::vector<std::int32_t> ImagePool::ids() const {
    std::lock_guard lock(state_->mutex);std::vector<std::int32_t> out;
    for(const auto& image:state_->entries)out.push_back(image->system_number());
    return out;
}
int ImagePool::which_element() const {std::lock_guard lock(state_->mutex);return state_->which;}
std::uint32_t ImagePool::saved_change(std::size_t index) const {std::lock_guard lock(state_->mutex);return state_->saved_changes.at(index);}
ObjectChange& ImagePool::change_state(){return state_->change;}
void ImagePool::set_auto_free(bool enabled){std::lock_guard lock(state_->mutex);state_->mutation();state_->auto_free=enabled;}
bool ImagePool::auto_free() const {std::lock_guard lock(state_->mutex);return state_->auto_free;}
void ImagePool::set_background_loading(bool active){std::lock_guard lock(state_->mutex);state_->mutation();state_->background=active;}
bool ImagePool::close(std::int32_t id,bool force){const auto image=find(id);return image && state_->close(image.get(),force);}
bool ImagePool::cleanup(bool){return state_->cleanup();}
std::string ImagePool::filename(std::string_view directory,std::string_view location) {
    return std::string(directory)+(location.starts_with('/')?"":"/")+std::string(location)+".peak";
}
bool ImagePool::save_to_database(std::int32_t id,std::string_view location,const SaveOperations& operations) {
    std::lock_guard lock(state_->mutex);state_->mutation();
    const auto image=find(id);if(!image)return false;
    // These callbacks are host I/O boundaries, not evidence of native exception recovery.
    if(!operations.create_directory || !operations.write_image || (!operations.on_air && !operations.save_icon))
        throw std::invalid_argument("incomplete image persistence operations");
    const auto path=filename(operations.directory,location);
    const auto slash=path.rfind('/');
    if(slash!=std::string::npos)state_->notify([&]{operations.create_directory(std::string_view(path).substr(0,slash));});
    if(!operations.on_air)state_->notify([&]{operations.save_icon(*image,location);});
    const auto bytes=image->save_file_bytes(operations.container_compression);
    state_->notify([&]{operations.write_image(path,bytes);});
    // Replace_all_copys_of_object is GEOM-only; no image clone reload here.
    return true;
}
bool ImagePool::save_api_image(std::int32_t id,std::optional<std::string_view> name,const SaveOperations& operations) {
    std::lock_guard lock(state_->mutex);state_->mutation();
    const auto image=find(id);if(!image)return false;
    if(name) {
        // Native const char* input terminates at NUL. Empty is supplied, not absent.
        const std::string supplied(name->substr(0,name->find('\0')));
        image->set_name(supplied);image->set_location(supplied);image->set_is_db(true);
        return save_to_database(id,supplied,operations);
    }
    return image->is_db() && save_to_database(id,image->location(),operations);
}
void ImagePool::rethrow_pending_error(){std::exception_ptr error;{std::lock_guard lock(state_->mutex);error=std::exchange(state_->pending,{});}if(error)std::rethrow_exception(error);}
}
