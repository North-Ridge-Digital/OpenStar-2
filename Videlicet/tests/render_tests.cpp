#include "../src/render_context.hpp"
#include "../src/render_frame.hpp"
// Legacy Windows pointer qualifiers collide with descriptive test variables.
#undef near
#undef far
#include "videlicet/render.hpp"
#include "videlicet/surface.hpp"
#include "videlicet/camera.hpp"
#include "videlicet/texture.hpp"
#include "../src/render_order.hpp"
#include <numbers>
#include <bit>
#include <limits>
#include <cmath>
#include <iostream>
#include <fstream>
#include <stdexcept>

using namespace videlicet;
#include "text_texture_fixture.hpp"
#include "mask_aa_fixture.hpp"
#include "expert_blend_fixture.hpp"
#include "multisample_fixture.hpp"
#include "key_rgb_fixture.hpp"
#include "key_output_fixture.hpp"
#include "key_combined_fixture.hpp"
#include "auto_key_fixture.hpp"
#include "texture_retirement_fixture.hpp"
#include "layer_clear_fixture.hpp"
#include "frame_clear_fixture.hpp"
#include "window_mask_fixture.hpp"
#include "soft_mask_fixture.hpp"
#include "autofollow_fixture.hpp"
#include "maxsize_fixture.hpp"
#include "textbg_fixture.hpp"
#include "geoimage_render_fixture.hpp"
#include "focus_camera_fixture.hpp"
#include "navscale_gate_fixture.hpp"
#include "created_image_render_fixture.hpp"
#include "texture_environment_fixture.hpp"
#include "sphere_map_fixture.hpp"
#include "program_output_fixture.hpp"
void check(bool value,const char* message) {if(!value) throw std::runtime_error(message);}
int main() {
    try {
        test_autofollow();
        test_maxsize();
        test_mute();
        test_textbg();
        test_geoimage_render();
        test_focus_camera_render();
        test_navscale_gate_render();
        test_created_image_render();
        test_created_image_texture_reuse();
        test_texture_environment();
        test_sphere_map_eye_space();
        test_program_output();
        test_window_mask();
        test_soft_mask();
        test_frame_clear_write_state();
        test_layer_clear();
        test_texture_retirement();
        test_text_material_textures();
        test_mask_antialiasing();
        test_expert_blending();
        test_multisample_rendering();
        test_key_rgb_controls();
        test_key_output_multipass();
        test_default_preshaped_alpha();
        test_key_output_combined();
        test_scene_auto_key_rendering();
        {
            scene::Scene scene;scene.containers.resize(1);scene.roots={0};
            auto& c=scene.containers[0];c.geometry_kind=4;c.geometry_active=true;c.plugin_names={"2DRibbon"};
            c.material_enabled=true;c.color=std::array<float,4>{1,0,0,1};
            c.geometry_parameters={{"nofControlPoints",2},{"nofPolygons",4},{"controlPointX_1",-100},
                {"controlPointX_2",100},{"controlPointW_1",60}};
            const auto visible=render::frame(runtime::Instance(scene),{},128,96);
            check(visible.drawn==1 && visible.skipped==0,"ribbon mesh not submitted");
            unsigned red=0;
            for(std::size_t i=0;i<visible.image.rgba.size();i+=4)
                red+=visible.image.rgba[i]>200 && visible.image.rgba[i+1]<20;
            check(red>20,"ribbon submitted without visible pixels");
            {
                // 577780's kind-4 tail: a plugin exporting PLUGIN_RENDER_OPENGL
                // (2DRibbon.evp does) is transparent, so a coplanar opaque
                // Rectangle authored AFTER it still draws first and the ribbon
                // wins the GL_LEQUAL tie at the center.
                auto pair=scene;pair.containers.resize(2);pair.roots={0,1};
                auto& rect=pair.containers[1];rect.geometry_kind=4;rect.geometry_active=true;
                rect.plugin_names={"Rectangle"};rect.material_enabled=true;rect.color=std::array<float,4>{0,0,1,1};
                render::FrameSelection no_aa;no_aa.line_antialias=false;
                const auto center=(std::size_t(48)*128+64)*4;
                auto order=render::frame(runtime::Instance(pair),{},128,96,0,no_aa);
                check(order.drawn==2 && order.image.rgba[center]>200 && order.image.rgba[center+2]<20,
                      "RENDER_OPENGL geometry plugin was not drawn in the transparent pass");
                pair.containers[0].plugin_names={"Rectangle"};pair.containers[0].color=std::array<float,4>{1,0,0,1};
                order=render::frame(runtime::Instance(pair),{},128,96,0,no_aa);
                check(order.image.rgba[center+2]>200 && order.image.rgba[center]<20,
                      "control: coplanar opaque plugins lost authored draw order");
            }
            c.expert.emplace();c.expert->outline=true;
            const auto edge=render::frame(runtime::Instance(scene),{},128,96);
            check(edge.drawn==1 && !edge.skipped && edge.image.rgba!=visible.image.rgba,
                  "ribbon outline remained filled");
            c.expert->wireframe=true;
            check(render::frame(runtime::Instance(scene),{},128,96).image.rgba==edge.image.rgba,
                  "ribbon wire overrode outline-only");
            c.geometry_parameters["render"]=0;
            check(render::frame(runtime::Instance(scene),{},128,96).image.rgba==edge.image.rgba,
                  "render-off removed ribbon outline");
            c.geometry_parameters["bumpOptions"]=1;
            const auto unsupported=render::frame(runtime::Instance(scene),{},32,32);
            check(unsupported.skipped==1 && unsupported.warnings[0].find("bumpOptions")!=std::string::npos,
                  "unsupported ribbon bumps were silently discarded");
        }
        {
            for(unsigned mode=1;mode<=10;++mode) {
                const auto size=render::dynamic_image_size(mode,mode,720,576,false,0);
                const auto expected=mode<=8?1u<<(mode+2):mode==10?2048u:720u;
                check(size && (*size)[0]==expected && (*size)[1]==(mode==9?576u:expected),
                      "dynamic image size mode differs");
            }
            check(render::dynamic_image_size(9,9,1920,1080,true,0)==std::array<unsigned,2>{1920,540},
                  "interlaced dynamic image height differs");
            check(render::dynamic_image_size(9,9,1920,1080,true,5)==std::array<unsigned,2>{1920,1080},
                  "render method 5 incorrectly halved dynamic height");
            check(render::dynamic_image_size(9,9,1920,1080,false,0)==std::array<unsigned,2>{1920,1080},
                  "progressive dynamic height was halved");
            check(render::dynamic_image_size(4,8,1920,1080,true,0)==std::array<unsigned,2>{64,1024},
                  "fixed dynamic sizes depended on video configuration");
            for(unsigned invalid:{0u,11u,0xffffffffu})
                check(!render::dynamic_image_size(invalid,4,720,576,false,0) &&
                      !render::dynamic_image_size(4,invalid,720,576,false,0),"unknown size mode changed existing dimensions");
            check(!render::dynamic_image_size(9,9,0,0,false,0),"zero video dimensions allocated an image");
        }
        {
            // Exercise the same framebuffer owner as frame(), on both CTest backends.
            render::detail::Context context(8,8);
            GLint bits=0;glGetIntegerv(GL_STENCIL_BITS,&bits);
            check(bits>=8,"framebuffer has no full-byte stencil storage");
            glViewport(0,0,8,8);
            glMatrixMode(GL_PROJECTION);glLoadIdentity();
            glMatrixMode(GL_MODELVIEW);glLoadIdentity();
            glClearColor(0,0,0,1);glClearStencil(0x80);glStencilMask(0xff);
            glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
            const auto quad=[] {glBegin(GL_QUADS);glVertex2f(-1,-1);glVertex2f(1,-1);
                glVertex2f(1,1);glVertex2f(-1,1);glEnd();};
            glEnable(GL_STENCIL_TEST);glStencilFunc(GL_ALWAYS,0xff,0xff);
            glStencilOp(GL_REPLACE,GL_REPLACE,GL_REPLACE);glStencilMask(5);
            glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
            glEnable(GL_SCISSOR_TEST);glScissor(0,0,4,8);quad();glDisable(GL_SCISSOR_TEST);
            std::array<unsigned char,64> stencil{};
            glReadPixels(0,0,8,8,GL_STENCIL_INDEX,GL_UNSIGNED_BYTE,stencil.data());
            for(unsigned y=0;y<8;++y) for(unsigned x=0;x<8;++x)
                check(stencil[y*8+x]==(x<4?0x85:0x80),"masked stencil write lost selected or preserved bits");
            glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
            glStencilOp(GL_KEEP,GL_KEEP,GL_KEEP);glStencilFunc(GL_EQUAL,0,5);
            glColor3f(1,0,0);quad();
            std::array<unsigned char,256> pixels{};
            glReadPixels(0,0,8,8,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
            for(unsigned y=0;y<8;++y) for(unsigned x=0;x<8;++x)
                check(pixels[(y*8+x)*4]==(x<4?0:255),"stencil zero-bit test did not exclude written region");
            glStencilMask(0xff);glClearStencil(0);glClear(GL_STENCIL_BUFFER_BIT);
            glReadPixels(0,0,8,8,GL_STENCIL_INDEX,GL_UNSIGNED_BYTE,stencil.data());
            for(auto value:stencil) check(value==0,"stencil clear retained previous bits");
            check(glGetError()==GL_NO_ERROR,"stencil framebuffer operations raised GL error");
        }
        {
            std::array<float,16> m{};m[1]=1;m[4]=-1;m[10]=m[15]=1;m[12]=10;
            render::detail::TreeBounds bounds;
            bounds.add({1,2,0},{3,4,0},m);
            check(bounds.any && bounds.low==render::detail::Point3{6,1,0} && bounds.high==render::detail::Point3{8,3,0},
                  "transformed tree box did not account for rotated corner extrema");
            m={};m[0]=-2;m[5]=m[10]=m[15]=1;
            render::detail::TreeBounds reflected;reflected.add({1,2,-1},{3,4,1},m);
            check(reflected.low==render::detail::Point3{-6,2,-1} && reflected.high==render::detail::Point3{-2,4,1},
                  "negative glyph scaling rejected or inverted tree extents");
        }
        {
            std::array<float,16> matrix{};matrix[0]=matrix[5]=matrix[10]=matrix[15]=1;
            using render::detail::project_bounds;using render::detail::Point3;
            auto bounds=project_bounds(matrix,{-0.5f,-0.25f,0},{0.5f,0.25f,0},100,80,false);
            check(bounds.visible && bounds.failed_corners==0 && bounds.low[0]==25 && bounds.high[0]==75 &&
                  bounds.low[1]==30 && bounds.high[1]==50,"flat projected box extents differ");
            check(bounds.low[2]==std::numeric_limits<float>::max() && bounds.high[2]==-std::numeric_limits<float>::max(),
                  "ordinary box projection must not populate expensive depth extents");
            bounds=project_bounds(matrix,{-0.5f,-0.25f,-0.5f},{0.5f,0.25f,0.5f},100,80,true);
            check(bounds.low[2]==0.25f && bounds.high[2]==0.75f,"expensive projected depth extents differ");
            check(project_bounds(matrix,{1,0,0},{2,1,0},100,80,false).visible,"viewport boundary must be inclusive");
            check(!project_bounds(matrix,{1.1f,0,0},{2,1,0},100,80,false).visible,"offscreen box accepted");
            check(project_bounds(matrix,{-1,-1,5},{1,1,8},100,80,true).visible,"box predicate incorrectly clipped by Z");
            const auto odd=render::detail::project_point(matrix,{1,1,0},101,81);
            check(odd && *odd==Point3{100,80,0.5f},"half viewport integer truncation lost");
            matrix[15]=0;matrix[11]=1; // W=Z, box straddles eye plane
            bounds=project_bounds(matrix,{-1,-1,-1},{1,1,1},100,80,true);
            check(bounds.visible && bounds.failed_corners==4 && bounds.low==Point3{} && bounds.high==Point3{},
                  "partially failed projection must remain visible with zero extents");
            bounds=project_bounds(matrix,{-1,-1,-2},{1,1,-1},100,80,true);
            check(!bounds.visible && bounds.failed_corners==8 && bounds.low[0]==std::numeric_limits<float>::max(),
                  "all failed corners must retain sentinel extents and reject visibility");
            bounds=project_bounds(matrix,{-1,-1,0},{1,1,0},100,80,true);
            check(!bounds.visible && bounds.failed_corners==4,"flat W-zero box used eight corners or projected successfully");
        }
        {
            std::array<float,16> projection{},model{};
            projection[0]=projection[5]=projection[10]=projection[15]=1;
            model=projection;model[14]=0.5f;
            check(render::detail::projected_origin_depth(projection,model)==0.75f,"projected origin depth differs");
            projection[15]=-1;
            check(!render::detail::projected_origin_depth(projection,model),"nonpositive clip W accepted");
            projection[15]=1;projection[14]=std::numeric_limits<float>::infinity();
            check(!render::detail::projected_origin_depth(projection,model),"nonfinite projected depth accepted");
        }
        {
            using render::detail::TransparentLists;
            TransparentLists lists;
            lists.add(0,0,0.2f);
            const auto priority=lists.push(0,0.8f,false);
            // Priority children retain authored order, regardless of depth.
            lists.add(priority,1,0.1f);lists.add(priority,2,0.9f);
            // A child's subtree can re-enable sorting without changing its
            // position among priority siblings.
            const auto subtree=lists.push(priority,0,true);
            lists.add(subtree,3,0.3f);lists.add(subtree,4,0.7f);
            lists.add(priority,5,0.95f);
            lists.add(0,6,0.5f);
            (void)lists.push(0,1.0f,false); // empty groups emit nothing
            check(lists.flatten()==std::vector<std::size_t>{1,2,4,3,5,6,0},
                  "transparent groups flattened or re-enabled sorting at wrong level");
            check(lists.flatten(1)==lists.flatten(),"legacy grouped sort mode differs");
            check(lists.flatten(0)==std::vector<std::size_t>{0,1,2,3,4,5,6},
                  "disabled depth sorting changed traversal order");
            bool rejected=false;try {(void)lists.flatten(0x20002);}catch(const std::invalid_argument&) {rejected=true;}
            check(rejected,"unsupported order-aware sort silently substituted depth sort");
            TransparentLists ties;
            const auto a=ties.push(0,0.1f,false),b=ties.push(0,0.1f,false),c=ties.push(0,0.2f,false);
            ties.add(a,10,0);ties.add(b,11,0);ties.add(c,12,0);
            check(ties.flatten()==std::vector<std::size_t>{12,11,10},"group nodes bypassed original three-item tie rule");
        }
        {
            using render::detail::DepthNode;using render::detail::depth_sort;
            std::vector<DepthNode> nodes{{0,1},{1,1},{2,2}};
            depth_sort(nodes,true);
            check(nodes[0].container==2 && nodes[1].container==1 && nodes[2].container==0,
                  "transparent three-node tie order differs from engine swap network");
            nodes={{0,2},{1,2},{2,1}};depth_sort(nodes,false);
            check(nodes[0].container==2 && nodes[1].container==1 && nodes[2].container==0,
                  "opaque three-node tie order differs");
            nodes={{0,3},{1,1},{2,4},{3,2},{4,5},{5,0},{6,6}};depth_sort(nodes,true);
            for(std::size_t i=1;i<nodes.size();++i) check(nodes[i-1].depth>=nodes[i].depth,"transparent merge order differs");
            depth_sort(nodes,false);
            for(std::size_t i=1;i<nodes.size();++i) check(nodes[i-1].depth<=nodes[i].depth,"opaque merge order differs");
            nodes={{0,1},{1,1},{2,1},{3,1}};depth_sort(nodes,true);
            for(std::size_t i=0;i<nodes.size();++i) check(nodes[i].container==i,"merge tie must take left node");
            nodes.clear();depth_sort(nodes,true);check(nodes.empty(),"empty sort changed size");
        }
        {
            const auto tile=surface::tile_sheet(4096,128,32,1,1);
            check(tile.width==100 && tile.height==100 && tile.map_x==155 && tile.map_y==0 && tile.map_scale_y==32,
                  "Temo strip tile size/mapping differs");
            const auto last=surface::tile_sheet(4096,128,32,1,999);
            check(last.tile==31 && last.map_x==-155,"Temo upper tile clamp differs");
            const auto grid=surface::tile_sheet(600,400,3,2,5);
            check(grid.tile==4 && grid.height==100 && grid.map_x==0 && grid.map_y==5 && grid.map_scale_y==3,
                  "Temo row order or horizontal-based Y scaling differs");
            scene::Container::TextureState map;map.type=1;
            map.scale_x=tile.map_scale_x;map.scale_y=tile.map_scale_y;map.x=tile.map_x;map.y=tile.map_y;
            const auto lower=surface::coordinates(map,0,0,-50,-50,128.0/4096);
            const auto upper=surface::coordinates(map,1,1,50,50,128.0/4096);
            check(lower==std::array<double,2>{0,0} && upper==std::array<double,2>{1.0/32,1},
                  "Temo first tile UV footprint differs");
            bool rejected=false;
            try {(void)surface::tile_sheet(4096,128,0,1,1);} catch(const std::invalid_argument&) {rejected=true;}
            check(rejected,"zero tile count accepted");
        }
        {
            const auto sampling=[](int quality,int type=0,bool capability=true,float resolution=0,float sharpen=0,float bias=0) {
                return render::texture_sampling(1024,512,quality,type,capability,resolution,sharpen,bias);
            };
            check(sampling(1).min_filter==0x2600 && sampling(6).mag_filter==0x2600,"nearest texture quality differs");
            check(sampling(2).min_filter==0x2601 && !sampling(2).mipmaps,"linear texture quality differs");
            check(sampling(3).min_filter==0x2703 && sampling(4).mipmaps,"trilinear quality differs");
            check(sampling(3,1).min_filter==0x2702,"alternate mipmap filter differs");
            const auto lod=sampling(3,0,true,0.25f,0.5f);
            check(lod.max_level==10 && lod.min_lod==2.5f && lod.max_lod==5,"texture LOD limits differ");
            const auto font=sampling(3,0,true,0,0.9f,render::font_texture_load_bias(25));
            check(std::abs(font.max_lod-7.5f)<1e-5,"font sharpening did not override texture sharpening");
            check(sampling(3,0,true,0,0,-0.0f).max_lod==1000,"negative zero bias is not an override");
            check(sampling(4,0,true,1,1,1).max_level==1000,"quality 4 incorrectly received quality 3 LOD limits");
            check(sampling(3,0,false,1,1,1).min_lod==-1000,"capability gate ignored");
            check(render::texture_sampling(3,9,3,0,true,0,0).max_level==3,"non-square mip count differs");
            auto padded=runtime::PictureGeometry::constructed_picture();padded.original={3,5};
            padded.rebuild();padded.select_optimization(false,false);
            const auto extent=padded.allocation_size();
            const auto padded_lod=render::texture_sampling(extent[0],extent[1],3,0,true,0.5f,0.25f);
            check(padded_lod.max_level==3 && padded_lod.min_lod==1.5f && padded_lod.max_lod==2.25f,
                  "padded picture LOD used original source dimensions");
            check(sampling(3,0,true,0,0,render::font_texture_load_bias(150)).max_lod==-5,"authored sharpening was silently clamped");
            bool rejected=false;
            try {(void)render::font_texture_load_bias(std::numeric_limits<float>::quiet_NaN());} catch(const std::invalid_argument&) {rejected=true;}
            check(rejected,"nonfinite font sharpening accepted");
        }
        {
            for(unsigned format:{0x1906u,0x1909u,0x190au,0x1907u,0x1908u}) {
                const unsigned channels=format==0x1907?3:format==0x1908?4:format==0x190a?2:1;
                for(unsigned size:{2u,4u,8u,16u,32u,64u}) {
                    std::vector<std::uint8_t> pixels(size*size*channels);
                    for(unsigned y=0;y<size;++y) for(unsigned x=0;x<size;++x) for(unsigned c=0;c<channels;++c)
                        pixels[(y*size+x)*channels+c]=std::uint8_t((x%2)+2*(y%2)+c*40);
                    const auto level=render::texture_half(size,size,format,pixels);
                    const bool mmx=channels==1?size>=32:channels==2?size>=16:channels==4 && size>=8;
                    check(level.size()==pixels.size()/4,"mipmap level dimensions differ");
                    for(std::size_t i=0;i<level.size();++i)
                        check(level[i]==(mmx?2:1)+(i%channels)*40,"mipmap scalar/MMX rounding threshold differs");
                }
                std::vector<std::uint8_t> row(8*channels);
                for(unsigned x=0;x<8;++x) for(unsigned c=0;c<channels;++c) row[x*channels+c]=x;
                const auto line=render::texture_half(8,1,format,row);
                for(unsigned x=0;x<4;++x) for(unsigned c=0;c<channels;++c)
                    check(line[x*channels+c]==2*x,"single-row mipmap replication differs");
                bool rejected=false;
                try {(void)render::texture_half(1,8,format,row);}catch(const std::invalid_argument&){rejected=true;}
                check(rejected,"unreconstructed width-one mipmap read silently guessed");
            }
            bool rejected=false;
            try {(void)render::texture_half(2,2,0x1908,std::vector<std::uint8_t>(15));}
            catch(const std::invalid_argument&){rejected=true;}
            check(rejected,"truncated mipmap pixels accepted");
        }
        {
            render::Font font;font.outline_done=true;font.first_character=32;font.last_character=127;
            font.bounds={0,0,10,10};font.characters[65].advance[0]=10;
            auto& sub=font.characters[65].geometry.subgeometry[{2,0}];sub.word_count=14;
            render::CachedFontBatch batch;batch.primitive=7;
            for(auto point:std::array<std::array<float,3>,4>{{{0,0,0},{10,0,0},{10,10,0},{0,10,0}}}) {
                render::CachedFontVertex v;v.position=point;batch.vertices.push_back(v);
            }
            sub.batches.push_back(batch);
            const auto image=render::font_preview(font,"A",{},3,64,64);
            check(image.rgba[(32*64+32)*4]>240,"cached glyph preview did not draw");
            check(image.rgba[0]<30,"font preview fitting lost margin");
        }
        {
            scene::Camera camera;camera.position={3,4,5};
            camera.pan=camera.tilt=camera.twist=90;
            const auto matrix=render::camera_view(camera);
            const std::array<float,16> expected{-1,0,0,0,0,0,-1,0,0,-1,0,0,3,5,4,1};
            for(std::size_t i=0;i<matrix.size();++i)
                check(std::abs(matrix[i]-expected[i])<1e-5,"camera rotation signs/order/degrees differ");
            camera.pan=std::numeric_limits<float>::quiet_NaN();
            bool rejected=false;
            try {(void)render::camera_view(camera);}catch(const std::invalid_argument&){rejected=true;}
            check(rejected,"non-finite camera accepted");
            camera={};camera.fovy=90;camera.center_x_percent=50;camera.center_y_percent=-25;
            const auto frustum=render::camera_frustum(camera,2);
            const std::array<double,4> bounds{-3,1,-0.75,1.25};
            for(std::size_t i=0;i<bounds.size();++i)
                check(std::abs(frustum[i]-bounds[i])<1e-6,"camera principal-point frustum differs");
            camera.center_y_percent=std::numeric_limits<float>::infinity();rejected=false;
            try {(void)render::camera_frustum(camera,2);}catch(const std::invalid_argument&){rejected=true;}
            check(rejected,"non-finite camera offset accepted");
            camera={};camera.projection=2;camera.ortho_bounds={-99,99,-20,40};
            check(render::camera_frustum(camera,2)==std::array<double,4>{-40,80,-20,40},
                  "ordinary ortho must derive horizontal bounds from vertical bounds");
            camera.far_clip=camera.near_clip;rejected=false;
            try {(void)render::camera_frustum(camera,2);}catch(const std::invalid_argument&){rejected=true;}
            check(rejected,"degenerate clip interval accepted");
            scene::Scene source;
            check(render::camera_aspect(source,1.5)==1.5,"output aspect fallback differs");
            source.camera_aspect=1;check(std::abs(render::camera_aspect(source,2)-4.0/3)<1e-6,"4:3 selection differs");
            source.camera_aspect=2;check(std::abs(render::camera_aspect(source,1)-16.0/9)<1e-6,"16:9 selection differs");
            source.camera_aspect=4;source.custom_camera_aspect=2.25f;
            check(render::camera_aspect(source,1)==2.25,"custom aspect selection differs");
            camera={};camera.fovy=90;
            const auto wide=render::camera_frustum(camera,16.0/9,true);
            check(std::abs(wide[1]-4.0/3)<1e-6 && std::abs(wide[3]-0.75)<1e-6,
                  "vertical-aspect projection did not preserve 4:3 horizontal extent");
        }
        peak::File file;file.header.kind="Peak_Image";
        {
            scene::Scene source;source.containers.resize(1);source.roots={0};
            auto& text=source.containers[0];text.geometry_kind=2;text.geometry_active=true;
            text.text_state.emplace();text.text_state->font_style=5;
            const auto atlas=render::frame(runtime::Instance(source),{},32,32);
            check(atlas.drawn==0 && atlas.skipped==1 && atlas.warnings[0].find("atlas")!=std::string::npos,
                  "unimplemented atlas text was silently drawn");
            text.text_state->font_style=-1;text.text_state->has_character_properties=true;
            const auto styled=render::frame(runtime::Instance(source),{},32,32);
            check(styled.drawn==0 && styled.skipped==1,"unimplemented per-character text was silently drawn");
            text.text_state->has_character_properties=false;text.text_state->drop_shadow=true;
            const auto missing_shadow=render::frame(runtime::Instance(source),{},32,32);
            check(missing_shadow.drawn==0 && missing_shadow.skipped==1 &&
                  missing_shadow.warnings[0].find("shadow material unresolved")!=std::string::npos,
                  "missing shadow material was silently substituted");
            text.text_state->shadow_color=std::array<float,4>{0,0,0,std::numeric_limits<float>::quiet_NaN()};
            const auto invalid_shadow=render::frame(runtime::Instance(source),{},32,32);
            check(invalid_shadow.drawn==0 && invalid_shadow.skipped==1 &&
                  invalid_shadow.warnings[0].find("nonfinite text shadow material")!=std::string::npos,
                  "nonfinite shadow material reached drawing");
        }
        file.payload={0xfe,7,0,0xfe,7,1,2,0,0,0,1,0,0,0,0xfe,0xf8,0xfe,
                      0xfe,7,2,8,0x19,0,0,0xfe,0xf8,0xfd,
                      0xfe,7,6,255,0,0,255,0,0xfe,0xfe,0,128,0xfe,0xf8,0xf9,
                      0xfe,0xf8,0xff};
        const auto decoded=render::decode_image(file);
        check(decoded.width==2 && decoded.height==1 && decoded.rgba[5]==254,"escaped image pixels differ");
        check(decoded.picture_load_policy && decoded.picture_load_policy->compression_mode==4 &&
              !decoded.picture_load_policy->force_free,"picture load defaults differ");
        {
            const auto loaded_saved=[&](unsigned id,bool size_first,bool truncated) {
                auto saved=file;
                std::vector<std::uint8_t> fields;
                const auto field=[&](unsigned subtype,std::vector<std::uint8_t> raw) {
                    fields.insert(fields.end(),{254,7,static_cast<std::uint8_t>(subtype)});
                    fields.insert(fields.end(),raw.begin(),raw.end());
                    fields.insert(fields.end(),{254,248,static_cast<std::uint8_t>(255-subtype)});
                };
                if(size_first) field(0x6d,{4,0,0,0});
                field(0x6f,{static_cast<std::uint8_t>(id),0,0,0});
                if(!size_first) field(0x6d,{4,0,0,0});
                field(0x6e,truncated?std::vector<std::uint8_t>{1,2}:std::vector<std::uint8_t>{1,2,3,4});
                saved.payload.insert(saved.payload.end()-3,fields.begin(),fields.end());
                return render::decode_image(saved);
            };
            for(unsigned id:{1u,3u}) {
                const auto saved=loaded_saved(id,false,false);
                runtime::StillPicture owner(false);owner.apply_load_policy(*saved.picture_load_policy);
                check(owner.saved_compressed().size(id)==4 && owner.saved_compressed().data(id)[3]==4,
                      "decoded saved compressed bytes did not reach owner");
            }
            check(loaded_saved(2,false,false).picture_load_policy->saved_compressed.size(2)==0 &&
                  loaded_saved(1,true,false).picture_load_policy->saved_compressed.size(1)==0,
                  "saved compressed loading lost ID gate/token order");
            bool rejected=false;try {(void)loaded_saved(3,false,true);}catch(const std::runtime_error&) {rejected=true;}
            check(rejected,"truncated saved compressed payload accepted by decoder");
        }
        {
            auto flagged=file;
            const std::vector<std::uint8_t> fields{254,7,0x6c,2,0,0,0,254,248,0x93,254,7,0x62,1,254,248,0x9d};
            flagged.payload.insert(flagged.payload.end()-3,fields.begin(),fields.end());
            const auto loaded=render::decode_image(flagged);
            runtime::StillPicture owner(false);owner.apply_load_policy(*loaded.picture_load_policy);
            owner.set_compression(0);
            check(owner.compression()==2 && owner.force_free_pixel_data(),"decoded policy did not lock compression/enable release");
            flagged=file;
            const std::vector<std::uint8_t> malformed{254,7,0x62,254,248,0x9d};
            flagged.payload.insert(flagged.payload.end()-3,malformed.begin(),malformed.end());
            bool rejected=false;try {(void)render::decode_image(flagged);}catch(const std::runtime_error&) {rejected=true;}
            check(rejected,"truncated picture force-free flag accepted");
        }
        check(decoded.source_format==0x1908 && render::detail::alpha_pixel_format(decoded.source_format),
              "decoded image lost alpha-bearing source format");
        {
            auto opaque=file;
            opaque.payload={0xfe,7,0,0xfe,7,1,1,0,0,0,1,0,0,0,0xfe,0xf8,0xfe,
                            0xfe,7,2,8,0x19,0,0,0xfe,0xf8,0xfd,
                            0xfe,7,6,1,2,3,255,0xfe,0xf8,0xf9,0xfe,0xf8,0xff};
            const auto rgba=render::decode_image(opaque);
            const std::vector<std::uint8_t> geo{0xfe,0x23,0,0xfe,0x25,0,
                0xfe,0x25,9,1,0,0,0,0xfe,0xda,0xf6,0xfe,0xda,0xff,0xfe,0xdc,0xff};
            opaque.payload.insert(opaque.payload.end()-3,geo.begin(),geo.end());
            const auto referenced=render::decode_image(opaque);
            check(referenced.georeference && referenced.georeference->type==3 &&
                referenced.georeference->serialized.nodes.size()==4 && referenced.rgba==rgba.rgba,
                "image georeference was dropped or changed pixels");
            auto copied=referenced;
            check(copied.georeference->serialized.nodes[3].raw==std::vector<std::uint8_t>{1,0,0,0},
                "image georeference payload did not survive image copy");
            check(rgba.rgba[3]==255 && render::detail::alpha_pixel_format(rgba.source_format),
                  "fully opaque RGBA must still classify by original format");
            check(!render::detail::alpha_pixel_format(0x1907) && !render::detail::alpha_pixel_format(0x1909) &&
                   render::detail::alpha_pixel_format(0x1906) && render::detail::alpha_pixel_format(0x190a),
                  "texture format transparency classification differs");
        }
        file.header.kind="Peak_Geom";
        {
            peak::File dynamic;dynamic.header.kind="Peak_Image";
            dynamic.payload={254,7,0x48,254,248,0xb7};
            bool subscene=false;
            try {(void)render::decode_image(dynamic);}catch(const std::runtime_error& e) {
                subscene=std::string(e.what()).find("scene-to-texture")!=std::string::npos;
            }
            check(subscene,"pixel-less subscene image was diagnosed as a malformed still image");
        }
        {
            render::detail::Context context(4,4);
            glViewport(0,0,4,4);glMatrixMode(GL_PROJECTION);glLoadIdentity();
            glMatrixMode(GL_MODELVIEW);glLoadIdentity();glEnable(GL_TEXTURE_2D);
            glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
            glPixelStorei(GL_UNPACK_ALIGNMENT,1);
            GLuint texture;glGenTextures(1,&texture);glBindTexture(GL_TEXTURE_2D,texture);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
            for(unsigned format:{0x1906u,0x190au,0x1907u,0x1908u,0x1909u}) for(unsigned alpha:{0u,128u,254u,255u}) {
                peak::File input;input.header.kind="Peak_Image";
                const std::vector<std::uint8_t> raw=format==0x1906?std::vector<std::uint8_t>{std::uint8_t(alpha)}:
                    format==0x190a?std::vector<std::uint8_t>{73,std::uint8_t(alpha)}:
                    format==0x1909?std::vector<std::uint8_t>{73}:
                    format==0x1907?std::vector<std::uint8_t>{73,129,211}:std::vector<std::uint8_t>{73,129,211,std::uint8_t(alpha)};
                const auto field=[&](unsigned tag,const std::vector<std::uint8_t>& bytes) {
                    input.payload.insert(input.payload.end(),{254,7,std::uint8_t(tag)});
                    for(auto b:bytes) {input.payload.push_back(b);if(b==254) input.payload.push_back(b);}
                    input.payload.insert(input.payload.end(),{254,248,std::uint8_t(255-tag)});
                };
                field(1,{1,0,0,0,1,0,0,0});field(2,{std::uint8_t(format),0x19,0,0});field(6,raw);
                const auto decoded=render::decode_image(input);
                const auto l=std::uint8_t(format==0x1906?255:73);
                const std::vector<std::uint8_t> expected=(format==0x1907 || format==0x1908)?
                    std::vector<std::uint8_t>{73,129,211,std::uint8_t(format==0x1907?255:alpha)}:
                    std::vector<std::uint8_t>{l,l,l,std::uint8_t(format==0x1909?255:alpha)};
                check(decoded.source_format==format && decoded.rgba==expected,
                      "alpha/luminance-alpha decoding lost channels or source format");
                const auto draw_sample=[&](unsigned fmt,const void* data) {
                    glTexImage2D(GL_TEXTURE_2D,0,fmt,1,1,0,fmt,GL_UNSIGNED_BYTE,data);
                    glClearColor(0.2f,0.3f,0.4f,1);glClear(GL_COLOR_BUFFER_BIT);glColor4f(0.8f,0.5f,0.25f,0.75f);
                    glBegin(GL_QUADS);glTexCoord2f(0.5f,0.5f);
                    glVertex2f(-1,-1);glVertex2f(1,-1);glVertex2f(1,1);glVertex2f(-1,1);glEnd();
                    std::array<std::uint8_t,4> pixel{};glReadPixels(2,2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel.data());return pixel;
                };
                check((format==0x1908?decoded.rgba:decoded.native_pixels)==raw && decoded.texture_format()==format,"native upload lost image format/pixels");
                const auto native=draw_sample(format,raw.data()),converted=draw_sample(decoded.texture_format(),decoded.texture_pixels());
                check(std::equal(native.begin(),native.begin()+3,converted.begin()),"decoded upload changed original-format texture sampling");
                // Remove the field's payload, preserving its tags, to check strict sizing.
                input.payload.clear();field(1,{1,0,0,0,1,0,0,0});field(2,{std::uint8_t(format),0x19,0,0});field(6,{});
                bool bad=false;try {(void)render::decode_image(input);}catch(const std::runtime_error&) {bad=true;}
                check(bad,"truncated alpha image accepted");
            }
            glDeleteTextures(1,&texture);check(glGetError()==GL_NO_ERROR,"alpha texture comparison raised GL error");
        }
        bool rejected=false;
        try {(void)render::decode_image(file);}catch(const std::runtime_error&){rejected=true;}
        check(rejected,"non-image texture accepted");
        scene::Scene scene;scene.containers.resize(1);scene.roots={0};
        auto& c=scene.containers[0];
        c.geometry_kind=4;c.plugin_names={"Rectangle"};c.geometry_active=true;
        c.color=std::array<float,4>{1,0,0,1};
        c.material_enabled=true;
        // Baseline fill/stencil comparisons exclude the independent AA contour pass.
        c.expert.emplace();c.expert->line_antialias=false;
        runtime::Instance instance(scene);
        const auto frame=render::frame(instance,{},64,64);
        const auto center=(32*64+32)*4;
        check(frame.drawn==1 && frame.skipped==0,"rectangle not submitted");
        check(frame.image.rgba[center]>240 && frame.image.rgba[center+1]<10,"center pixel not red");
        {
            auto arrows=scene;auto& node=arrows.containers[0];node.plugin_names={"Arrow"};
            node.geometry_parameters={{"Point1X",-50},{"Point2X",50},{"Width",10},{"ArrowWidth",20},{"ArrowLength",20}};
            const auto draw=[&]{return render::frame(runtime::Instance(arrows),{},64,64);};
            const auto fill=draw();
            check(fill.drawn==1 && !fill.skipped && fill.image.rgba[center]>240,"Arrow fill not submitted");
            node.expert->outline=true;const auto outline=draw();
            check(!outline.skipped && outline.image.rgba[center]<20,"Arrow outline filled");
            node.expert->outline=false;node.expert->wireframe=true;
            check(draw().image.rgba!=fill.image.rgba,"Arrow wire remained filled");
            node.expert->wireframe=false;
            node.window_mask_active=true;node.window_mask.emplace();node.window_mask->width=50;node.window_mask->height=100;
            const auto clipped=draw();check(!clipped.skipped && clipped.image.rgba!=fill.image.rgba,"Arrow window mask ignored");
            node.window_mask_active=false;node.transform.position=scene::Vec3{10000,0,0};
            const auto culled=draw();check(culled.drawn==0 && !culled.skipped,"Arrow bounds did not cull");
            node.transform.position=scene::Vec3{};node.transform.rotation=scene::Vec3{20,35,0};
            const auto flat=draw();node.extrusion_active=node.has_extrusion=true;node.extrusion.emplace();node.extrusion->bevel_size=1;
            const auto extruded=draw();check(!extruded.skipped && extruded.image.rgba!=flat.image.rgba,"Arrow extrusion remained flat");
            node.extrusion_active=false;node.geometry_parameters["ArrowLength"]=0;const auto empty=draw();
            node.geometry_active=false;check(!empty.skipped && empty.image.rgba==draw().image.rgba,"empty Arrow drew fragments");
        }
        {
            auto panel=scene;auto& node=panel.containers[0];node.plugin_names={"Nquad"};
            node.geometry_parameters={{"widthL",100},{"widthT",100},{"height",100}};
            const auto draw=[&]{return render::frame(runtime::Instance(panel),{},64,64);};
            const auto filled=draw();
            check(filled.drawn==1 && !filled.skipped && filled.image.rgba==frame.image.rgba,"Nquad flat fill differs");
            node.geometry_parameters["cropH"]=50;
            const auto cropped=draw();check(!cropped.skipped && cropped.image.rgba!=filled.image.rgba,"Nquad crop ignored");
            node.geometry_parameters["cropH"]=0;
            node.expert->outline=true;const auto outline=draw();
            check(!outline.skipped && outline.image.rgba[center]<20,"Nquad outline filled");
            node.expert->outline=false;node.expert->wireframe=true;
            check(draw().image.rgba!=filled.image.rgba,"Nquad wireframe filled");
            node.expert->wireframe=false;
            node.transform.position=scene::Vec3{10000,0,0};
            const auto culled=draw();check(culled.drawn==0 && !culled.skipped,"Nquad bounds failed culling");
            node.transform.position=scene::Vec3{};
            node.window_mask_active=true;node.window_mask.emplace();
            node.window_mask->width=50;node.window_mask->height=100;
            const auto clipped=draw();check(!clipped.skipped && clipped.image.rgba!=filled.image.rgba,"Nquad mask ignored");
            node.window_mask->tracking=true;node.window_mask->track_container="1";
            const auto tracked=draw();
            auto tracked_rectangle=panel;tracked_rectangle.containers[0].plugin_names={"Rectangle"};
            const auto expected_tracking=render::frame(runtime::Instance(tracked_rectangle),{},64,64);
            check(!tracked.skipped && tracked.image.rgba==expected_tracking.image.rgba &&
                  tracked.image.rgba!=clipped.image.rgba,"Nquad tracked bounds differ from same-size Rectangle");
            node.window_mask_active=false;node.geometry_parameters["isBorder"]=1;
            const auto border=draw();
            check(border.drawn==1 && !border.skipped && border.image.rgba[center]<20 &&
                  border.image.rgba!=outline.image.rgba,"Nquad border failed to preserve hole");
            for(int u:{1,3}) for(int v:{1,2}) {
                node.geometry_parameters["II"]=float(u);node.geometry_parameters["JJ"]=float(v);
                const auto subdivided=draw();
                check(!subdivided.skipped && subdivided.image.rgba==border.image.rgba,"border subdivision changed fill");
            }
            node.expert->outline=true;
            const auto border_edges=draw();
            check(!border_edges.skipped && border_edges.image.rgba[center]<20 &&
                  border_edges.image.rgba!=border.image.rgba,"border outline filled ring");
            node.expert->outline=false;
            node.geometry_parameters["isBorder"]=0;node.extrusion_active=node.has_extrusion=true;node.extrusion.emplace();
            node.extrusion->bevel_size=0;node.transform.rotation=scene::Vec3{20,35,0};
            const auto extruded=draw();
            check(extruded.drawn==1 && !extruded.skipped,"Nquad extrusion not submitted");
            node.extrusion_active=false;const auto flat_rotated=draw();node.extrusion_active=true;
            check(extruded.image.rgba!=flat_rotated.image.rgba,"Nquad extrusion remained flat");
            node.geometry_parameters["isBorder"]=1;
            const auto border_solid=draw();
            check(!border_solid.skipped && border_solid.drawn==1,"Nquad border extrusion rejected");
            node.extrusion->bevel_size=2;
            check(!draw().skipped,"Nquad beveled border extrusion rejected");
            node.expert->outline=true;const auto no_edges=draw();
            node.geometry_active=false;const auto blank=draw();node.geometry_active=true;
            check(no_edges.drawn==1 && !no_edges.skipped && no_edges.image.rgba==blank.image.rgba,
                  "successful Nquad extrusion retained cleared outline stream");
            node.expert->outline=false;node.extrusion->expert_mode=true;
            check(draw().skipped==1,"unsupported expert extrusion silently fell back");
            node.extrusion->expert_mode=false;
            for(unsigned type=3;type<=8;++type) {
                node.extrusion->bevel_type=type;
                const auto curved=draw();
                check(curved.drawn==1 && !curved.skipped,"curved extrusion bevel not submitted");
            }
        }
        {
            auto faces=scene;auto& node=faces.containers[0];
            const auto sample=[&] {return render::frame(runtime::Instance(faces),{},64,64);};
            node.transform.rotation=scene::Vec3{0,180,0};
            auto result=sample();
            check(result.drawn==1 && !result.skipped && result.image.rgba[center]<20,
                  "default expert did not cull back-facing polygon");
            node.expert.reset();
            check(sample().image.rgba[center]<20,"no-expert ordinary draw permitted backfaces");
            node.expert.emplace();node.expert->line_antialias=false;node.expert->backside=true;
            check(sample().image.rgba[center]>240,"expert backside did not permit back-facing polygon");
            node.expert->backside=false;node.expert->mirror=-7;
            check(sample().image.rgba[center]>240,"nonzero expert mirror did not reverse front winding");
            node.transform.rotation=scene::Vec3{};
            check(sample().image.rgba[center]<20,"mirror only enabled backfaces instead of reversing winding");
            node.expert->backside=true;
            check(sample().image.rgba[center]>240,"backside did not permit both windings with mirror");
            // A following root must restore default front-face and cull state.
            node.geometry_active=false;
            auto next=c;next.expert.reset();faces.containers.push_back(next);faces.roots={0,1};
            check(sample().image.rgba[center]>240,"mirror leaked to next no-expert root");
            faces.containers[1].transform.rotation=scene::Vec3{0,180,0};
            check(sample().image.rgba[center]<20,"backside leaked to next no-expert root");
            faces.containers[0].children={1};faces.containers[1].parent=0;faces.roots={0};
            check(sample().image.rgba[center]>240,"inherited backside flag ignored");
            faces.containers[1].expert.emplace();faces.containers[1].expert->line_antialias=false;
            check(sample().image.rgba[center]<20,"local expert did not replace inherited face state");
        }
        {
            auto masks=scene;masks.containers.push_back(c);masks.roots={0,1};
            auto& target=masks.containers[0];auto& mask=masks.containers[1];
            target.cache_target_active=true;target.cache_target_layer=1;
            mask.cache_source_active=true;mask.cache_source_layer=1;
            mask.transform.rotation=scene::Vec3{0,180,0};mask.transform.position=scene::Vec3{0,0,20};
            mask.expert.reset();
            const auto sample=[&] {return render::frame(runtime::Instance(masks),{},64,64);};
            check(sample().image.rgba[center]<20,"no-expert mask-source pass culled backfaces");
            mask.expert.emplace();mask.expert->line_antialias=false;
            check(sample().image.rgba[center]>240,"mask-source pass overrode explicit expert culling");
            mask.expert->backside=true;
            check(sample().image.rgba[center]<20,"expert backside did not restore reversed mask source");
            mask.expert->backside=false;mask.expert->mirror=1;
            check(sample().image.rgba[center]<20,"mask-source pass ignored expert mirror winding");
        }
        {
            auto depth_scene=scene;depth_scene.zsort=0;
            depth_scene.containers.resize(3,c);depth_scene.roots={0,1,2};
            auto& front=depth_scene.containers[0];
            auto& middle=depth_scene.containers[1];
            auto& back=depth_scene.containers[2];
            front.transform.position=scene::Vec3{0,0,20};
            middle.color=std::array<float,4>{0,1,0,1};
            back.color=std::array<float,4>{0,0,1,1};back.transform.position=scene::Vec3{0,0,-20};
            const auto sample=[&] {return render::frame(runtime::Instance(depth_scene),{},64,64);};
            check(sample().image.rgba[center]>240,"default expert depth writes lost front surface");
            front.expert->zbuffer_draw=false;
            auto result=sample();
            check(result.drawn==3 && !result.skipped && result.image.rgba[center+1]>240,
                  "disabled expert depth writes ignored or leaked to next expert");
            middle.expert.reset();
            check(sample().image.rgba[center+1]>240,"depth write disable leaked to no-expert object");
            back.expert->zbuffer_draw=false;
            check(sample().image.rgba[center+1]>240,"depth write flag incorrectly disabled depth testing");
            for(auto& object:depth_scene.containers) (*object.color)[3]=0.5f;
            auto transparent=sample();
            check(transparent.image.rgba[center+1]>110 && transparent.image.rgba[center+2]<10,
                  "transparent pass ignored expert depth-write disable or next-object restoration");
            front.expert->zbuffer_draw=true;
            transparent=sample();
            check(transparent.image.rgba[center]>110 && transparent.image.rgba[center+1]<10,
                  "transparent expert defaults did not write depth");
            front.expert->zbuffer_draw=false;
            for(auto& object:depth_scene.containers) (*object.color)[3]=1;
            // Whole-object inheritance must carry the write flag too.
            depth_scene.containers.resize(4);auto& parent=depth_scene.containers[3];
            parent.expert.emplace();parent.expert->zbuffer_draw=false;parent.children={0};
            depth_scene.containers[0].expert.reset();depth_scene.containers[0].parent=3;
            depth_scene.roots={3,1,2};
            check(sample().image.rgba[center+1]>240,"inherited expert depth-write disable ignored");
        }
        {
            auto masked=scene;masked.containers.push_back(c);masked.roots={0,1};
            masked.containers[0].cache_target_active=true;masked.containers[0].cache_target_layer=1;
            auto& mask=masked.containers[1];mask.cache_source_active=true;mask.cache_source_layer=1;
            mask.transform.scaling=scene::Vec3{0.5f,0.5f,1};
            mask.transform.position=scene::Vec3{0,0,20};
            mask.color=std::array<float,4>{0,1,0,1};
            const auto count_red=[](const render::Result& result) {
                unsigned count=0;for(std::size_t i=0;i<result.image.rgba.size();i+=4)
                    if(result.image.rgba[i]>240 && result.image.rgba[i+1]<10) ++count;
                return count;
            };
            auto cut=render::frame(runtime::Instance(masked),{},64,64);
            check(cut.drawn==2 && cut.skipped==0 && cut.image.rgba[center]<20 &&
                  cut.image.rgba[center+1]<20,"source wrote color or target did not reject mask");
            check(count_red(cut)>0 && count_red(cut)<count_red(frame),"mask did not cut a proper subset");
            render::FrameSelection traced_selection;traced_selection.trace_mask_submissions=true;
            {
                auto opaque=scene;opaque.containers={c,c};opaque.roots={0,1};
                auto trace_opaque=traced_selection;trace_opaque.line_antialias=false;
                const auto states=render::frame(runtime::Instance(opaque),{},64,64,0,trace_opaque).mask_submissions;
                check(states.size()==2 && !states[0].cache_pass && !states[1].cache_pass &&
                      !states[0].alpha_test && states[1].alpha_test,
                      "ordinary draw did not restore alpha testing for the next container");
            }
            const auto traced=render::frame(runtime::Instance(masked),{},64,64,0,traced_selection);
            check(cut.mask_submissions.empty() && traced.image.rgba==cut.image.rgba && traced.mask_submissions.size()==2,
                  "mask trace changed pixels or missed submissions");
            const auto& source_state=traced.mask_submissions[0];const auto& target_state=traced.mask_submissions[1];
            check(source_state.cache_pass && source_state.stencil_enabled && source_state.alpha_test &&
                  source_state.stencil_function==0x200 && source_state.stencil_reference==255 && source_state.stencil_write_mask==1 &&
                  source_state.stencil_operations==std::array<int,3>{0x1e01,0x1e01,0x1e01},"cache GL state trace differs");
            check(!target_state.cache_pass && target_state.stencil_function==0x202 && target_state.stencil_reference==0 &&
                  target_state.stencil_compare_mask==1,"target GL comparison trace differs");
            masked.mask_invert=1;
            const auto inside=render::frame(runtime::Instance(masked),{},64,64);
            check(inside.image.rgba[center]>240 && count_red(inside)+count_red(cut)==count_red(frame),
                  "inverted mask did not complement coverage or source wrote depth");
            masked.mask_invert=0;masked.containers[0].cache_target_layer=2;
            check(render::frame(runtime::Instance(masked),{},64,64).image.rgba==frame.image.rgba,
                  "independent target bit rejected or source wrote color/depth");
            for(auto reserved:{64u,128u}) {
                masked.containers[0].cache_target_layer=reserved;mask.cache_source_layer=reserved;
                masked.enable_shadows=0;
                check(render::frame(runtime::Instance(masked),{},64,64).image.rgba==cut.image.rgba,
                      "shadow-disabled target did not test upper stencil bits");
                masked.enable_shadows=2;
                check(render::frame(runtime::Instance(masked),{},64,64).image.rgba==frame.image.rgba,
                      "shadow-enabled target consumed reserved stencil bits");
            }
            mask.cache_source_layer=1;
            masked.containers[0].cache_target_layer=1;
            mask.cache_target_active=true;mask.cache_target_layer=1;
            check(render::frame(runtime::Instance(masked),{},64,64).image.rgba==cut.image.rgba,
                  "source+target incorrectly applied ordinary target comparison");
            mask.cache_target_active=false;mask.cache_source_layer=0x101;
            check(render::frame(runtime::Instance(masked),{},64,64).image.rgba==cut.image.rgba,
                  "source layer did not use low byte");
            mask.alpha_active=true;mask.transform.alpha=0;
            check(render::frame(runtime::Instance(masked),{},64,64).image.rgba==frame.image.rgba,
                  "zero-alpha source still populated stencil");
            mask.transform.alpha=1;
            mask.geometry_parameters["use_vertexcolors"]=1;
            mask.geometry_colors={{"upperleft",0x0000ff00},{"upperright",0x0000ff00},
                                  {"lowerleft",0x0000ff00},{"lowerright",0x0000ff00}};
            const auto alpha_discard=render::frame(runtime::Instance(masked),{},64,64);
            check(alpha_discard.drawn==2 && alpha_discard.image.rgba==frame.image.rgba,
                  "zero-alpha fragments wrote stencil before alpha rejection");
            for(auto& [name,color]:mask.geometry_colors) color=0x0100ff00;
            check(render::frame(runtime::Instance(masked),{},64,64).image.rgba==cut.image.rgba,
                  "nonzero fragment alpha failed stencil GREATER-zero gate");
            mask.geometry_parameters.clear();mask.geometry_colors.clear();
            mask.geometry_parameters={{"width",2000},{"height",108.5f}};
            const auto wide_mask=render::frame(runtime::Instance(masked),{},64,64);
            check(wide_mask.drawn==2 && wide_mask.skipped==0 && wide_mask.image.rgba[center]<20,
                  "authored oversized Rectangle mask was rejected");
            mask.geometry_parameters.clear();
            masked.containers[0].alpha_active=true;masked.containers[0].transform.alpha=0.5f;
            const auto translucent=render::frame(runtime::Instance(masked),{},64,64);
            check(translucent.drawn==2 && translucent.image.rgba[center]<20,
                  "transparent target ignored stencil rejection");
            masked.containers[0].alpha_active=false;
            // Move activation to geometry-less parents. Inactive children retain it.
            masked.containers.resize(4);masked.roots={2,3};
            masked.containers[2].children={0};masked.containers[0].parent=2;
            masked.containers[3].children={1};masked.containers[1].parent=3;
            masked.containers[2].cache_target_active=true;masked.containers[2].cache_target_layer=1;
            masked.containers[3].cache_source_active=true;masked.containers[3].cache_source_layer=1;
            masked.containers[0].cache_target_active=false;masked.containers[1].cache_source_active=false;
            check(render::frame(runtime::Instance(masked),{},64,64).image.rgba==cut.image.rgba,
                  "inactive local records cleared inherited masks");
            masked.containers[0].cache_target_active=true;masked.containers[0].cache_target_layer=2;
            check(render::frame(runtime::Instance(masked),{},64,64).image.rgba==cut.image.rgba,
                  "local target replaced rather than ORed inherited bits");
            masked.containers[0].cache_target_layer.reset();bool missing=false;
            try {(void)render::frame(runtime::Instance(masked),{},64,64);}catch(const std::runtime_error&) {missing=true;}
            check(missing,"missing active cache layer silently accepted");
        }
        check(frame.image.rgba[0]<20,"background overwritten");
        {
            for(const auto* name:{"Circle","Rectangle","Ring"}) {
                auto outlined=scene;auto& node=outlined.containers[0];node.plugin_names={name};
                node.expert->outline=true;
                const auto edge=render::frame(runtime::Instance(outlined),{},64,64);
                check(edge.drawn==1 && !edge.skipped && edge.image.rgba[center]<20,
                      "attribute-bearing contour was filled or rejected");
                node.expert->wireframe=true;
                check(render::frame(runtime::Instance(outlined),{},64,64).image.rgba==edge.image.rgba,
                      "mesh outline-only failed to override wireframe");
                node.geometry_parameters["use_vertexcolors"]=1;
                node.geometry_colors={{"upperleft",0xff00ff00},{"upperright",0xff00ff00},
                                      {"lowerleft",0xff00ff00},{"lowerright",0xff00ff00}};
                const auto colored=render::frame(runtime::Instance(outlined),{},64,64);
                check(!colored.skipped && colored.drawn==1,"colored contour rejected");
                if(std::string(name)=="Rectangle") check(colored.image.rgba!=edge.image.rgba,
                    "Rectangle outline lost vertex colors");
            }
        }
        {
            for(const auto* name:{"Rectangle","Circle","Ring"}) {
                auto wire_scene=scene;auto& node=wire_scene.containers[0];
                node.plugin_names={name};node.geometry_parameters.clear();
                node.expert.emplace();node.expert->line_antialias=false;
                const auto filled=render::frame(runtime::Instance(wire_scene),{},64,64);
                node.expert->wireframe=true;
                const auto wire=render::frame(runtime::Instance(wire_scene),{},64,64);
                check(wire.drawn==1 && !wire.skipped && wire.image.rgba!=filled.image.rgba,
                      "shared uncolored mesh wire path remained filled");
                node.extrusion_active=node.has_extrusion=true;node.extrusion.emplace();
                node.extrusion->bevel_size=1;node.transform.rotation=scene::Vec3{20,35,0};
                const auto wire3d=render::frame(runtime::Instance(wire_scene),{},64,64);
                node.expert->wireframe=false;
                const auto filled3d=render::frame(runtime::Instance(wire_scene),{},64,64);
                check(wire3d.drawn==1 && !wire3d.skipped && filled3d.drawn==1 && !filled3d.skipped &&
                      wire3d.image.rgba!=filled3d.image.rgba,"normal-bearing wire path remained filled");
                node.expert->outline=true;
                const auto outline3d=render::frame(runtime::Instance(wire_scene),{},64,64);
                auto blank=wire_scene;blank.containers[0].geometry_active=false;
                const auto background=render::frame(runtime::Instance(blank),{},64,64);
                check(outline3d.drawn==1 && !outline3d.skipped && outline3d.image.rgba==background.image.rgba,
                      "extrusion retained deleted source outlines or invented 3D edges");
                node.expert->wireframe=true;
                check(render::frame(runtime::Instance(wire_scene),{},64,64).image.rgba==background.image.rgba,
                      "extrusion wire overrode empty outline-only result");
                node.expert->outline=false;node.expert->wireframe=false;node.expert->line_antialias=true;
                check(render::frame(runtime::Instance(wire_scene),{},64,64).image.rgba==filled3d.image.rgba,
                      "extrusion AA drew deleted contour stream");
            }
            auto colored_scene=scene;auto& node=colored_scene.containers[0];
            node.geometry_parameters["use_vertexcolors"]=1;
            node.expert.emplace();node.expert->line_antialias=false;
            const auto filled=render::frame(runtime::Instance(colored_scene),{},64,64);
            node.expert->wireframe=true;
            const auto wire=render::frame(runtime::Instance(colored_scene),{},64,64);
            check(wire.drawn==1 && !wire.skipped && wire.image.rgba!=filled.image.rgba,
                  "colored polygon-mode wire path remained filled");
        }
        {
            auto wire_scene=scene;auto& node=wire_scene.containers[0];
            node.plugin_names={"Noggi"};
            node.geometry_parameters={{"width",200},{"height",200},{"stretch",0},
                {"bevel_0",0},{"bevel_1",0},{"bevel_2",0},{"bevel_3",0}};
            const auto filled=render::frame(runtime::Instance(wire_scene),{},64,64);
            node.expert.emplace();node.expert->wireframe=true;node.expert->line_antialias=false;
            const auto wire=render::frame(runtime::Instance(wire_scene),{},64,64);
            check(wire.drawn==1 && !wire.skipped && wire.image.rgba!=filled.image.rgba,
                  "Noggi wire dispatch still filled");
            node.expert->wireframe_width=3;
            const auto wide=render::frame(runtime::Instance(wire_scene),{},64,64);
            check(wide.drawn==1 && !wide.skipped && wide.image.rgba!=wire.image.rgba,
                  "expert wire width ignored");
            node.expert->wireframe_width=0;node.expert->wireframe=false;
            const auto hidden=render::frame(runtime::Instance(wire_scene),{},64,64);
            check(!hidden.drawn && !hidden.skipped,"zero expert width must suppress even filled geometry");
            node.expert->wireframe_width=1;node.expert->outline=true;
            const auto outline=render::frame(runtime::Instance(wire_scene),{},64,64);
            check(outline.drawn==1 && !outline.skipped && outline.image.rgba!=wire.image.rgba &&
                  outline.image.rgba!=filled.image.rgba,"expert outline did not select separate contours");
            node.expert->wireframe=true;
            check(render::frame(runtime::Instance(wire_scene),{},64,64).image.rgba==outline.image.rgba,
                  "wireframe overrode outline-only dispatch");
            node.expert->line_antialias=true;
            check(render::frame(runtime::Instance(wire_scene),{},64,64).image.rgba==outline.image.rgba,
                  "outline-only smoothing incorrectly used expert antialias disable");
            render::FrameSelection no_smooth;no_smooth.line_antialias=false;
            const auto hard_outline=render::frame(runtime::Instance(wire_scene),{},64,64,0,no_smooth);
            check(hard_outline.drawn==1 && !hard_outline.skipped,
                  "global antialias disable removed outline-only geometry");
            node.expert->wireframe_width=0;
            auto child=node;child.parent=0;child.children.clear();
            child.expert.emplace();child.expert->line_antialias=false;
            node.children={wire_scene.containers.size()};
            wire_scene.containers.push_back(child);
            const auto child_visible=render::frame(runtime::Instance(wire_scene),{},64,64);
            check(child_visible.drawn==1 && !child_visible.skipped,
                  "zero-width parent suppressed child with replacing expert");
        }
        {
            auto panel=scene;auto& node=panel.containers[0];node.plugin_names={"Noggi"};
            node.geometry_parameters={{"width",100},{"height",100},{"stretch",0},
                {"bevel_0",0},{"bevel_1",0},{"bevel_2",0},{"bevel_3",0}};
            for(const auto* dimension:{"width","height"}) {
                node.geometry_parameters[dimension]=0;
                const auto empty=render::frame(runtime::Instance(panel),{},64,64);
                auto hidden=panel;hidden.containers[0].geometry_active=false;
                check(empty.skipped==0 && empty.warnings.empty() &&
                      empty.image.rgba==render::frame(runtime::Instance(hidden),{},64,64).image.rgba,
                      "zero-size Noggi was rejected or drew fragments");
                node.geometry_parameters["bevel_0"]=10;
                const auto expanded=render::frame(runtime::Instance(panel),{},64,64);
                auto explicit_size=panel;explicit_size.containers[0].geometry_parameters[dimension]=10;
                check(expanded.skipped==0 && expanded.drawn==1 && expanded.image.rgba!=empty.image.rgba &&
                      expanded.image.rgba==render::frame(runtime::Instance(explicit_size),{},64,64).image.rgba,
                      "zero raw Noggi dimension bypassed bevel expansion");
                node.geometry_parameters["bevel_0"]=0;node.geometry_parameters[dimension]=100;
            }
            node.transform.position=scene::Vec3{265,0,0};
            auto result=render::frame(runtime::Instance(panel),{},64,64);
            check(result.drawn==0 && result.skipped==0,"offscreen Noggi fill was not culled");
            node.geometry_parameters["geomType"]=1;node.geometry_parameters["outlineWidth"]=20;
            result=render::frame(runtime::Instance(panel),{},64,64);
            check(result.drawn==1 && result.image.rgba[(32*64+63)*4]>240,
                  "Noggi bounds omitted expanded outline geometry");
            node.transform.position=scene::Vec3{1000,0,0};panel.culling=false;
            result=render::frame(runtime::Instance(panel),{},64,64);
            check(result.drawn==1 && result.skipped==0,"disabled culling rejected Noggi");
            node.transform.position=scene::Vec3{0,0,0};node.transform.rotation=scene::Vec3{20,35,0};
            node.geometry_parameters["geomType"]=0;
            const auto flat=render::frame(runtime::Instance(panel),{},64,64).image.rgba;
            node.extrusion_active=node.has_extrusion=true;
            result=render::frame(runtime::Instance(panel),{},64,64);
            check(result.skipped==1,"Noggi silently ignored unresolved active extrusion");
            node.extrusion.emplace();node.extrusion->bevel_size=1;
            result=render::frame(runtime::Instance(panel),{},64,64);
            check(result.drawn==1 && !result.skipped && result.image.rgba!=flat,"Noggi extrusion remained flat");
            node.geometry_parameters["geomType"]=1;node.geometry_parameters["innerOutline"]=1;
            result=render::frame(runtime::Instance(panel),{},64,64);
            check(result.drawn==1 && !result.skipped,"Noggi inner/outer contour extrusion rejected");
            node.extrusion->expert_mode=true;
            check(render::frame(runtime::Instance(panel),{},64,64).skipped==1,"Noggi expert extrusion silently approximated");
        }
        {
            auto culled=scene;auto& node=culled.containers[0];
            node.transform.position=scene::Vec3{1000,0,0};
            auto result=render::frame(runtime::Instance(culled),{},64,64);
            check(result.drawn==0 && result.skipped==0,"offscreen prepared geometry entered render queues");
            culled.culling=false;
            result=render::frame(runtime::Instance(culled),{},64,64);
            check(result.drawn==1 && result.skipped==0,"disabled culling still rejected offscreen geometry");
            culled.culling=true;node.transform.position=scene::Vec3{220,0,0};
            result=render::frame(runtime::Instance(culled),{},64,64);
            check(result.drawn==1 && result.image.rgba[(32*64+63)*4]>240,
                  "offscreen origin hid geometry bounds crossing viewport edge");
            node.transform.position=scene::Vec3{0,0,600};
            result=render::frame(runtime::Instance(culled),{},64,64);
            check(result.drawn==0 && result.skipped==0,"entirely behind-camera box was submitted");
            node.transform.position=scene::Vec3{0,0,500};node.transform.rotation=scene::Vec3{0,45,0};
            result=render::frame(runtime::Instance(culled),{},64,64);
            check(result.drawn==1,"eye-plane crossing box was culled when origin projection failed");
            node.transform={};node.transform.position=scene::Vec3{1000,0,0};node.children={1};
            culled.containers.push_back(c);culled.containers[1].parent=0;
            culled.containers[1].transform.position=scene::Vec3{-1000,0,0};
            result=render::frame(runtime::Instance(culled),{},64,64);
            check(result.drawn==1 && result.image.rgba[center]>240,
                  "culled parent suppressed visible child or lost inherited transform");
        }
        {
            auto scaled=scene;scaled.containers={scene::Container{},c,c};scaled.roots={0,2};
            scaled.containers[0].children={1};scaled.containers[1].parent=0;
            scaled.containers[2].color=std::array<float,4>{0,1,0,1};
            for(const auto scale:std::array<scene::Vec3,4>{{{0,1,1},{1,-1,1},{1,1,0},{-1,-1,1}}}) {
                scaled.containers[0].transform.scaling=scale;
                const auto result=render::frame(runtime::Instance(scaled),{},64,64);
                check(result.drawn==1 && result.skipped==0 && result.image.rgba[center+1]>240,
                      "nonpositive local scale did not skip subtree or suppressed following root");
            }
        }
        {
            auto layers=scene;layers.containers={c,c};layers.roots={0,1};
            auto& front=layers.containers[0];auto& back=layers.containers[1];
            front.transform.position=scene::Vec3{0,0,50};
            front.alpha_active=true;front.transform.alpha=0.5f;
            back.color=std::array<float,4>{0,0,1,1};
            auto mixed=render::frame(runtime::Instance(layers),{},64,64);
            check(mixed.drawn==2 && mixed.image.rgba[center]>120 && mixed.image.rgba[center+2]>120,
                  "opaque pass must precede transparent foreground despite authored order");
            back.alpha_active=true;back.transform.alpha=0.5f;
            mixed=render::frame(runtime::Instance(layers),{},64,64);
            check(mixed.image.rgba[center]>120 && mixed.image.rgba[center+2]>60,
                  "transparent queue did not sort far before near");
            layers.zsort=0;
            const auto unsorted=render::frame(runtime::Instance(layers),{},64,64);
            check(unsorted.image.rgba[center]>120 && unsorted.image.rgba[center+2]<20,
                  "no-sort mode must preserve authored order AND transparent depth writes");
            layers.zsort=1;
            check(render::frame(runtime::Instance(layers),{},64,64).image.rgba==mixed.image.rgba,
                  "legacy mode not normalized during actual frame submission");
            front.alpha_active=back.alpha_active=false;
            const auto depth=render::frame(runtime::Instance(layers),{},64,64);
            check(depth.image.rgba[center]>240 && depth.image.rgba[center+2]<10,"opaque near surface lost depth test");
            layers.depth_buffer_enabled=false;
            const auto no_depth=render::frame(runtime::Instance(layers),{},64,64);
            check(no_depth.image.rgba[center]>240 && no_depth.image.rgba[center+2]<10,
                  "global AA did not put contour geometry into far-to-near transparent order");
            render::FrameSelection no_aa;no_aa.line_antialias=false;
            const auto opaque_no_depth=render::frame(runtime::Instance(layers),{},64,64,0,no_aa);
            check(opaque_no_depth.image.rgba[center]<10 && opaque_no_depth.image.rgba[center+2]>240,
                  "global AA off did not restore near-to-far opaque classification");
            auto extruded=layers;
            for(auto& node:extruded.containers) {
                node.has_extrusion=node.extrusion_active=true;node.extrusion.emplace();node.extrusion->bevel_size=1;
            }
            const auto extruded_depth=render::frame(runtime::Instance(extruded),{},64,64);
            check(extruded_depth.drawn==2 && !extruded_depth.skipped && extruded_depth.image.rgba[center+2]>240,
                  "extrusion was classified using deleted input contours");
            // The expert has AA disabled in both cases: classification above
            // depends on global AA, not the local draw override.
            layers.zsort=0x10003;bool rejected_mode=false;
            try {(void)render::frame(runtime::Instance(layers),{},32,32);}catch(const std::runtime_error&) {rejected_mode=true;}
            check(rejected_mode,"unsupported opaque sort silently substituted");
        }
        {
            // Priority groups preserve direct-child order, but re-enable
            // sorting for each child's descendants, not the child itself.
            auto grouped=scene;grouped.containers={scene::Container{},c,c,c};grouped.roots={0};
            auto& group=grouped.containers[0];group.priority_active=true;group.children={1,2};
            auto& front=grouped.containers[1];front.parent=0;front.children={3};
            front.transform.position=scene::Vec3{0,0,50};
            auto& middle=grouped.containers[2];middle.parent=0;middle.transform.position=scene::Vec3{0,0,25};
            middle.color=std::array<float,4>{0,1,0,1};
            auto& far=grouped.containers[3];far.parent=1;far.transform.position=scene::Vec3{0,0,-50};
            far.color=std::array<float,4>{0,0,1,1};
            for(unsigned i=1;i<4;++i) {grouped.containers[i].alpha_active=true;grouped.containers[i].transform.alpha=0.5f;}
            auto result=render::frame(runtime::Instance(grouped),{},64,64);
            check(result.drawn==3 && result.image.rgba[center]>120 && result.image.rgba[center+1]<20 && result.image.rgba[center+2]<20,
                  "priority child own geometry moved into re-enabled descendant sublist");
            group.priority_active=false;
            result=render::frame(runtime::Instance(grouped),{},64,64);
            check(result.image.rgba[center+1]>60 && result.image.rgba[center+2]>10,"ungrouped transparent depth sorting failed");
            group.priority_active=true;group.children={1};
            front.geometry_kind.reset();front.children={2,3};front.transform={};
            middle.parent=1;far.transform.position=scene::Vec3{};
            result=render::frame(runtime::Instance(grouped),{},64,64);
            check(result.drawn==2 && result.image.rgba[center+1]>60 && result.image.rgba[center+2]>30,
                  "priority child's descendant sublist did not re-enable depth sorting");
        }
        {
            auto colored=scene;colored.containers={c,c};colored.roots={0,1};
            auto& vertex=colored.containers[0];vertex.geometry_parameters["use_vertexcolors"]=1;
            vertex.geometry_colors={{"upperleft",0xff00ff00},{"upperright",0xff00ff00},
                                    {"lowerleft",0xff00ff00},{"lowerright",0xff00ff00}};
            render::FrameSelection no_aa;no_aa.line_antialias=false;
            const auto result=render::frame(runtime::Instance(colored),{},64,64,0,no_aa);
            check(result.image.rgba[center+1]>240 && result.image.rgba[center]<10,
                  "fully opaque vertex colors must still select transparent pass by draw-mode bit");
            check(render::frame(runtime::Instance(colored),{},64,64).image.rgba[center]>240,
                  "global AA did not move the uncolored contour object into the same transparent queue");
            // The video session carries the engine's multisampled context into
            // its passes; GL_MULTISAMPLE suppresses the global-AA queue move.
            bool driver=false;
            {render::detail::Context probe(8,8);driver=bool(probe.driver);}
            runtime::Instance single_instance(colored),multi_instance(colored);
            render::VideoConfiguration single_video{64,64,1,false,0},multi_video{64,64,1,false,0};
            multi_video.samples=4;
            check(render::CameraTextureSession(single_instance,single_video).render({},64,64).image.rgba[center]>240,
                  "single-sampled video session lost global-AA classification");
            if(driver) {
                const auto multi=render::CameraTextureSession(multi_instance,multi_video).render({},64,64);
                check(multi.image.rgba[center+1]>240 && multi.image.rgba[center]<10,
                      "multisampled video session still moved contour geometry into the transparent queue");
            } else {
                bool rejected=false;
                try {(void)render::CameraTextureSession(multi_instance,multi_video).render({},64,64);}
                catch(const std::runtime_error&) {rejected=true;}
                check(rejected,"software backend silently downgraded the video session's MSAA");
            }
        }
        {
            auto nested=scene;nested.containers.resize(3);nested.roots={0,2};
            auto& parent=nested.containers[0];parent.geometry_kind.reset();parent.children={1};
            parent.transform.position=scene::Vec3{-80,0,0};parent.alpha_active=true;parent.transform.alpha=0.5f;
            nested.containers[1]=c;nested.containers[1].parent=0;nested.containers[1].material_enabled=false;
            nested.containers[1].transform.position=scene::Vec3{20,0,0};
            nested.containers[1].alpha_active=true;nested.containers[1].transform.alpha=0.5f;
            nested.containers[2]=c;nested.containers[2].transform.position=scene::Vec3{60,0,0};
            nested.containers[2].color=std::array<float,4>{0,1,0,1};
            auto flat=scene;flat.containers={nested.containers[1],nested.containers[2]};flat.roots={0,1};
            flat.containers[0].parent.reset();flat.containers[0].material_enabled=true;
            flat.containers[0].transform.position=scene::Vec3{-60,0,0};flat.containers[0].transform.alpha=0.25f;
            const auto inherited=render::frame(runtime::Instance(nested),{},64,64);
            const auto flattened=render::frame(runtime::Instance(flat),{},64,64);
            check(inherited.drawn==2 && inherited.image.rgba==flattened.image.rgba,
                  "collected draw state lost transform/alpha/material inheritance or leaked across roots");
        }
        {
            // Synthetic type-5 PEAK asset exercises the actual disk/pool/tag path.
            const auto pool=std::filesystem::current_path()/"material-test-pool";
            std::filesystem::create_directories(pool/"MATERIAL");
            std::vector<std::uint8_t> bytes{5,0,0xce,7};
            const std::string kind="Peak_Material";bytes.insert(bytes.end(),kind.begin(),kind.end());bytes.resize(22);
            bytes.push_back('0');bytes.resize(28);
            const auto put32=[](auto& target,std::uint32_t value) {for(unsigned k=0;k<4;++k) target.push_back(static_cast<std::uint8_t>(value>>(8*k)));};
            put32(bytes,102400);put32(bytes,0x00120101);
            std::vector<std::uint8_t> payload{0xfe,5,0,0xfe,5,6};
            for(float v:{0.0f,1.0f,0.0f}) put32(payload,std::bit_cast<std::uint32_t>(v));
            payload.insert(payload.end(),{0xfe,0xfa,0xf9,0xfe,5,8,0,0xfe,0xfa,0xf7,0xfe,0xfa,0xff});
            put32(bytes,static_cast<std::uint32_t>(payload.size()));put32(bytes,0xffffffff);
            bytes.insert(bytes.end(),payload.begin(),payload.end());
            const auto asset=pool/"MATERIAL"/"generated.peak";
            {std::ofstream out(asset,std::ios::binary);out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());check(bool(out),"test material write failed");}
            auto shared=scene;auto& parent=shared.containers[0];
            parent.material_reference="MATERIAL*generated";parent.color.reset();
            auto image=render::frame(runtime::Instance(shared),pool,64,64);
            check(image.drawn==1 && image.image.rgba[center]<10 && image.image.rgba[center+1]>240,"pooled material not applied");
            shared.containers.resize(2);shared.containers[0].geometry_kind.reset();shared.containers[0].children={1};
            shared.containers[1]=c;shared.containers[1].parent=0;shared.containers[1].material_enabled=false;
            image=render::frame(runtime::Instance(shared),pool,64,64);
            check(image.image.rgba[center+1]>240,"pooled parent material not inherited");
            shared.containers[0].material_reference="MATERIAL*../generated";
            bool rejected=false;try {(void)render::frame(runtime::Instance(shared),pool,64,64);}catch(const std::runtime_error&){rejected=true;}
            check(rejected,"material traversal accepted");
            shared.containers[0].material_reference="MATERIAL*missing";
            rejected=false;try {(void)render::frame(runtime::Instance(shared),pool,64,64);}catch(const std::runtime_error&){rejected=true;}
            check(rejected,"unresolved material silently inherited");
        }
        {
            const auto pool=std::filesystem::current_path()/"queue-image-test-pool";
            std::filesystem::create_directories(pool/"IMAGE");
            const auto put32=[](auto& out,std::uint32_t v) {for(unsigned k=0;k<4;++k) out.push_back(static_cast<std::uint8_t>(v>>(8*k)));};
            for(bool rgba:{false,true}) {
                std::vector<std::uint8_t> bytes{7,0,0xce,7};
                const std::string kind="Peak_Image";bytes.insert(bytes.end(),kind.begin(),kind.end());bytes.resize(22);
                bytes.push_back('0');bytes.resize(28);put32(bytes,102400);put32(bytes,0x00120101);
                // Queue classification needs a fully defined solid texture.
                // A 1x1 source becomes a padded 2x2 allocation on the software
                // profile, whose undefined border can affect linear filtering.
                std::vector<std::uint8_t> payload{0xfe,7,0,0xfe,7,1,2,0,0,0,2,0,0,0,0xfe,0xf8,0xfe,
                    0xfe,7,2,static_cast<std::uint8_t>(rgba?8:7),0x19,0,0,0xfe,0xf8,0xfd,0xfe,7,6};
                for(unsigned pixel=0;pixel<4;++pixel) {
                    payload.insert(payload.end(),{0,255,0});if(rgba) payload.push_back(255);
                }
                payload.insert(payload.end(),{0xfe,0xf8,0xf9,0xfe,0xf8,0xff});
                put32(bytes,static_cast<std::uint32_t>(payload.size()));put32(bytes,0xffffffff);
                bytes.insert(bytes.end(),payload.begin(),payload.end());
                std::ofstream stream(pool/"IMAGE"/(rgba?"rgba.peak":"rgb.peak"),std::ios::binary);
                stream.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
                check(bool(stream),"queue image fixture write failed");
            }
            auto textured=scene;textured.containers={c,c};textured.roots={0,1};
            auto& texture=textured.containers[0];texture.texture_active=true;
            texture.color=std::array<float,4>{1,1,1,1};texture.texture_refs={"IMAGE*rgba"};
            render::FrameSelection no_aa;no_aa.line_antialias=false;
            auto result=render::frame(runtime::Instance(textured),pool,64,64,0,no_aa);
            check(result.drawn==2 && result.skipped==0 && result.image.rgba[center+1]>240,
                  "opaque RGBA texture did not enter transparent pass");
            // Azul's map camera is sampled straight from a GPU texture. There
            // is no CPU image to consult while choosing the transparent queue.
            {
                auto captured=textured;
                captured.containers[0].texture_refs.clear();
                captured.containers[0].embedded_image.emplace();
                runtime::Instance instance(captured);
                render::detail::Context context(64,64);
                if(context.driver) {
                    GLuint name=0;
                    glGenTextures(1,&name);
                    glBindTexture(GL_TEXTURE_2D,name);
                    const unsigned char green[]={0,255,0,255};
                    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,green);
                    render::FrameResources resources;
                    resources.embedded_textures[0]={name,1,1,GL_RGBA};
                    const auto frame=render::detail::frame_in_context(instance,pool,context,1,no_aa,resources);
                    glDeleteTextures(1,&name);
                    check(frame.drawn==2 && frame.skipped==0 && frame.image.rgba[center+1]>240,
                          "GPU camera texture skipped or classified as opaque without a CPU image");
                }
            }
            texture.texture_refs={"IMAGE*rgb"};
            result=render::frame(runtime::Instance(textured),pool,64,64,0,no_aa);
            check(result.drawn==2 && result.image.rgba[center]>240 && result.image.rgba[center+1]<10,
                  "RGB texture incorrectly entered transparent pass");
            textured.containers.resize(1);textured.roots={0};
            auto& picture=textured.containers[0];picture.geometry_kind=3;picture.plugin_names.clear();
            {
                auto tiled=textured;scene::FunctionPlugin plugin;plugin.name="Temo";
                plugin.container=0;plugin.stored_flag=true;
                plugin.parameters={{"no_horizontal",5,std::uint32_t(2)},
                    {"no_vertical",5,std::uint32_t(1)},{"show_tile",5,std::uint32_t(99)}};
                tiled.function_plugins={plugin};runtime::Instance instance(tiled);
                auto mapping=scene::Container::TextureState{};mapping.rotation=17;mapping.quality=2;
                instance.set_texture_mapping(0,mapping);
                render::TemoImageSession session(instance);
                check(session.update(pool).empty(),"Temo image callback failed");
                check(instance.image_size(0)==std::optional(std::array<unsigned,2>{100,200}),
                      "Temo callback lost integer image aspect");
                const auto result=instance.texture_mapping(0).value();
                check(result.x==-5 && result.y==0 && result.scale_x==2 && result.scale_y==2 &&
                      result.rotation==17 && result.quality==2,
                      "Temo callback clamp/mapping or unrelated-state preservation differs");
                instance.set_image_size(0,100,33);
                check(session.update(pool).empty() && instance.image_size(0)->at(1)==200,
                      "Temo image fallback did not rebuild geometry on repeated callback");
            }
            picture.transform.position=scene::Vec3{1000,0,0};
            result=render::frame(runtime::Instance(textured),pool,64,64);
            check(result.drawn==0 && result.skipped==0,"offscreen image geometry was not culled");
            textured.culling=false;
            result=render::frame(runtime::Instance(textured),pool,64,64);
            check(result.drawn==1,"disabled culling rejected image geometry");
            textured.culling=true;picture.transform.position=scene::Vec3{0,265,0};
            runtime::Instance resized(textured);
            result=render::frame(resized,pool,64,64);
            check(result.drawn==0,"square image unexpectedly crossed viewport edge");
            resized.set_image_size(0,1,2);
            result=render::frame(resized,pool,64,64);
            check(result.drawn==1 && result.image.rgba[(0*64+32)*4+1]>240,
                  "image bounds or drawing ignored instance-local aspect override");
            // STATISTICS GET of a picture (GEOM_IMAGE::Make_geom 0049C1B0: one quad of 4 vertices; CONTAINER::_get_statistics 00589560)
            render::FrameSelection counted;counted.measure_only=true;counted.statistics={0};
            result=render::frame(resized,pool,64,64,0,counted);
            check(result.statistics.contains(0) && result.statistics.at(0)==std::array<int,3>{1,4,1},
                  "picture statistics are not C 1 V 4, one primitive");
        }
        {
            auto source=scene;auto& node=source.containers[0];
            node.geometry_parameters={{"width",100}};
            scene::Channel width_track;scene::Keyframe a,b;
            a.time=0;a.value={100};b.time=1;b.value={300};width_track.keys={a,b};
            node.geometry_parameter_channels={{"width",3,width_track}};
            runtime::Instance animated(source);animated.seek(0.5);
            const auto animated_pixels=render::frame(animated,{},64,64).image.rgba;
            auto fixed=source;fixed.containers[0].geometry_parameter_channels.clear();
            fixed.containers[0].geometry_parameters["width"]=200;
            check(animated_pixels==render::frame(runtime::Instance(fixed),{},64,64).image.rgba,
                  "animated geometry width differs from static geometry generation");
            animated.seek(0);
            check(animated_pixels!=render::frame(animated,{},64,64).image.rgba,"geometry width animation did not alter pixels");
            node.geometry_parameter_channels.clear();
            node.geometry_parameters={{"bevel",50},{"corners",20},{"Tesselation",3}};
            node.geometry_detail_setting=0;
            const auto rounded=render::frame(runtime::Instance(source),{},64,64);
            check(rounded.drawn==1 && rounded.skipped==0 && rounded.image.rgba[center]>240,"rounded Rectangle not rendered");
            check(rounded.image.rgba!=frame.image.rgba,"rounded Rectangle still a plain quad");
            node.geometry_parameters={{"Tesselation",8}};
            const auto tess=render::frame(runtime::Instance(source),{},64,64);
            check(tess.drawn==1 && tess.skipped==0 && tess.image.rgba==frame.image.rgba,"tessellated Rectangle coverage changed");
            node.geometry_parameters["use_vertexcolors"]=1;
            auto colored=render::frame(runtime::Instance(source),{},64,64);
            check(colored.drawn==1 && colored.skipped==0 && colored.image.rgba[center+1]>240,"Rectangle vertex colors multiplied by red material");
            node.geometry_colors={{"upperleft",0xff00ff00},{"upperright",0xff00ff00},{"lowerleft",0xff00ff00},{"lowerright",0xff00ff00}};
            colored=render::frame(runtime::Instance(source),{},64,64);
            check(colored.image.rgba[center]<10 && colored.image.rgba[center+1]>240,"Rectangle packed RGBA order differs");
            node.transform.alpha=0.5f;
            node.alpha_active=true;
            colored=render::frame(runtime::Instance(source),{},64,64);
            check(colored.image.rgba[center+1]>120 && colored.image.rgba[center+1]<135,"Rectangle container alpha not applied");
            node.alpha_active=false;
            colored=render::frame(runtime::Instance(source),{},64,64);
            check(colored.image.rgba[center+1]>240,"disabled alpha still affected geometry");
            node.alpha_active=true;node.transform.alpha=0.0001f;
            colored=render::frame(runtime::Instance(source),{},64,64);
            check(colored.drawn==0 && colored.skipped==0,"near-zero alpha still submitted geometry");
            node.transform.alpha=1;node.alpha_animated=true;
            colored=render::frame(runtime::Instance(source),{},64,64);
            check(colored.drawn==1 && !colored.warnings.empty(),"stored animated alpha used without a diagnostic warning");
        }
        {
            auto source=scene;auto& node=source.containers[0];node.plugin_names={"Ring"};
            node.geometry_detail_setting=0;
            auto result=render::frame(runtime::Instance(source),{},64,64);
            unsigned red=0;for(std::size_t i=0;i<result.image.rgba.size();i+=4) if(result.image.rgba[i]>240) ++red;
            check(result.drawn==1 && result.skipped==0 && result.image.rgba[center]<20 && red>0,"Ring hole/outer area failed");
            node.geometry_parameters["InnerRadius"]=0;
            result=render::frame(runtime::Instance(source),{},64,64);
            check(result.image.rgba[center]>240,"filled Ring fan failed");
            node.geometry_parameters["Angle"]=0;
            result=render::frame(runtime::Instance(source),{},64,64);
            check(result.image.rgba[center]<20,"zero-angle Ring emitted geometry");
            node.plugin_names={"Circle"};node.geometry_parameters.clear();
            result=render::frame(runtime::Instance(source),{},64,64);
            check(result.drawn==1 && result.skipped==0 && result.image.rgba[center]>240,"Circle fan not rendered");
            node.transform.rotation=scene::Vec3{20,35,0};
            node.extrusion.emplace();node.extrusion->bevel_size=1;node.has_extrusion=true;
            for(const auto* name:{"Circle","Rectangle"}) {
                node.plugin_names={name};node.extrusion_active=false;
                const auto flat=render::frame(runtime::Instance(source),{},64,64).image.rgba;
                node.extrusion_active=true;
                result=render::frame(runtime::Instance(source),{},64,64);
                check(result.drawn==1 && !result.skipped && result.image.rgba!=flat,
                      "Circle/Rectangle extrusion rejected or flattened");
            }
            node.geometry_parameters["use_vertexcolors"]=1;
            check(render::frame(runtime::Instance(source),{},64,64).skipped==1,
                  "colored Rectangle extrusion silently dropped colors");
        }
        {
            auto polygon=scene;auto& node=polygon.containers[0];
            node.geometry_kind=6;node.plugin_names.clear();node.polygon.emplace();
            const auto square=[](float size) {
                scene::Container::Polygon::Spline s;s.style=0x80;
                for(auto xy:std::array<std::array<float,2>,4>{{{-size,-size},{size,-size},{size,size},{-size,size}}}) {
                    scene::Container::Polygon::Point p;p.position=xy;s.points.push_back(p);
                }
                return s;
            };
            node.polygon->splines={square(50)};
            auto result=render::frame(runtime::Instance(polygon),{},64,64);
            render::FrameSelection fill_only;fill_only.line_antialias=false;
            const auto rectangle_fill=render::frame(runtime::Instance(scene),{},64,64,0,fill_only);
            check(result.drawn==1 && result.skipped==0 && result.image.rgba==rectangle_fill.image.rgba,"flat polygon differs from matching rectangle fill");
            node.polygon->splines.push_back(square(20));
            result=render::frame(runtime::Instance(polygon),{},64,64);
            unsigned ring_pixels=0;
            for(unsigned x=0;x<64;++x) if(result.image.rgba[(32*64+x)*4]>240) ++ring_pixels;
            check(result.drawn==1 && result.image.rgba[center]<20 && ring_pixels>0,"polygon hole was filled or outer face absent");
            {
                auto outlined=polygon;outlined.containers[0].expert->outline=true;
                const auto edge=render::frame(runtime::Instance(outlined),{},64,64);
                check(edge.drawn==1 && !edge.skipped && edge.image.rgba!=result.image.rgba &&
                      edge.image.rgba[center]<20,"Polygon outline filled contours or hole");
                outlined.containers[0].expert->wireframe=true;
                check(render::frame(runtime::Instance(outlined),{},64,64).image.rgba==edge.image.rgba,
                      "Polygon outline-only failed to suppress tessellated wire mesh");
            }
            render::save_png(std::filesystem::current_path()/"polygon-render-test.png",result.image);
            node.has_extrusion=true;node.extrusion_active=true;
            result=render::frame(runtime::Instance(polygon),{},64,64);
            check(result.drawn==0 && result.skipped==1,"active polygon extrusion silently flattened");
            node.extrusion.emplace();node.extrusion->bevel_size=1;
            node.transform.rotation=scene::Vec3{20,35,0};
            result=render::frame(runtime::Instance(polygon),{},64,64);
            check(result.drawn==1 && result.skipped==0,"simple polygon extrusion not rendered");
            const auto extruded=result.image.rgba;
            node.extrusion->expert_mode=true;
            result=render::frame(runtime::Instance(polygon),{},64,64);
            check(result.drawn==0 && result.skipped==1,"expert extrusion silently approximated");
            node.extrusion_active=false;
            result=render::frame(runtime::Instance(polygon),{},64,64);
            check(result.drawn==1,"inactive extrusion blocked flat polygon");
            check(result.image.rgba!=extruded,"extrusion has no visible side geometry");
            node.polygon->has_animation=true;
            result=render::frame(runtime::Instance(polygon),{},64,64);
            check(result.drawn==0 && result.skipped==1,"polygon animation silently ignored");
        }
        {
            auto textured=scene;
            // A rejected reference, not merely a missing pool file: a missing file
            // draws untextured (TEXTURE::draw 668B20), so it cannot show inheritance.
            textured.containers[0].texture_refs={"IMAGE*../outside"};
            auto inactive=render::frame(runtime::Instance(textured),{},64,64);
            check(inactive.drawn==1 && inactive.image.rgba==frame.image.rgba,"inactive local texture was used");
            textured.containers[0].texture_active=true;
            textured.containers[0].geometry_active=false;
            textured.containers[0].children={1};textured.containers.push_back(c);
            textured.containers[1].parent=0;
            auto inherited=render::frame(runtime::Instance(textured),{},64,64);
            check(inherited.drawn==0 && inherited.skipped==1,"parent texture not inherited");
            textured.containers[1].texture_active=true; // empty local set replaces inherited set
            auto replaced=render::frame(runtime::Instance(textured),{},64,64);
            check(replaced.drawn==1 && replaced.image.rgba==frame.image.rgba,"local set did not replace inherited texture");
        }
        {
            auto disabled=scene;disabled.containers[0].geometry_active=false;
            auto empty=render::frame(runtime::Instance(disabled),{},64,64);
            check(empty.drawn==0 && empty.skipped==0 && empty.image.rgba[center]<20,
                  "inactive geometry was drawn or reported unsupported");
            disabled.containers.resize(2);disabled.containers[0].children={1};
            disabled.containers[1]=c;disabled.containers[1].parent=0;
            auto child=render::frame(runtime::Instance(disabled),{},64,64);
            check(child.drawn==1 && child.image.rgba[center]>240,"inactive parent geometry hid child");
            const runtime::Instance pass_instance(disabled);
            render::FrameSelection selection;selection.excluded_subtree=0;
            const auto excluded=render::frame(pass_instance,{},64,64,0,selection);
            check(excluded.drawn==0 && excluded.skipped==0,"pass exclusion failed to hide descendants");
            check(render::frame(pass_instance,{},64,64).image.rgba==child.image.rgba,
                  "pass exclusion changed subsequent frame visibility");
            disabled.containers.push_back(c);disabled.roots.push_back(2);
            const auto sibling=render::frame(runtime::Instance(disabled),{},64,64,0,selection);
            check(sibling.drawn==1 && sibling.image.rgba==frame.image.rgba,
                  "pass exclusion hid an unrelated root");
            selection.excluded_subtree=disabled.containers.size();
            bool rejected_exclusion=false;
            try {(void)render::frame(runtime::Instance(disabled),{},64,64,0,selection);}
            catch(const std::invalid_argument&) {rejected_exclusion=true;}
            check(rejected_exclusion,"invalid excluded subtree accepted");
            disabled.roots.pop_back();disabled.containers.pop_back();
            disabled.containers[0].visible=false;
            auto hidden=render::frame(runtime::Instance(disabled),{},64,64);
            check(hidden.drawn==0,"inactive container failed to hide subtree");
        }
        {
            auto selected=scene;selected.cameras.resize(3);selected.default_camera=2;
            scene::SubsceneImage dynamic_camera;
            check(render::subscene_camera_slot(dynamic_camera,2)==0,"dynamic camera constructor numbering differs");
            dynamic_camera.camera=0;
            check(render::subscene_camera_slot(dynamic_camera,2)==2,"dynamic camera zero did not select scene default");
            for(unsigned number=1;number<=16;++number) {
                dynamic_camera.camera=number;
                check(render::subscene_camera_slot(dynamic_camera,99)==number-1,"dynamic camera slot conversion differs");
            }
            dynamic_camera.camera=17;
            bool bad_dynamic_camera=false;
            try {(void)render::subscene_camera_slot(dynamic_camera,0);}catch(const std::invalid_argument&) {bad_dynamic_camera=true;}
            check(bad_dynamic_camera,"invalid dynamic camera accepted");
            dynamic_camera.camera=1;dynamic_camera.viewer=1;
            bad_dynamic_camera=false;
            try {(void)render::subscene_camera_slot(dynamic_camera,0);}catch(const std::invalid_argument&) {bad_dynamic_camera=true;}
            check(bad_dynamic_camera,"light viewer used ordinary camera selection");
            selected.cameras[0].pan=90;
            const auto correct=render::frame(runtime::Instance(selected),{},64,64);
            check(correct.image.rgba==frame.image.rgba,"default camera ignored");
            const runtime::Instance selected_instance(selected);
            render::FrameSelection selection;selection.camera=0;
            const auto alternate=render::frame(selected_instance,{},64,64,0,selection);
            auto camera_control=selected;camera_control.default_camera=0;
            check(alternate.image.rgba==render::frame(runtime::Instance(camera_control),{},64,64).image.rgba &&
                  alternate.image.rgba!=correct.image.rgba,"pass camera override ignored");
            check(render::frame(selected_instance,{},64,64).image.rgba==correct.image.rgba,
                  "pass camera override changed the default camera");
            selection.camera=15;
            check(render::frame(selected_instance,{},64,64,0,selection).image.rgba==correct.image.rgba,
                  "unserialized camera did not retain constructor defaults");
            selection.camera=16;
            bool rejected_camera=false;
            try {(void)render::frame(selected_instance,{},64,64,0,selection);}
            catch(const std::invalid_argument&) {rejected_camera=true;}
            check(rejected_camera,"invalid pass camera accepted");
            selected.cameras[2].use_external=true;
            bool rejected_external=false;
            try {(void)render::frame(runtime::Instance(selected),{},64,64);}catch(const std::runtime_error&){rejected_external=true;}
            check(rejected_external,"unsupported external camera silently rendered as ordinary");
        }
        {
            auto lit=scene;auto& node=lit.containers[0];
            node.material_lit=true;node.material_state.emplace();
            auto& material=*node.material_state;
            material.ambient={0,0,0,1};material.diffuse={1,0,0,1};
            material.specular={0,0,0,1};material.emission={0,0,0,1};
            auto& light=lit.lights[0];light.direction={0,0,-1};light.color={1,1,1};
            auto bright=render::frame(runtime::Instance(lit),{},64,64);
            check(bright.image.rgba[center]>240 && bright.image.rgba[center+1]<10,"directional diffuse light failed");
            node.geometry_parameters["use_vertexcolors"]=1;
            node.geometry_colors={{"upperleft",0xff00ff00},{"upperright",0xff00ff00},{"lowerleft",0xff00ff00},{"lowerright",0xff00ff00}};
            auto vertex_lit=render::frame(runtime::Instance(lit),{},64,64);
            check(vertex_lit.image.rgba[center]<10 && vertex_lit.image.rgba[center+1]>240,"lit vertex color did not replace ambient/diffuse material");
            node.geometry_parameters.clear();node.geometry_colors.clear();
            light.direction={0,0,1};
            auto dark=render::frame(runtime::Instance(lit),{},64,64);
            check(dark.image.rgba[center]<10,"back-facing light illuminated front normal");
            light.direction={0,0,-1};node.transform.rotation=scene::Vec3{0,180,0};
            node.expert->backside=true;
            check(render::frame(runtime::Instance(lit),{},64,64).image.rgba[center]<10,
                  "backside visibility incorrectly enabled two-sided lighting");
            node.expert->twosided_lighting=true;
            check(render::frame(runtime::Instance(lit),{},64,64).image.rgba[center]>240,
                  "two-sided lighting did not illuminate reversed normal");
            node.expert->backside=false;node.expert->mirror=1;
            check(render::frame(runtime::Instance(lit),{},64,64).image.rgba[center]<10,
                  "two-sided lighting or mirror incorrectly reversed a front-classified normal");
            node.transform.rotation=scene::Vec3{};node.expert->mirror=0;
            light.active=0;material.emission={0,1,0,1};
            auto emissive=render::frame(runtime::Instance(lit),{},64,64);
            check(emissive.image.rgba[center+1]>240,"material emission failed without lights");
            material.emission={0,0,0,1};light.active=1;light.type=1;light.position={0,0,100};
            light.constant_attenuation=2;
            auto attenuated=render::frame(runtime::Instance(lit),{},64,64);
            check(attenuated.image.rgba[center]>80 && attenuated.image.rgba[center]<140,"point-light attenuation failed");
        }
        {
            auto shaded=scene;auto& node=shaded.containers[0];
            node.geometry_parameters["use_vertexcolors"]=1;
            node.geometry_colors={{"upperleft",0xff0000ff},{"upperright",0xff00ff00},
                                  {"lowerleft",0xffff0000},{"lowerright",0xffffffff}};
            const auto sample=[&] {return render::frame(runtime::Instance(shaded),{},64,64);};
            const auto smooth=sample();node.expert->shade_model=GL_FLAT;
            const auto flat=sample();
            check(flat.drawn==1 && !flat.skipped && flat.image.rgba!=smooth.image.rgba,
                  "expert flat shading did not change vertex-color interpolation");
            // Inherit GL_FLAT from a nondrawable parent, then replace it locally.
            auto parent=node;parent.geometry_active=false;parent.children={0};
            node.parent=1;node.expert.reset();shaded.containers.push_back(parent);shaded.roots={1};
            check(sample().image.rgba==flat.image.rgba,"inherited expert flat shading ignored");
            shaded.containers[0].expert.emplace();shaded.containers[0].expert->line_antialias=false;
            check(sample().image.rgba==smooth.image.rgba,"local expert did not replace inherited flat shading");
            // Flat offscreen draw followed by a no-expert draw must reset GL_SMOOTH.
            shaded.containers[1].geometry_active=true;shaded.containers[1].transform.position=scene::Vec3{1000,0,0};
            shaded.containers[1].children.clear();shaded.containers[0].parent.reset();shaded.containers[0].expert.reset();
            shaded.roots={1,0};shaded.culling=false;
            render::FrameSelection hard;hard.line_antialias=false;
            check(render::frame(runtime::Instance(shaded),{},64,64,0,hard).image.rgba==smooth.image.rgba,
                  "flat shading leaked into following no-expert object");
        }
        {
            auto ordered=scene;auto& node=ordered.containers[0];
            node.reverse_rotation_order=true;
            // Oblique rotations verify noncommutation in the raster result.
            node.transform.rotation=scene::Vec3{45,30,60};
            const auto reverse=render::frame(runtime::Instance(ordered),{},64,64);
            node.reverse_rotation_order=false;
            const auto forward=render::frame(runtime::Instance(ordered),{},64,64);
            check(reverse.image.rgba!=forward.image.rgba,"container rotation order ignored");
            check(reverse.image.rgba[center]>240 && forward.image.rgba[center]>240,"rotation order disabled material");
        }
        {
            auto wide=scene;wide.camera_aspect=2;
            const auto from_scene=render::frame(runtime::Instance(wide),{},64,64);
            const auto from_output=render::frame(instance,{},64,64,1.7777778f);
            check(from_scene.image.rgba==from_output.image.rgba,"scene aspect and output aspect disagree");
            check(from_scene.image.rgba!=frame.image.rgba,"aspect override had no framebuffer effect");
        }
        {
            auto orthographic=scene;orthographic.cameras.emplace_back();
            auto& camera=orthographic.cameras[0];camera.projection=2;
            camera.ortho_bounds={-999,999,-100,100};
            const auto near=render::frame(runtime::Instance(orthographic),{},64,64);
            camera.position.z=15000;
            const auto far=render::frame(runtime::Instance(orthographic),{},64,64);
            check(near.image.rgba==far.image.rgba,"orthographic size changed with distance or far clip still 10000");
            check(far.image.rgba[center]>240,"ortho rectangle absent");
            camera.position.z=21000;
            const auto clipped=render::frame(runtime::Instance(orthographic),{},64,64);
            check(clipped.image.rgba[center]<20,"far clipping failed");
            camera.position.z=0.5f;
            const auto close=render::frame(runtime::Instance(orthographic),{},64,64);
            check(close.image.rgba[center]<20,"near clipping failed");
        }
        {
            auto rotated=scene;
            rotated.cameras.emplace_back();
            rotated.containers[0].geometry_parameters={{"width",160},{"height",40}};
            const auto horizontal=render::frame(runtime::Instance(rotated),{},64,64);
            const auto right=(32*64+40)*4,above=(23*64+32)*4;
            check(horizontal.image.rgba[right]>240 && horizontal.image.rgba[above]<20,"camera test baseline differs");
            rotated.cameras[0].twist=90;
            const auto vertical=render::frame(runtime::Instance(rotated),{},64,64);
            check(vertical.image.rgba[right]<20 && vertical.image.rgba[above]>240,"camera twist not applied to framebuffer");
            rotated.cameras[0].twist=0;rotated.cameras[0].pan=17;
            const auto panned=render::frame(runtime::Instance(rotated),{},64,64);
            check(panned.image.rgba[center]<20,"camera pan not applied to framebuffer");
            rotated.cameras[0].pan=0;
            rotated.cameras[0].center_x_percent=50;rotated.cameras[0].center_y_percent=50;
            const auto offset=render::frame(runtime::Instance(rotated),{},64,64);
            check(offset.image.rgba[center]<20 && offset.image.rgba[(15*64+48)*4]>240,
                  "camera principal point did not shift right/up by half of half-output");
        }
        {
            auto inherited=scene;
            inherited.containers.resize(2);
            inherited.containers[0].geometry_kind.reset();
            inherited.containers[0].children={1};
            inherited.containers[1]=c;
            inherited.containers[1].parent=0;
            inherited.containers[1].color=std::array<float,4>{0,1,0,1};
            inherited.containers[1].material_enabled=false;
            auto child=render::frame(runtime::Instance(inherited),{},64,64);
            check(child.image.rgba[center]>240 && child.image.rgba[center+1]<10,"disabled child material did not inherit red");
            inherited.containers[1].material_enabled=true;
            child=render::frame(runtime::Instance(inherited),{},64,64);
            check(child.image.rgba[center]<10 && child.image.rgba[center+1]>240,"enabled child material did not override green");
        }
        {
            scene::Container::TextureState s;s.type=2;
            auto uv=surface::coordinates(s,0.2,0.8,0,0,0.5);
            check(std::abs(uv[0]-0.2)<1e-6 && std::abs(uv[1]-0.8)<1e-6,"UV identity differs");
            s.type=1;
            uv=surface::coordinates(s,0,0,50,25,0.5);
            check(uv[0]==1 && uv[1]==1,"object-linear aspect differs");
            s.type=2;s.x=1;s.center_y=2;s.rotation=90;s.scale_y=2;
            uv=surface::coordinates(s,0.7,0.5,0,0,1);
            check(std::abs(uv[0]-0.5)<1e-6 && std::abs(uv[1]-0.75)<1e-6,"mapping transform order differs");
            s.rotation_x=70;s.rotation_y=-25;
            auto rotated=surface::coordinates(s,0.7,0.5,0,0,1,50);
            check(rotated==uv,"explicit UV mapping incorrectly used object-plane rotations");
            s={};s.type=1;s.rotation_x=90;s.rotation_y=-90;
            rotated=surface::coordinates(s,0,0,17,31,1,25);
            check(std::abs(rotated[0]-0.25)<1e-6 && std::abs(rotated[1]-0.75)<1e-6,
                  "object-plane rotations omitted depth or used wrong axis/sign");
            s.rotation_x=60;s.rotation_y=60;
            rotated=surface::coordinates(s,0,0,50,50,1);
            check(std::abs(rotated[0]-0.75)<1e-6 && std::abs(rotated[1]-0.75)<1e-6,
                  "independent object planes were composed as a 3D rotation");
            s.scale_x=0;
            bool invalid=false;
            try {(void)surface::coordinates(s,0,0,0,0,1);}catch(const std::invalid_argument&){invalid=true;}
            check(invalid,"zero texture scale accepted");
            runtime::PictureGeometry picture;picture.original={3,5};picture.select_optimization(false,false);
            s={};s.type=2;
            uv=surface::coordinates(s,1,1,0,0,5.0/3,0,picture);
            check(std::abs(uv[0]-0.75)<1e-6 && std::abs(uv[1]-0.625)<1e-6,
                  "padded UV endpoint did not stop at original upload extent");
            uv=surface::coordinates(s,0,0,0,0,5.0/3,0,picture);
            check(std::abs(uv[0])<1e-6 && std::abs(uv[1])<1e-6,"padded UV origin shifted");
            s.type=1;
            uv=surface::coordinates(s,0,0,50,250.0/3,5.0/3,0,picture);
            check(std::abs(uv[0]-0.75)<1e-6 && std::abs(uv[1]-0.625)<1e-6,"padded object mapping differs");
            picture={};picture.stored_scale={2,-3};s={};s.type=2;
            uv=surface::coordinates(s,0.2,0.8,0,0,1,0,picture);
            check(std::abs(uv[0]-0.1)<1e-6 && std::abs(uv[1]-(1-0.8/3))<1e-6,
                  "signed picture Y offset lost absolute-value branch");
            s.rotation=90;s.x=2;s.y=-1;s.scale_x=2;s.scale_y=0.5;s.center_x=1;s.center_y=-2;
            uv=surface::coordinates(s,0.2,0.8,0,0,1,0,picture,2);
            // Translated short-domain input=(-0.8,0.2), rotated=(-0.2,-0.8).
            check(std::abs(uv[0]-0.55)<1e-6 && std::abs(uv[1]-(0.3+0.8/1.5))<1e-6,
                  "picture metadata/authored transform/draw-scale composition differs");
        }
        c.transform.center=scene::Vec3{120,0,0};
        const auto moved=render::frame(runtime::Instance(scene),{},64,64);
        check(moved.image.rgba[center]<20,"center must translate geometry after scale");
        const auto path=std::filesystem::current_path()/"render-test.png";
        render::save_png(path,frame.image);
        std::ifstream input(path,std::ios::binary);unsigned char signature[8]{};
        input.read(reinterpret_cast<char*>(signature),8);
        check(signature[0]==137 && signature[1]=='P' && signature[2]=='N' && signature[3]=='G',"invalid PNG signature");
        std::cout << "Native image/OpenGL/PNG tests passed (" << frame.driver << ")\n";
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
