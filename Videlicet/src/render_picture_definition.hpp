#pragma once
#include "render_context.hpp"
#include "videlicet/picture_geometry.hpp"
#include "videlicet/texture.hpp"
#include "videlicet/picture_compressed_data.hpp"
#include "videlicet/texture_format.hpp"
#include <GL/glu.h>
#include <algorithm>
#include <limits>

namespace videlicet::render::detail {
inline bool define_saved_picture(const runtime::PictureGeometry& picture,GLint format,
    bool is_db,const runtime::PictureCompressedData* saved) {
    if(picture.requested_optimization!=1 || !is_db || !saved || !runtime::is_compressed_image(format)) return false;
    const auto id=runtime::compressed_image_id(format),size=saved->size(id);
    if(!size) return false;
    if(!saved->has_valid_extent(id) || size>std::uint32_t(std::numeric_limits<GLsizei>::max()))
        throw std::runtime_error("invalid saved compressed picture extent");
    using Upload=void(APIENTRY*)(GLenum,GLint,GLenum,GLsizei,GLsizei,GLint,GLsizei,const void*);
    // InitSGIX resolves this core name into DAT_05348660.
    const auto proc=wglGetProcAddress("glCompressedTexImage2D");
    const auto value=reinterpret_cast<std::intptr_t>(proc);
    if(!proc || value==1 || value==2 || value==3 || value==-1)
        throw std::runtime_error("saved compressed picture upload unavailable");
    const auto allocated=picture.allocation_size();
    reinterpret_cast<Upload>(proc)(GL_TEXTURE_2D,0,format,allocated[0],allocated[1],0,
                                   static_cast<GLsizei>(size),saved->data(id));
    return true;
}
// 670160: new ordinary 2D, nonmipmapped allocation only.
// Caller binds the texture and supplies valid storage for the selected extent.
// Null-data uncompressed, video/device, mipmap and existing-allocation paths
// require separate recovered dispatch; they are not inferred here.
inline void define_still_picture_2d(const runtime::PictureGeometry& picture,
                                    int quality, GLint internal_format, GLenum input_format,
                                    const void* original, const void* texture,
                                    bool is_db=false,const runtime::PictureCompressedData* saved=nullptr) {
    if(quality==3 || quality==4)
        throw std::invalid_argument("still-picture definition requires nonmipmapped quality");
    const auto size=picture.definition_size(quality);
    const auto allocation=picture.allocation_size();
    const auto data=picture.definition_source(quality)==runtime::PictureGeometry::Source::original?original:texture;
    if(size[0]<=0 || size[1]<=0 || allocation[0]<=0 || allocation[1]<=0)
        throw std::invalid_argument("invalid picture definition dimensions");
    if(picture.requested_optimization==1 || quality==6) {
        glPixelStorei(GL_PACK_ALIGNMENT,1);
        glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    }
    if(define_saved_picture(picture,internal_format,is_db,saved)) return;
    if(!data) throw std::invalid_argument("null picture source requires separate definition dispatch");
    if(picture.requested_optimization==1) {
        glTexImage2D(GL_TEXTURE_2D,0,internal_format,allocation[0],allocation[1],0,input_format,GL_UNSIGNED_BYTE,nullptr);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,size[0],size[1],input_format,GL_UNSIGNED_BYTE,data);
    } else {
        glTexImage2D(GL_TEXTURE_2D,0,internal_format,size[0],size[1],0,input_format,GL_UNSIGNED_BYTE,data);
    }
}
// 66EF50: ordinary quality-3/4 path. Caller supplies packed rows
// and valid buffers. Provider and accounted-update dispatch remain
// separate. Local vectors replace the original two reusable scratch buffers.
inline void define_still_picture_mipmaps(const runtime::PictureGeometry& picture,
    int quality,GLint internal_format,GLenum input_format,const void* original,
    const void* texture,bool capability14,bool is_db=false,
    const runtime::PictureCompressedData* saved=nullptr) {
    if(quality!=3 && quality!=4) throw std::invalid_argument("mipmap definition requires quality 3 or 4");
    const unsigned channels=input_format==GL_RGBA?4:input_format==GL_RGB?3:
        input_format==GL_LUMINANCE_ALPHA?2:input_format==GL_ALPHA || input_format==GL_LUMINANCE?1:0;
    if(!channels) throw std::invalid_argument("unsupported mipmap source format");
    if(capability14) glTexParameteri(GL_TEXTURE_2D,0x8191,GL_TRUE);
    try {
        // Source selection for these qualities is identical to quality 2.
        define_still_picture_2d(picture,2,internal_format,input_format,original,texture,is_db,saved);
    } catch(...) {
        if(capability14) glTexParameteri(GL_TEXTURE_2D,0x8191,GL_FALSE);
        throw;
    }
    if(capability14) {glTexParameteri(GL_TEXTURE_2D,0x8191,GL_FALSE);return;}
    auto size=picture.definition_size(quality),allocated=picture.allocation_size();
    const auto* input=static_cast<const std::uint8_t*>(picture.definition_source(quality)==runtime::PictureGeometry::Source::original?original:texture);
    if(!input) throw std::invalid_argument("manual picture mipmaps require ordinary pixels");
    std::vector<std::uint8_t> previous;
    unsigned level=0;
    do {
        const auto next=runtime::PictureGeometry::Size{std::max(1,size[0]/2),std::max(1,size[1]/2)};
        allocated={std::max(1,allocated[0]/2),std::max(1,allocated[1]/2)};
        std::vector<std::uint8_t> pixels;
        if(picture.requested_optimization==1) {
            pixels.resize(std::size_t(next[0])*next[1]*channels);
            if(gluScaleImage(input_format,size[0],size[1],GL_UNSIGNED_BYTE,input,next[0],next[1],GL_UNSIGNED_BYTE,pixels.data()))
                throw std::runtime_error("GLU picture mipmap scaling failed");
            glTexImage2D(GL_TEXTURE_2D,++level,internal_format,allocated[0],allocated[1],0,input_format,GL_UNSIGNED_BYTE,nullptr);
            glTexSubImage2D(GL_TEXTURE_2D,level,0,0,next[0],next[1],input_format,GL_UNSIGNED_BYTE,pixels.data());
        } else {
            pixels=texture_half(size[0],size[1],input_format,{input,std::size_t(size[0])*size[1]*channels});
            glTexImage2D(GL_TEXTURE_2D,++level,internal_format,next[0],next[1],0,input_format,GL_UNSIGNED_BYTE,pixels.data());
        }
        previous=std::move(pixels);input=previous.data();size=next;
    } while(allocated[0]!=1 || allocated[1]!=1);
}
}
