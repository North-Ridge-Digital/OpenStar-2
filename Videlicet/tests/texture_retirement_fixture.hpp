#pragma once
#include "videlicet/texture_manager_slots.hpp"
#include "videlicet/texture_memory.hpp"
#include "../src/render_image_textures.hpp"
#include "../src/render_picture_definition.hpp"
#include "videlicet/still_picture.hpp"
#include "videlicet/still_texture.hpp"
#include "videlicet/texture_format.hpp"
#include "videlicet/image_pool.hpp"
#include "videlicet/image_clip_display.hpp"
#include "videlicet/image_clip_field.hpp"
#include "videlicet/image_clip_storage.hpp"
#include "videlicet/image_clip_loader.hpp"

inline void test_texture_retirement() {
    using namespace videlicet;
    const auto check=[](bool value,const char* message) {if(!value) throw std::runtime_error(message);};
    {
        render::detail::Context context{8,8};
        render::detail::ImageTextures textures;
        runtime::ImagePool pool(std::make_shared<runtime::ObjectRegistry>(),
            {{},[&](runtime::StillPicture& picture){textures.retire(picture.texture_handles());},{},{}});
        auto image=pool.create_api_image(2,2,GL_RGBA);
        std::array<unsigned char,16> pixels{};pixels.fill(193);
        const auto name=textures.create(image->texture_handles(),{2,2,GL_RGBA,0,2},[&](GLuint id){
            glBindTexture(GL_TEXTURE_2D,id);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,2,2,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        });
        runtime::PictureReference lease(image);
        const auto bytes=textures.allocated_bytes();
        check(bytes>0 && glIsTexture(name),"pooled texture was not allocated");
        const auto definitions=textures.definitions();
        const auto owner_change=image->change_state().value();
        std::array<unsigned char,4> patch{12,34,56,78};
        check(textures.subtexload(name,2,2,0,1,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,patch.data(),false),
              "ordinary subtexture update rejected");
        std::copy(patch.begin(),patch.end(),pixels.begin()+4);
        std::array<unsigned char,16> updated{};
        glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,updated.data());
        check(updated==pixels && textures.definitions()==definitions && textures.allocated_bytes()==bytes,
              "subtexture update redefined allocation or damaged neighboring pixels");
        check(!textures.subtexload(name,2,2,0,0,0,3,1,GL_RGBA,GL_UNSIGNED_BYTE,nullptr,false) &&
              !textures.subtexload(0,2,2,0,0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,nullptr,false),
              "subtexture gate accepted oversized or unresolved target");
        // Explicit mip updates leave the base image untouched.
        glTexImage2D(GL_TEXTURE_2D,1,GL_RGBA,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,patch.data());
        std::array<unsigned char,4> mip_patch{91,92,93,94},mip_read{};
        check(textures.subtexload(name,2,2,1,0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,mip_patch.data(),false),
              "mip subtexture update rejected");
        glGetTexImage(GL_TEXTURE_2D,1,GL_RGBA,GL_UNSIGNED_BYTE,mip_read.data());
        glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,updated.data());
        check(mip_read==mip_patch && updated==pixels,"mip update altered base image");
        // A negative level aliases level zero even without automatic mip capability.
        check(textures.subtexload(name,2,2,-7,0,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,patch.data(),false),
              "negative subtexture level rejected");
        std::copy(patch.begin(),patch.end(),pixels.begin()+8);
        glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,updated.data());
        check(updated==pixels && glGetError()==GL_NO_ERROR,"negative level did not update level zero");
        if(context.picture_capability14) {
            pixels.fill(117);
            check(textures.subtexload(name,2,2,-1,0,0,2,2,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data(),true),
                  "automatic mip update rejected");
            glGetTexImage(GL_TEXTURE_2D,1,GL_RGBA,GL_UNSIGNED_BYTE,mip_read.data());
            GLint generate=-1;glGetTexParameteriv(GL_TEXTURE_2D,0x8191,&generate);
            check(mip_read==std::array<unsigned char,4>{117,117,117,117} && generate==0,
                  "automatic mip update did not regenerate mip or clear generation flag");
        }
        // Native success means dispatched: GL, not the SDK gate, rejects an
        // offset extending beyond the image. The adapter must not consume it.
        check(textures.subtexload(name,2,2,0,2,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,patch.data(),false) &&
              glGetError()==GL_INVALID_VALUE,"subtexture adapter changed native GL-error contract");
        check(image->change_state().value()==owner_change && textures.definitions()==definitions && textures.allocated_bytes()==bytes,
              "GPU-only update changed owner or allocation lifecycle");
        {
            using namespace runtime::image_clip;
            // Candidate import -> owned compact key table -> field lookup ->
            // display -> existing GPU slot. Missing input must not leave a hole.
            for(int mode:{0,1}) {
                const std::array<std::filesystem::path,3> paths{"one.tif","missing.tif","two.tif"};
                std::vector<std::filesystem::path> resources;
                CandidateLoadHooks hooks{[](const auto& p){return p!="missing.tif";},
                    [](const auto&){return true;},[&](const auto& p){resources.push_back(p);}};
                const auto prepared=load_ordinary_candidates(paths,{mode},[](const auto& p){
                    ImportedFrame result;result.pixels.set_format(GL_RGBA);result.pixels.set_size(2,2);
                    result.pixels.write(std::vector<std::uint8_t>(16,p=="one.tif"?37:73));return result;
                },hooks);
                check(resources.size()==2 && prepared.count()==2,"candidate loader lost resources or frames");
                LoadedFieldState field;field.ready=true;field.count=static_cast<int>(prepared.count());
                int selected=0,uploads=0;
                LoadedFieldCallbacks callbacks;
                callbacks.redraw=[]{};callbacks.select=[&]{return selected;};
                callbacks.lookup=[&](int key){return prepared.lookup(key);};
                callbacks.display=[&](int index){
                    display_loaded_mips(prepared.layout(),prepared.frame(index),field.display_slot,true,false,field.blend,
                        [&](unsigned,int level,int w,int h,unsigned format,auto data){
                            check(textures.subtexload(name,2,2,level,0,0,w,h,format,GL_UNSIGNED_BYTE,data.data(),false),
                                "prepared candidate GPU upload failed");++uploads;
                        });
                };
                for(unsigned retrace=0;retrace<4;++retrace) {
                    selected=retrace%2;advance_loaded_field(field,retrace,false,3,false,callbacks);
                    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,updated.data());
                    pixels.fill(selected?73:37);
                    check(updated==pixels,"candidate lookup selected wrong GPU pixels");
                }
                selected=2;advance_loaded_field(field,4,false,3,false,callbacks);
                check(uploads==4 && textures.definitions()==definitions && textures.allocated_bytes()==bytes &&
                    image->change_state().value()==owner_change,"candidate playback changed allocation or uploaded missing key");
            }
        }
        {
            using namespace runtime::image_clip;
            LoadedFieldState field;field.ready=true;field.count=2;
            std::array<std::array<std::uint8_t,20>,2> frames;
            frames[0].fill(41);frames[1].fill(82);
            std::array<MipChainView,2> chains;
            for(unsigned i=0;i<2;++i)chains[i]={std::span(frames[i]).first(16),std::span(frames[i]).subspan(16)};
            const auto loaded=ContiguousFrames::pack(2,2,GL_RGBA,chains);
            const auto array_loaded=ArrayFrames::pack(2,2,GL_RGBA,chains);
            frames[0].fill(0);frames[1].fill(0); // Packed playback owns independent bytes.
            int selected=0,uploads=0;bool array_mode=false;
            LoadedFieldCallbacks callbacks;
            callbacks.redraw=[]{};
            callbacks.select=[&]{return selected;};
            callbacks.lookup=[](int index){return index;};
            callbacks.display=[&](int index) {
                display_loaded_mips(loaded.layout(),array_mode?array_loaded.frame(index):loaded.frame(index),field.display_slot,true,false,field.blend,
                    [&](unsigned slot,int level,int w,int h,unsigned format,auto data) {
                        check(slot==0,"loaded display selected wrong texture slot");
                        check(textures.subtexload(name,2,2,level,0,0,w,h,format,GL_UNSIGNED_BYTE,data.data(),false),
                              "loaded display GPU upload rejected");
                        ++uploads;
                    });
            };
            for(unsigned retrace=0;retrace<8;++retrace) {
                array_mode=retrace>=4;
                selected=retrace%2;
                advance_loaded_field(field,retrace,false,1,false,callbacks);
                glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,updated.data());
                glGetTexImage(GL_TEXTURE_2D,1,GL_RGBA,GL_UNSIGNED_BYTE,mip_read.data());
                pixels.fill(selected?82:41);
                check(updated==pixels && mip_read[0]==pixels[0] && mip_read[3]==pixels[0],
                      "loaded-field display did not publish selected base/mip pixels");
            }
            advance_loaded_field(field,8,false,1,false,callbacks);
            check(uploads==16 && textures.definitions()==definitions && image->change_state().value()==owner_change,
                  "loaded playback redefined owner or uploaded unchanged frame");
        }
        const auto dc=wglGetCurrentDC();const auto rc=wglGetCurrentContext();
        check(bool(wglMakeCurrent(nullptr,nullptr)),"cannot release fixture context");
        lease.reset(); // Must perform no GL operation without a current context.
        bool rejected=false;try{textures.sweep();}catch(const std::exception&){rejected=true;}
        check(bool(wglMakeCurrent(dc,rc)),"cannot restore fixture context");
        pool.rethrow_pending_error();
        check(rejected && image->closed() && textures.used_bytes()==0 && textures.allocated_bytes()==bytes,
              "pooled retirement deleted early or permitted contextless sweep");
        check(glIsTexture(name),"retirement physically deleted texture");
        glBindTexture(GL_TEXTURE_2D,name);std::array<unsigned char,16> readback{};
        glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,readback.data());
        check(readback==pixels,"retired texture contents changed before deletion");
        textures.sweep();
        check(!glIsTexture(name) && textures.allocated_bytes()==0 && glGetError()==GL_NO_ERROR,
              "pooled texture sweep did not delete the GL object");
    }
    // Give the slot-based manager a namespace independent of other fixtures.
    // No shared namespace: this fixture owns every texture in the child RC.
    struct TextureContext {
        render::detail::Context parent{8,8};
        HDC dc=wglGetCurrentDC();HGLRC saved=wglGetCurrentContext(),rc=nullptr;
        TextureContext() {
            rc=wglCreateContext(dc);
            if(!rc || !wglMakeCurrent(dc,rc)) {
                if(rc) wglDeleteContext(rc);
                throw std::runtime_error("isolated texture context creation failed");
            }
        }
        ~TextureContext() {wglMakeCurrent(dc,saved);wglDeleteContext(rc);}
    } context;
    {
        // The isolated legacy child RC above has no driver FBO. Give this
        // draw/readback check its own offscreen target, never the window buffer.
        render::detail::Context picture_context{8,8};
        check(picture_context.picture_capability3,"original capability 3 was inferred from diagnostic backend");
        if(picture_context.picture_capability10) {
            using ReadCompressed=void(APIENTRY*)(GLenum,GLint,void*);
            const auto read=reinterpret_cast<ReadCompressed>(wglGetProcAddress("glGetCompressedTexImage"));
            check(read!=nullptr,"compressed readback unavailable");
            for(unsigned mode:{1u,3u}) {
                const unsigned stride=mode==1?8:16;
                std::vector<std::uint8_t> blocks(4*stride,0);
                for(unsigned i=0;i<4;++i) {
                    const auto offset=i*stride+(mode==1?0:8);
                    blocks[offset+1]=0xf8; // RGB565 red endpoint, all selectors zero.
                    if(mode==3) blocks[i*stride]=blocks[i*stride+1]=255;
                }
                runtime::PictureLoadPolicy policy;
                policy.saved_compressed.load_id(mode);
                policy.saved_compressed.load_size(static_cast<std::uint32_t>(blocks.size()));
                policy.saved_compressed.load_bytes(blocks);
                runtime::StillPicture owner(false);owner.apply_load_policy(policy);owner.set_is_db(true);
                owner.original().set_size(8,8);owner.original().set_format(GL_RGBA);
                std::vector<std::uint8_t> blue(8*8*4,0);
                for(unsigned i=0;i<64;++i) blue[i*4+2]=blue[i*4+3]=255;
                owner.original().write(blue);owner.rebuild_texture();
                owner.select_optimization(picture_context.picture_capability11);
                const auto format=runtime::texture_internal_format(GL_RGBA,mode,0,true);
                GLuint name=0;glGenTextures(1,&name);glBindTexture(GL_TEXTURE_2D,name);
                for(int branch=0;branch<3;++branch) {
                    if(branch==2 && !picture_context.picture_capability14) continue;
                    if(branch==0) render::detail::define_still_picture_2d(owner.geometry(),2,format,GL_RGBA,nullptr,nullptr,
                        owner.is_db(),&owner.saved_compressed());
                    else render::detail::define_still_picture_mipmaps(owner.geometry(),3,format,GL_RGBA,blue.data(),blue.data(),
                        branch==2,owner.is_db(),&owner.saved_compressed());
                    GLint size=0;glGetTexLevelParameteriv(GL_TEXTURE_2D,0,0x86a0,&size);
                    check(size==int(blocks.size()),"saved compressed byte count changed");
                    std::vector<std::uint8_t> result(size);read(GL_TEXTURE_2D,0,result.data());
                    check(result==blocks && glGetError()==GL_NO_ERROR,"saved level zero was recompressed or replaced");
                    if(branch==1) {
                        std::array<std::uint8_t,4*4*4> mip{};
                        glGetTexImage(GL_TEXTURE_2D,1,GL_RGBA,GL_UNSIGNED_BYTE,mip.data());
                        check(mip[2]>240 && mip[0]<10,"manual mipmaps did not use ordinary blue pixels");
                    }
                }
                owner.set_is_db(false);
                render::detail::define_still_picture_2d(owner.geometry(),2,format,GL_RGBA,blue.data(),blue.data(),
                    owner.is_db(),&owner.saved_compressed());
                std::array<std::uint8_t,8*8*4> fallback{};
                glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,fallback.data());
                check(fallback[2]>240 && fallback[0]<10,"memory picture incorrectly reused database compressed data");
                glDeleteTextures(1,&name);
                // Define_Texture retires the old ordinary handle and resets
                // Texhandle +38 before STANDARDPC: replacement is a NEW definition.
                owner.set_is_db(true);
                render::detail::ImageTextures replacements;
                const auto define=[&] {
                    return replacements.create(owner.texture_handles(),{8,8,GL_RGBA,0,3,mode,true},[&](GLuint current) {
                        glBindTexture(GL_TEXTURE_2D,current);
                        render::detail::define_still_picture_mipmaps(owner.geometry(),3,format,GL_RGBA,
                            blue.data(),blue.data(),false,owner.is_db(),&owner.saved_compressed());
                    });
                };
                const auto first=define();
                auto green=blocks;
                for(unsigned i=0;i<4;++i) {
                    const auto offset=i*stride+(mode==1?0:8);
                    green[offset]=0xe0;green[offset+1]=7;
                }
                policy.saved_compressed.load_bytes(green);owner.apply_load_policy(policy);
                owner.set_redefine(3,[]{});
                const auto second=define();
                check(first!=second && glIsTexture(first) && replacements.definitions()==2,
                      "compressed replacement overwrote/deleted the retired allocation early");
                std::vector<std::uint8_t> retained(blocks.size());
                glBindTexture(GL_TEXTURE_2D,first);read(GL_TEXTURE_2D,0,retained.data());
                check(retained==blocks,"compressed replacement mutated retired source blocks");
                glBindTexture(GL_TEXTURE_2D,second);read(GL_TEXTURE_2D,0,retained.data());
                check(retained==green,"compressed replacement reused stale saved blocks");
                std::array<std::uint8_t,4*4*4> replacement_mip{};
                glGetTexImage(GL_TEXTURE_2D,1,GL_RGBA,GL_UNSIGNED_BYTE,replacement_mip.data());
                check(replacement_mip[2]>240 && replacement_mip[0]<10 && glGetError()==GL_NO_ERROR,
                      "compressed replacement took accounted early-return branch and lost mipmaps");
            }
            render::detail::ImageTextures compressed;
            runtime::PictureGeometry p;p.original=p.texture={8,8};p.rebuild();
            std::array<unsigned char,8*8*4> pixels{};pixels.fill(77);
            for(unsigned i=3;i<pixels.size();i+=4) pixels[i]=255;
            unsigned expected_bytes=0;
            for(unsigned mode=1;mode<=3;++mode) {
                const auto format=runtime::texture_internal_format(GL_RGBA,mode,0,true);
                compressed.create({8,8,GL_RGBA,0,2,mode,true},[&](GLuint name) {
                    glBindTexture(GL_TEXTURE_2D,name);
                    render::detail::define_still_picture_2d(p,2,format,GL_RGBA,pixels.data(),pixels.data());
                });
                GLint internal=0,enabled=0,size=0;
                glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_INTERNAL_FORMAT,&internal);
                glGetTexLevelParameteriv(GL_TEXTURE_2D,0,0x86a1,&enabled);
                glGetTexLevelParameteriv(GL_TEXTURE_2D,0,0x86a0,&size);
                check(unsigned(internal)==format && enabled && size>0,"compressed definition did not select requested GPU format");
                expected_bytes+=unsigned(size);
                check(compressed.used_bytes()==expected_bytes && glGetError()==GL_NO_ERROR,"compressed manager size queries differ");
            }
        }
        runtime::PictureGeometry geometry;
        geometry.original={3,5};geometry.texture={2,2};
        geometry.select_optimization(false,false);
        std::array<unsigned char,3*5*3> original{};
        for(unsigned i=0;i<original.size();++i) original[i]=static_cast<unsigned char>(i+17);
        std::array<unsigned char,2*2*3> prepared{};prepared.fill(211);
        render::detail::ImageTextures images;
        const auto allocated=geometry.allocation_size();
        const auto name=images.create({unsigned(allocated[0]),unsigned(allocated[1]),GL_RGB,0,2},[&](GLuint name) {
            glBindTexture(GL_TEXTURE_2D,name);
            glPixelStorei(GL_PACK_ALIGNMENT,8);glPixelStorei(GL_UNPACK_ALIGNMENT,8);
            render::detail::define_still_picture_2d(geometry,2,GL_RGB,GL_RGB,original.data(),prepared.data());
        });
        glBindTexture(GL_TEXTURE_2D,name);
        GLint width=0,height=0,pack=0,unpack=0;
        glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&width);
        glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_HEIGHT,&height);
        glGetIntegerv(GL_PACK_ALIGNMENT,&pack);glGetIntegerv(GL_UNPACK_ALIGNMENT,&unpack);
        check(width==4 && height==8 && pack==1 && unpack==1,"padded definition dimensions/alignment differ");
        std::array<unsigned char,4*8*3> result{};
        glGetTexImage(GL_TEXTURE_2D,0,GL_RGB,GL_UNSIGNED_BYTE,result.data());
        for(unsigned y=0;y<5;++y) for(unsigned x=0;x<9;++x)
            check(result[y*12+x]==original[y*9+x],"padded upload stretched pixels or selected prepared data");
        // Padding is undefined. Assert only the original uploaded rectangle.
        glViewport(0,0,3,5);
        glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,1,0,1,-1,1);
        glMatrixMode(GL_MODELVIEW);glLoadIdentity();
        glDisable(GL_DITHER);glEnable(GL_TEXTURE_2D);
        glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_REPLACE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        scene::Container::TextureState mapping;mapping.type=2;
        glBegin(GL_QUADS);
        for(const auto xy:std::array<std::array<double,2>,4>{{{0,0},{1,0},{1,1},{0,1}}}) {
            const auto uv=surface::coordinates(mapping,xy[0],xy[1],0,0,5.0/3,0,geometry);
            glTexCoord2d(uv[0],uv[1]);glVertex2d(xy[0],xy[1]);
        }
        glEnd();
        std::array<unsigned char,45> drawn{};
        glReadPixels(0,0,3,5,GL_RGB,GL_UNSIGNED_BYTE,drawn.data());
        check(drawn==original,"padded coordinates sampled padding or shifted original pixels");
        glDisable(GL_TEXTURE_2D);
        // Requested optimization uses GLU scaling even with automatic mipmaps
        // disabled, and each level retains separate allocation/upload extents.
        render::detail::define_still_picture_mipmaps(geometry,3,GL_RGB,GL_RGB,original.data(),prepared.data(),false);
        for(int level=1;level<=3;++level) {
            glGetTexLevelParameteriv(GL_TEXTURE_2D,level,GL_TEXTURE_WIDTH,&width);
            glGetTexLevelParameteriv(GL_TEXTURE_2D,level,GL_TEXTURE_HEIGHT,&height);
            check(width==std::max(1,4>>level) && height==std::max(1,8>>level),"padded mip allocation extents differ");
        }
        std::array<unsigned char,6> expected{};
        check(gluScaleImage(GL_RGB,3,5,GL_UNSIGNED_BYTE,original.data(),1,2,GL_UNSIGNED_BYTE,expected.data())==0,"fixture GLU scale failed");
        std::array<unsigned char,24> mip{};
        glGetTexImage(GL_TEXTURE_2D,1,GL_RGB,GL_UNSIGNED_BYTE,mip.data());
        for(unsigned y=0;y<2;++y) for(unsigned c=0;c<3;++c)
            check(mip[y*6+c]==expected[y*3+c],"padded mip upload selected wrong source or resampler");
        geometry.select_optimization(false,true);
        render::detail::define_still_picture_2d(geometry,2,GL_RGB,GL_RGB,original.data(),prepared.data());
        std::array<unsigned char,12> small{};
        glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&width);
        glGetTexImage(GL_TEXTURE_2D,0,GL_RGB,GL_UNSIGNED_BYTE,small.data());
        check(width==2 && small==prepared,"unoptimized definition did not select prepared data");
        // Keep this separate override case legal on the diagnostic GL 1.1 backend.
        geometry.original={2,4};
        render::detail::define_still_picture_2d(geometry,6,GL_RGB,GL_RGB,original.data(),prepared.data());
        std::array<unsigned char,24> full{};
        glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&width);
        glGetTexImage(GL_TEXTURE_2D,0,GL_RGB,GL_UNSIGNED_BYTE,full.data());
        check(width==2 && std::equal(full.begin(),full.end(),original.begin()) && glGetError()==GL_NO_ERROR,"quality-six original override failed");
    }
    runtime::TextureManagerSlots manager;
    runtime::StillPicture picture_owner(false),peer_owner(false);
    auto& picture=picture_owner.texture_handles();auto& peer=peer_owner.texture_handles();
    std::vector<std::uint32_t> deleted;
    const auto destroy=[&](std::uint32_t handle) {
        const GLuint name=handle;glDeleteTextures(1,&name);deleted.push_back(handle);
    };
    const auto pixels=[](std::uint8_t value) {
        std::vector<std::uint8_t> bytes(8*8*4,value);
        for(std::size_t at=3;at<bytes.size();at+=4) bytes[at]=255;
        return bytes;
    };
    const auto define=[&](runtime::StillPicture& owner,std::uint8_t value) {
        return [&,value](std::uint32_t handle) {
            check(context.rc==wglGetCurrentContext(),"manager switched the active GL context");
            owner.original().set_size(8,8);owner.original().set_format(GL_RGBA);
            owner.original().write(pixels(value));owner.rebuild_texture();
            const auto bytes=owner.definition_data(2).pixels();
            glBindTexture(GL_TEXTURE_2D,handle);
            render::detail::define_still_picture_2d(owner.geometry(),2,GL_RGBA,GL_RGBA,bytes.data(),nullptr);
            check(glGetError()==GL_NO_ERROR,"retained texture allocation failed");
            return runtime::texture_memory({8,8,GL_RGBA,0,2});
        };
    };
    const auto read=[&](std::uint32_t handle) {
        std::vector<std::uint8_t> bytes(8*8*4);
        glBindTexture(GL_TEXTURE_2D,handle);glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,bytes.data());
        check(glGetError()==GL_NO_ERROR,"retained texture read failed");return bytes;
    };
    const auto first=manager.define(picture,10,define(picture_owner,40),destroy);
    check(first==1 && glIsTexture(first) && read(first)==pixels(40),"manager failed to retain initial GL texture");
    picture_owner.free_pixel_data();
    check(!picture_owner.original().has_data() && picture_owner.geometry().original==runtime::PictureGeometry::Size{8,8} &&
          picture.get_handle(10)==first && read(first)==pixels(40),"CPU picture release damaged live GPU resource");
    const auto replacement=manager.define(picture,10,define(picture_owner,80),destroy);
    check(replacement==2 && glIsTexture(first) && read(first)==pixels(40) && read(replacement)==pixels(80) &&
          deleted.empty() && manager.used_bytes()==32768 && manager.allocated_bytes()==65536,
          "replacement deleted/reused its old GPU allocation before a sweep");
    const auto reused=manager.define(peer,20,define(peer_owner,120),destroy);
    check(reused==first && deleted==std::vector<std::uint32_t>{first} && read(reused)==pixels(120) &&
          read(replacement)==pixels(80),"slot reuse lost live texture or preserved stale GPU pixels");
    manager.remove(reused);
    check(glIsTexture(reused) && manager.used_bytes()==32768 && manager.allocated_bytes()==65536,
          "retirement deleted GPU texture immediately");
    manager.delete_pending(destroy);
    check(!glIsTexture(reused) && glIsTexture(replacement) && manager.allocated_bytes()==32768,
          "deletion sweep removed live peer or retained retired allocation");
    manager.remove(replacement);manager.delete_pending(destroy);
    check(!glIsTexture(replacement) && !manager.deletion_pending() && manager.used_bytes()==0 &&
          manager.allocated_bytes()==0 && glGetError()==GL_NO_ERROR,"final texture sweep/accounting failed");
    GLuint foreign=0;glGenTextures(1,&foreign);glBindTexture(GL_TEXTURE_2D,foreign);
    GLuint managed=0,failed=0;
    {
        runtime::TextureBindingState state;
        unsigned calls=0;const auto dispatch=[&]{++calls;};
        for(unsigned unit=0;unit<8;++unit) {
            check(state.bind(unit,7,1,dispatch) && !state.bind(unit,7,1,dispatch),"binding cache is not per-unit/exact-pair");
            check(state.bind(unit,7,2,dispatch),"different nonzero mipmap argument was normalized");
            check(!state.bind(unit,0,0,dispatch) && !state.bind(unit,-1,0,dispatch) && state.record(unit).handle==7,
                  "nonpositive handle unbound cached texture");
        }
        check(calls==16,"binding dispatch count differs");
        state.defined();
        for(unsigned unit=0;unit<8;++unit)
            check(state.record(unit).handle==-1 && state.record(unit).mipmap_type==2,"definition reset mipmap cache");
        bool threw=false;
        try {state.bind(0,9,3,[&]{throw std::runtime_error("dispatch failure");});}
        catch(const std::runtime_error&) {threw=true;}
        check(threw && !state.bind(0,9,3,dispatch),"failed dispatch rolled back original cache update");
        state.reset();
        for(unsigned unit=0;unit<8;++unit)
            check(state.record(unit).handle==-1 && state.record(unit).mipmap_type==-1,"reset did not invalidate both binding arrays");
    }
    {
        render::detail::ImageTextures images;
        managed=images.create({8,8,GL_RGBA,0,2},[&](GLuint name) {
            glBindTexture(GL_TEXTURE_2D,name);const auto bytes=pixels(77);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,8,8,0,GL_RGBA,GL_UNSIGNED_BYTE,bytes.data());
        });
        check(managed!=foreign && glIsTexture(foreign) && read(managed)==pixels(77) &&
              images.definitions()==1 && images.used_bytes()==32768 && images.allocated_bytes()==32768,
              "scene image adapter collided with foreign texture names or bypassed accounting");
        unsigned filtered=0;
        const auto filters=[&]{++filtered;glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);};
        check(images.bind(managed,0,filters) && !images.bind(managed,0,filters) && filtered==1,
              "managed bind did not suppress duplicate filter dispatch");
        const auto second=images.create({8,8,GL_ALPHA,0,3},[&](GLuint name) {
            glBindTexture(GL_TEXTURE_2D,name);
            std::array<unsigned char,64> alpha{};
            glTexImage2D(GL_TEXTURE_2D,0,GL_ALPHA,8,8,0,GL_ALPHA,GL_UNSIGNED_BYTE,alpha.data());
        });
        check(images.definition_quality(managed)==2 && images.definition_quality(second)==3,
              "managed texture lost definition-time quality");
        for(int type:{0,1,2,-1,0}) {
            const auto apply=[&] {
                const auto sampling=render::texture_sampling(8,8,images.definition_quality(second),type,false,0,0);
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,sampling.min_filter);
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,sampling.mag_filter);
            };
            check(images.bind(second,type,apply) && !images.bind(second,type,apply),
                  "resolution-type binding cache lost exact argument or repeated filter update");
            GLint min=0,mag=0;
            glGetTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,&min);
            glGetTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,&mag);
            check(min==(type?GL_NEAREST_MIPMAP_LINEAR:GL_LINEAR_MIPMAP_LINEAR) && mag==GL_LINEAR,
                  "definition-quality/resolution-type filter dispatch differs");
        }
        check(images.bind(managed,0,filters),"new atlas definition failed to invalidate prior image binding");
        GLint current=0;glGetIntegerv(GL_TEXTURE_BINDING_2D,&current);
        check(GLuint(current)==managed,"managed image bind left atlas selected");
        check(images.bind(second,0,filters) && images.bind(managed,0,filters),"image/atlas interleave bypassed shared cache");
        const auto saved_binding=images.binding_state();
        glPushAttrib(GL_TEXTURE_BIT);
        check(images.bind(second,0,filters),"scoped atlas bind was suppressed");
        glPopAttrib();images.restore_binding_state(saved_binding);
        check(!images.bind(managed,0,filters),"texture attribute pop did not restore cache snapshot");
        glGetIntegerv(GL_TEXTURE_BINDING_2D,&current);
        check(GLuint(current)==managed && images.bind(second,0,filters),"post-scope atlas bind used stale cache");
        bool rejected=false;
        try {images.create({8,8,GL_RGBA,0,2},[&](GLuint name) {
            failed=name;glBindTexture(GL_TEXTURE_2D,name);throw std::runtime_error("fixture upload failure");
        });}catch(const std::runtime_error&) {rejected=true;}
        check(rejected && failed && !glIsTexture(failed) && glIsTexture(managed) && images.definitions()==2 &&
              images.used_bytes()==49152,"failed scene upload leaked or damaged successful accounting");
        check(images.bind(managed,0,filters),"failed upload recovery retained stale binding cache");
    }
    check(!glIsTexture(managed) && glIsTexture(foreign),"scene image teardown deleted foreign texture or retained owned texture");
    glDeleteTextures(1,&foreign);
    {
        runtime::TextureManagerSlots draw_manager;
        runtime::StillTexture texture;
        auto owner=std::make_shared<runtime::StillPicture>(false);
        owner->original().set_size(8,8);owner->original().set_format(GL_RGBA);
        owner->original().write(pixels(66));owner->rebuild_texture();owner->set_free_policy(false,true);
        texture.set_quality(2);texture.set_image(owner,true,[]{},[]{});
        unsigned definitions=0,matrices=0,binds=0;
        const auto upload=[&](runtime::StillPicture& picture) {
            ++definitions;
            draw_manager.define(picture.texture_handles(),11,[&](unsigned handle) {
                glBindTexture(GL_TEXTURE_2D,handle);
                const auto bytes=picture.definition_data(texture.quality()).pixels();
                render::detail::define_still_picture_2d(picture.geometry(),texture.quality(),GL_RGBA,GL_RGBA,bytes.data(),nullptr);
                return runtime::texture_memory({8,8,GL_RGBA,0,2});
            },destroy);
        };
        const auto calculate=[&](float scale,const auto& geometry) {
            ++matrices;scene::Container::TextureState mapping;mapping.type=2;
            const auto uv=surface::coordinates(mapping,0.25,0.75,0,0,1,0,geometry,scale);
            check(std::abs(uv[0]-0.25)<1e-6 && std::abs(uv[1]-0.75)<1e-6,"owner draw geometry differs");
        };
        const auto bind=[&](unsigned handle){++binds;glBindTexture(GL_TEXTURE_2D,handle);};
        texture.prepare_draw(11,1,upload,calculate,bind);
        const auto first_handle=owner->texture_handles().get_handle(11);
        check(read(first_handle)==pixels(66) && !owner->original().has_data(),"refresh sequence lost upload before CPU release");
        texture.prepare_draw(11,1,upload,calculate,bind);
        check(definitions==1 && matrices==1 && binds==2,"stable owner draw repeated definition/matrix work");
        owner->original().set_size(8,8);owner->original().write(pixels(88));
        owner->set_redefine(2,[]{});
        texture.prepare_draw(11,1,upload,calculate,bind);
        const auto second_handle=owner->texture_handles().get_handle(11);
        check(definitions==2 && matrices==2 && read(second_handle)==pixels(88) && read(first_handle)==pixels(66),
              "dirty owner draw failed to replace texture while retaining retired pixels");
        draw_manager.remove(second_handle);draw_manager.delete_pending(destroy);
        check(glGetError()==GL_NO_ERROR,"owner refresh GL sequence failed");
    }
}
