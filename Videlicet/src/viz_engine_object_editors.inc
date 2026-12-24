// Included in the body of Engine::Impl (src/viz_engine.cpp): the windows of the FONT / GEOM / IMAGE / MATERIAL editors that EDITOR CREATE makes for pool objects and materials
// (docs/ARTIST_GL.md). The editor's commands are in src/object_editor_command.cpp, the drawing in VidelicetArtist's src/artist_gl.cpp (EngineOptions::editor_graphics) (the OpenGL calls of GEOM_EDITOR::redraw 004B3550,
// FONT_EDITOR::redraw 0047D0F0, IMAGE_EDITOR::redraw 005CE490 and MATERIAL_EDITOR::redraw 005DC3D0).
    std::map<std::string,std::shared_ptr<const render::Font>> editor_fonts;           // by pool location
    std::map<std::string,std::shared_ptr<const scene::Scene>> editor_geometries;      // by pool location
    std::map<std::string,int> font_resolution;                                        // Fonts::fd.RES of a font: what the last frame of its editor set (Fonts::Set_Resolution)
    std::map<int,int> object_editor_changed;                                          // editor id -> the image's `changed` of its last frame
    std::map<int,std::string> material_seen;                                          // editor id -> the material parameters of its last frame
    // root_get_object_for_location of FONT* / GEOM* / IMAGE*: the object when the pool has it, loaded on demand (Pool::get_object_for_location)
    std::optional<std::string> find_pool_object(const std::string& object) {
        const auto star=object.find('*');
        if(star==std::string::npos) return std::nullopt;
        const std::string pool=object.substr(0,star),location=object.substr(star+1);
        if((pool!="FONT" && pool!="GEOM" && pool!="IMAGE") || location.empty()) return std::nullopt;
        auto& store=store_of(pool,pool_directory(pool));
        if(!PoolStore::valid_location(location) || !store.object_exists(location)) return std::nullopt;
        if(pool=="IMAGE") {
            if(!loaded_images.count(location)) loaded_images[location]=read_image_header(*store.object_file(location));
            if(!loaded_images[location].readable) return std::nullopt;
        }
        loaded_pool_objects[pool].insert(location);
        return object;
    }
    std::optional<unsigned> pool_image_format(const std::string& object) {
        if(object.rfind("IMAGE*",0)!=0) return std::nullopt;
        const auto found=loaded_images.find(object.substr(6));
        if(found==loaded_images.end() || !found->second.readable) return std::nullopt;
        return found->second.format;
    }
    std::shared_ptr<const render::Font> editor_font(const std::string& location) {
        auto& slot=editor_fonts[location];
        if(!slot) {
            const auto file=store_of("FONT","font").object_file(location);
            if(!file) throw std::runtime_error("font <"+location+"> not found");
            slot=render::load_font_file(*file);
        }
        return slot;
    }
    std::shared_ptr<const scene::Scene> editor_geometry(const std::string& location) {
        auto& slot=editor_geometries[location];
        if(!slot) {
            const auto path=store_of("GEOM","geom").object_file(location);
            if(!path) throw std::runtime_error("geometry <"+location+"> not found");
            const auto file=peak::load(*path);
            slot=std::make_shared<const scene::Scene>(scene::read_group_geometry(file,peak::parse_tags(file.payload)));
        }
        return slot;
    }
    // SceneConfig::subtree_probe: `<container>*BOUNDING_BOX GET` / `*STATISTICS GET` (CONTAINER::command 0057B9D0) of a subtree with an active geometry. The renderer measures the
    // subtree (FrameSelection::measure = CONTAINER::calculate_bounding_box 0058AB30, ::statistics = CONTAINER::get_statistics 0058A290) on the editor's render model; the size is
    // computed as get_bounding_box_gui_style 0057B6F0 does, with the container's world matrix.
    std::optional<scene_edit::SceneConfig::SubtreeProbe> subtree_probe(const std::string& location,std::uint32_t number,bool statistics) {
        auto* scene=find_scene(location);
        if(!scene || !scene->edit) return std::nullopt;
        try {
            const runtime::Instance* instance=editor_instance(*scene);
            const auto rows=scene->edit->viewport_containers();
            std::size_t row=rows.size();
            for(std::size_t i=0;i<rows.size();++i) if(rows[i].number==number) row=i;
            if(row>=rows.size()) return std::nullopt;
            const auto& source=instance->source();
            std::size_t index=source.containers.size(),next=0;
            for(std::size_t i=0;i<source.containers.size();++i) {
                if(source.containers[i].in_geometry) continue;
                if(next++==row) {index=i;break;}
            }
            if(index>=source.containers.size()) return std::nullopt;
            render::FrameSelection selection;
            selection.measure={index};
            if(statistics) selection.statistics={index};
            selection.measure_only=true;
            render::RenderSession session;
            const auto result=session.render(*instance,options.pool,8,8,0,selection);
            for(const auto& warning:result.warnings) if(warning.find("measurement")!=std::string::npos) {log.push_back("subtree of container "+std::to_string(number)+": "+warning);return std::nullopt;}
            scene_edit::SceneConfig::SubtreeProbe probe;
            if(statistics) {
                const auto found=result.statistics.find(index);
                if(found==result.statistics.end()) {
                    const auto why=result.statistics_unsupported.find(index);
                    log.push_back("subtree of container "+std::to_string(number)+": statistics: "+(why==result.statistics_unsupported.end()?std::string("not counted"):why->second));
                    return std::nullopt;
                }
                probe.statistics=found->second;
                return probe;
            }
            const auto found=result.measured.find(index);
            if(found==result.measured.end()) return probe;   // no extent: the native "0 0 0 0 0 0 0 0 0"
            const auto& b=found->second;
            const auto matrix=viewport::container_matrix(rows,row);
            const auto transform=[&](double x,double y,double z) {
                return std::array<double,3>{matrix[0]*x+matrix[4]*y+matrix[8]*z+matrix[12],matrix[1]*x+matrix[5]*y+matrix[9]*z+matrix[13],matrix[2]*x+matrix[6]*y+matrix[10]*z+matrix[14]};
            };
            const auto distance=[](const std::array<double,3>& p,const std::array<double,3>& q) {
                const float dx=float(p[0]-q[0]),dy=float(p[1]-q[1]),dz=float(p[2]-q[2]);
                return float(std::sqrt(double(dx*dx+dy*dy+dz*dz)));
            };
            // the three corners of the box at its high z: (hx, hy), (lx, hy), (hx, ly); the depth from (hx, hy, lz)
            const auto p0=transform(b[3],b[4],b[5]),p1=transform(b[0],b[4],b[5]),p2=transform(b[3],b[1],b[5]);
            probe.bounding_box=std::array<float,9>{b[0],b[1],b[2],b[3],b[4],b[5],distance(p0,p1),distance(p0,p2),0.0f};
            if(b[5]!=b[2]) (*probe.bounding_box)[8]=distance(p0,transform(b[3],b[4],b[2]));
            return probe;
        } catch(const std::exception& e) {
            log.push_back("subtree of container "+std::to_string(number)+": "+e.what());
            return std::nullopt;
        }
    }
    // SceneConfig::screen_probe: TRANSFORMATION::get_screen_data 00674790's inputs for one container of the editor's render model, projected at the output size
    // (VID_output_size, the viewport the original projects into), from the renderer's FrameSelection::screen_data.
    std::optional<scene_edit::SceneConfig::ScreenProbe> screen_probe(const std::string& location,std::uint32_t number,int width,int height) {
        auto* scene=find_scene(location);
        if(!scene || !scene->edit) return std::nullopt;
        try {
            const runtime::Instance* instance=editor_instance(*scene);
            const auto rows=scene->edit->viewport_containers();
            std::size_t row=rows.size();
            for(std::size_t i=0;i<rows.size();++i) if(rows[i].number==number) row=i;
            if(row>=rows.size()) return std::nullopt;
            const auto& source=instance->source();
            std::size_t index=source.containers.size(),next=0;
            for(std::size_t i=0;i<source.containers.size();++i) {
                if(source.containers[i].in_geometry) continue;
                if(next++==row) {index=i;break;}
            }
            if(index>=source.containers.size()) return std::nullopt;
            if(width<1 || height<1) return std::nullopt;
            const std::pair<int,int> output{width,height};
            render::FrameSelection selection;
            selection.screen_data={index};
            selection.readback=false;
            selection.measure_only=true;
            render::RenderSession session;
            const auto result=session.render(*instance,options.pool,unsigned(output.first),unsigned(output.second),0,selection);
            const auto found=result.screen_corners.find(index);
            if(found==result.screen_corners.end()) {
                for(const auto& warning:result.warnings) log.push_back("screen data of container "+std::to_string(number)+": "+warning);
                return std::nullopt;
            }
            scene_edit::SceneConfig::ScreenProbe probe;
            probe.corner=found->second.corner;
            probe.origin=found->second.origin;
            probe.parent_world=found->second.parent_world;
            probe.projection=found->second.projection;
            probe.texture_size=found->second.texture_size;
            probe.text=found->second.text;
            probe.no_font=found->second.no_font;
            return probe;
        } catch(const std::exception& e) {
            log.push_back("screen data of container "+std::to_string(number)+": "+e.what());
            return std::nullopt;
        }
    }
    // SceneConfig::picture_probe: the loaded picture of a pool image (the texture's `IMAGE*<location>`)
    std::optional<scene_edit::SceneConfig::PictureProbe> picture_probe(const std::string& name) {
        if(name.rfind("IMAGE*",0)!=0) return std::nullopt;
        const auto location=name.substr(6);
        try {
            scene_edit::SceneConfig::PictureProbe probe;
            const auto loaded=loaded_images.find(location);
            std::shared_ptr<runtime::StillPicture> picture;
            if(loaded!=loaded_images.end() && loaded->second.picture) picture=loaded->second.picture;
            else {
                const auto file=store_of("IMAGE","image").object_file(location);
                if(!file) return std::nullopt;
                std::ifstream in(*file,std::ios::binary);
                const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
                picture=render::picture_from_peak(peak::load(bytes));
            }
            probe.width=picture->original().width();
            probe.height=picture->original().height();
            probe.compression_locked=picture->compression_level()!=4;   // 5BB440: an explicit compression mode other than 4 locks later overrides
            return probe;   // texture_bytes stays absent: only a frame the engine drew defines the texture
        } catch(const std::exception&) {return std::nullopt;}
    }
    // the material an editor shows as the sphere's parameters: `Material::command DATA GET` answers ambient, diffuse, specular, emission (rgb each), shininess / 1.28, alpha * 100, enlighted
    std::optional<editor_graphics::MaterialSpec> editor_material(const std::string& object) {
        std::string text;
        try {
            if(object.rfind("MATERIAL*",0)==0) {
                auto* material=find_pool_material(object.substr(9));
                if(!material) return std::nullopt;
                text=material->holder->execute(std::string("SCENE*")+holder_scene+"*TREE*1*MATERIAL*DATA GET");
            } else {
                static const std::string tree="*TREE*";
                const auto at=object.find(tree);
                if(object.rfind("SCENE*",0)!=0 || at==std::string::npos) return std::nullopt;
                auto* scene=find_scene(object.substr(6,at-6));
                if(!scene || !scene->edit) return std::nullopt;
                text=scene->edit->execute(object+"*DATA GET");
            }
        } catch(const std::exception&) {return std::nullopt;}
        std::istringstream in(text);
        std::array<double,15> v{};
        for(auto& value:v) if(!(in>>value)) return std::nullopt;
        editor_graphics::MaterialSpec spec;
        for(std::size_t i=0;i<3;++i) {
            spec.ambient[i]=float(v[i]);spec.diffuse[i]=float(v[3+i]);spec.specular[i]=float(v[6+i]);spec.emission[i]=float(v[9+i]);
        }
        spec.shininess=float(v[12]*1.28);spec.alpha=float(v[13]/100.0);spec.enlighted=v[14]!=0;
        return spec;
    }
    void redraw_object_editor(EditorState& editor,std::vector<Engine::EditorFrame>& frames) {
        if(!editor.window || !editor.visible || editor.width<2 || editor.height<2 || editor.object.empty()) return;
        if(options.editor_windows.visible && !options.editor_windows.visible(editor.window)) return;  // stays dirty: drawn when it is shown
        auto& v=editor.view_state;
        const unsigned width=unsigned(editor.width),height=unsigned(editor.height);
        const auto star=editor.object.find('*');
        const std::string location=star==std::string::npos?std::string():editor.object.substr(star+1);
        int image_changed=-1;
        if(editor.type=="IMAGE") {
            const auto found=loaded_images.find(location);
            if(found!=loaded_images.end()) image_changed=found->second.changed;
            const auto seen=object_editor_changed.find(editor.id);
            if(!editor.dirty && seen!=object_editor_changed.end() && seen->second==image_changed) return;
        } else if(editor.type=="MATERIAL") {
            // MATERIAL_EDITOR::update redraws when the material changed (object->changed > object_changed[6]): the parameters are compared with the last frame's
            const auto spec=editor_material(editor.object);
            if(!spec) return;
            std::ostringstream text;
            for(const auto* part:{&spec->ambient,&spec->diffuse,&spec->emission,&spec->specular}) for(const float value:*part) text<<value<<' ';
            text<<spec->shininess<<' '<<spec->alpha<<' '<<spec->enlighted;
            std::string signature=text.str();
            auto& seen=material_seen[editor.id];
            if(!editor.dirty && seen==signature) return;
            seen=std::move(signature);
        } else if(!editor.dirty) return;
        const auto& graphics=options.editor_graphics;  // the editor's drawing (EngineOptions::editor_graphics): a window without it stays undrawn
        const bool drawable=editor.type=="FONT"?bool(graphics.font_editor_frame):editor.type=="GEOM"?bool(graphics.geometry_editor_frame):
                            editor.type=="IMAGE"?bool(graphics.image_editor_frame):editor.type=="MATERIAL"?bool(graphics.material_editor_frame):false;
        if(!drawable) return;
        try {
            render::Image image;
            std::vector<std::string> warnings;
            if(editor.type=="FONT") {
                font_resolution[location]=std::clamp(v.resolution,0,5);
                image=graphics.font_editor_frame(*editor_font(location),v.resolution,v.text,v.draw_mode,width,height);
            } else if(editor.type=="GEOM") {
                editor_graphics::GeometryEditorView view;
                view.trans_x=v.trans_x;view.trans_y=v.trans_y;view.trans_z=v.trans_z;view.rotation=v.rotation;
                image=graphics.geometry_editor_frame(*editor_geometry(location),options.pool,width,height,view,&warnings);
            } else if(editor.type=="IMAGE") {
                const auto found=loaded_images.find(location);
                if(found==loaded_images.end() || !found->second.picture) return;
                const auto& original=found->second.picture->original();
                if(v.image_view==0) v.image_view=original.format()==0x1906?2:1;   // IMAGE_EDITOR::set_object: 2 - (format != ALPHA)
                editor_graphics::ImageEditorView view;
                view.view=v.image_view;view.zoom=v.image_zoom;view.mode=v.image_mode;
                view.crop_left=v.crop_left;view.crop_right=v.crop_right;view.crop_top=v.crop_top;view.crop_bottom=v.crop_bottom;
                view.scale_x=v.scale_x;view.scale_y=v.scale_y;view.stretch_x=v.stretch_x;view.stretch_y=v.stretch_y;view.stipple=v.stipple;
                editor_graphics::ImagePixels pixels{original.width(),original.height(),original.format(),nullptr};
                std::span<const std::uint8_t> data;
                if(original.has_data()) {data=original.pixels();pixels.data=data.data();}
                image=graphics.image_editor_frame(pixels,view,width,height);
                v.stipple=view.stipple;v.x1=view.x1;v.y1=view.y1;v.x2=view.x2;v.y2=view.y2;v.lower_left_x=view.lower_left_x;v.lower_left_y=view.lower_left_y;
            } else if(editor.type=="MATERIAL") {
                const auto spec=editor_material(editor.object);
                if(!spec) return;
                image=graphics.material_editor_frame(*spec,width,height);
            } else return;
            for(const auto& w:warnings) log.push_back("editor "+std::to_string(editor.id)+": "+w);
            frames.push_back({editor.window,editor.id,std::move(image)});
        } catch(const std::exception& e) {
            log.push_back("editor "+std::to_string(editor.id)+" window: "+e.what());
        }
        editor.dirty=false;
        if(editor.type=="IMAGE") object_editor_changed[editor.id]=image_changed;
    }
    // The mouse of the GEOM_EDITOR (OnLButtonDown / OnMButtonDown / OnRButtonDown 004B3490 / 004B34C0 / 004B34F0, OnMouseMove 004B3380, OnXButtonUp 004B3520) and of the IMAGE_EDITOR
    // (OnLButtonDown 005CD870, OnMouseMove 005CD0F0, OnLButtonUp 005CDB40). The window procedure passes the y coordinate as height - y (OCS::WindowProc 006C3160).
    bool object_editor_input(EditorState& editor,const viewport::Event& event) {
        using Kind=viewport::Event::Kind;
        auto& v=editor.view_state;
        const int x=event.x,y=editor.height-event.y;
        if(editor.type=="GEOM") {
            if(event.kind==Kind::button_down) {
                v.action=(event.flags&0x10u)?2:(event.flags&0x2u)?3:1;   // middle button 2, right 3, left 1
                v.old_x=x;v.old_y=y;
                return true;
            }
            if(event.kind==Kind::button_up) {v.action=0;return true;}
            if(event.kind!=Kind::move || v.action==0) return false;
            if(v.action==1) {
                v.trans_x=float(double(x-v.old_x)/200.0+v.trans_x);
                v.trans_y=float(double(y-v.old_y)/200.0+v.trans_y);
            } else if(v.action==3) {
                v.trans_z=float(double(x-v.old_x)/200.0+v.trans_z);
            } else {
                editor_graphics::Trackball ball;
                ball.rvec=v.rvec;ball.m=v.rotation;
                ball.set_editor_size(editor.width,editor.height);   // GEOM_EDITOR::OnSize
                ball.set_mouse_movement(v.old_x,v.old_y,x,y);
                v.rvec=ball.rvec;v.rotation=ball.m;
            }
            editor.dirty=true;
            v.old_x=x;v.old_y=y;
            return true;
        }
        if(editor.type!="IMAGE") return false;
        if(event.kind==Kind::button_up) {v.handle=-1;return true;}
        const auto near=[](int a,int b) {return a>=b-3 && a<=b+3;};
        if(event.kind==Kind::button_down) {
            // the handle under the point: the corners first, then the edges, then (crop only) the inside
            const bool corner_tl=near(x,v.x1) && near(y,v.y2) && v.image_mode!=1,corner_tr=near(x,v.x2) && near(y,v.y2) && v.image_mode!=1;
            const bool corner_bl=near(x,v.x1) && near(y,v.y1) && v.image_mode!=1,corner_br=near(x,v.x2) && near(y,v.y1) && v.image_mode!=1;
            if(corner_tl) v.handle=5;
            else if(corner_tr) v.handle=6;
            else if(corner_bl) v.handle=7;
            else if(corner_br) v.handle=8;
            else if(near(x,v.x1) && y>v.y1 && y<v.y2) v.handle=0;
            else if(near(x,v.x2) && y>v.y1 && y<v.y2) v.handle=1;
            else if(near(y,v.y1) && x>v.x1 && x<v.x2) v.handle=3;
            else if(near(y,v.y2) && x>v.x1 && x<v.x2) v.handle=2;
            else if(v.image_mode==3 && x>v.x1 && x<v.x2 && y>v.y1 && y<v.y2) v.handle=4;
            else v.handle=-1;
            v.old_x=x;v.old_y=y;
            return true;
        }
        if(event.kind!=Kind::move || v.handle==-1) return false;
        const auto found=loaded_images.find(editor.object.substr(editor.object.find('*')+1));
        if(found==loaded_images.end()) return false;
        const int object_width=int(found->second.width),object_height=int(found->second.height);
        const int dx=x-v.old_x,dy=y-v.old_y,h=v.handle;
        const std::string head="EDITOR*"+std::to_string(editor.id);
        if(v.image_mode==1) {   // SCALE: the aspect of the picture is kept
            const int old_x=v.scale_x,old_y=v.scale_y;
            if(h==2) {v.scale_y+=2*dy;v.scale_x=int(float(object_width)/float(object_height)*float(v.scale_y));}
            else if(h==3) {v.scale_y+=-2*dy;v.scale_x=int(float(object_width)/float(object_height)*float(v.scale_y));}
            else {
                if(h!=0) v.scale_x+=2*dx; else v.scale_x+=-2*dx;
                v.scale_y=int(float(object_height)/float(object_width)*float(v.scale_x));
            }
            if(v.scale_x<2 || v.scale_y<2 || v.scale_x>2048 || v.scale_y>2048) {v.scale_x=old_x;v.scale_y=old_y;return true;}   // no redraw, no new old point
            gui_push(head+" SCALE "+std::to_string(v.scale_x)+" "+std::to_string(v.scale_y));
        } else if(v.image_mode==2) {   // STRETCH
            const int old_x=v.stretch_x,old_y=v.stretch_y;
            if(h==5) {v.stretch_x+=-2*dx;v.stretch_y+=2*dy;}
            else if(h==6) {v.stretch_x+=2*dx;v.stretch_y+=2*dy;}
            else if(h==7) {v.stretch_x+=-2*dx;v.stretch_y+=-2*dy;}
            else if(h==8) {v.stretch_x+=2*dx;v.stretch_y+=-2*dy;}
            else if(h==2) v.stretch_y+=2*dy;
            else if(h==3) v.stretch_y+=-2*dy;
            else if(h==0) v.stretch_x+=-2*dx;
            else v.stretch_x+=2*dx;
            if(v.stretch_x>=2 && v.stretch_y>=2 && v.stretch_x<=2048 && v.stretch_y<=2048) gui_push(head+" STRETCH "+std::to_string(v.stretch_x)+" "+std::to_string(v.stretch_y));
            else {v.stretch_x=old_x;v.stretch_y=old_y;}
        } else if(v.image_mode==3) {   // CROP
            const int l=v.crop_left,r=v.crop_right,t=v.crop_top,b=v.crop_bottom;
            switch(h) {
                case 0: v.crop_left+=dx;break;
                case 1: v.crop_right-=dx;break;
                case 2: v.crop_top-=dy;break;
                case 3: v.crop_bottom+=dy;break;
                case 4: v.crop_top-=dy;v.crop_bottom+=dy;v.crop_left+=dx;v.crop_right-=dx;break;
                case 5: v.crop_left+=dx;v.crop_top-=dy;break;
                case 6: v.crop_right-=dx;v.crop_top-=dy;break;
                case 7: v.crop_left+=dx;v.crop_bottom+=dy;break;
                case 8: v.crop_right-=dx;v.crop_bottom+=dy;break;
                default: break;
            }
            if(v.crop_bottom+v.crop_top<=object_height && v.crop_right+v.crop_left<=object_width &&
               object_height-v.crop_bottom-v.crop_top<=2048 && object_width-v.crop_right-v.crop_left<=2048)
                gui_push(head+" CROP "+std::to_string(v.crop_left)+" "+std::to_string(v.crop_right)+" "+std::to_string(v.crop_top)+" "+std::to_string(v.crop_bottom));
            else {v.crop_left=l;v.crop_right=r;v.crop_top=t;v.crop_bottom=b;}
        }
        editor.dirty=true;
        v.old_x=x;v.old_y=y;
        return true;
    }
