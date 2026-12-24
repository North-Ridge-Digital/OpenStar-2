// TRANSFORMATION SCREEN_SIZE (TRANSFORMATION::command 6767B0, get_screen_data 674790, set_screen_size 676210).
// The rules on hand-made corners, then the HD unit's AchesPainsIndex_HD_2013, whose action key runs `THIS_SCENE*TREE*$SponsorLogo*TRANSFORMATION*SCREEN_SIZE RESET`:
// after RESET the logo's screen rectangle has the size of its texture image (output pixels).
// Arguments: <HD pool> <HD VIZ.cfg>; the engine part exits 77 when the HD unit is not mounted (after the pure checks pass).
#include "videlicet/font.hpp"
#include "videlicet/image_reference.hpp"
#include "videlicet/screen_size.hpp"
#include "videlicet/viz_engine.hpp"
#include <cmath>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace videlicet;
namespace {
void require(bool ok,const std::string& what) {if(!ok) throw std::runtime_error(what);}
void close(double a,double b,double tolerance,const std::string& what) {
    if(!(std::fabs(a-b)<=tolerance)) throw std::runtime_error(what+": got "+std::to_string(a)+" wanted "+std::to_string(b));
}

void test_rules() {
    // corners: rtf, rbf, lbf, ltf of a 200 x 100 rectangle at (100,50)..(300,150)
    const std::array<std::array<float,3>,4> box{{{300,150,0.5f},{300,50,0.5f},{100,50,0.5f},{100,150,0.5f}}};
    const auto size=runtime::screen_size(box);
    require(size.ok,"an axis-aligned rectangle");
    close(size.x,200,1e-4,"size x is |c3.x - c0.x|");
    close(size.y,100,1e-4,"size y is |c1.y - c0.y|");
    auto skew=box;skew[1][0]+=0.6f;  // corner 1 leaves the x of corner 0 by more than half a pixel
    require(!runtime::screen_size(skew).ok,"a rotated rectangle fails");
    skew=box;skew[1][0]+=0.4f;
    require(runtime::screen_size(skew).ok,"within half a pixel");
    skew=box;skew[3][1]+=0.6f;
    require(!runtime::screen_size(skew).ok,"corner 3 leaves the y of corner 0");
    const auto scaling=runtime::screen_size_scaling({2,3,4},size,100,300);
    require(scaling.has_value(),"scaling");
    close((*scaling)[0],1,1e-6,"x scaled by 100/200");
    close((*scaling)[1],9,1e-6,"y scaled by 300/100");
    close((*scaling)[2],4,0,"z unchanged");
    require(!runtime::screen_size_scaling({1,1,1},runtime::screen_size(skew),1,1),"no change without a rectangle");
    // set_screen_size 676210: a text geometry scales x by the y factor as well
    const auto text=runtime::screen_size_scaling({2,3,4},size,100,300,true);
    require(text.has_value(),"text scaling");
    close((*text)[0],6,1e-6,"text x scaled by 300/100");
    close((*text)[1],9,1e-6,"text y scaled by 300/100");
}

// get_screen_data 674790 (positions, bForce), Vertex3D::unproject 4C5010 and set_screen_position 675F90 on hand-made inputs.
void test_screen_data_rules() {
    const std::array<std::array<float,3>,4> box{{{300,150,0.5f},{300,50,0.5f},{100,50,0.5f},{100,150,0.25f}}};
    const std::array<float,3> origin{11,22,0.75f};
    auto d=runtime::screen_data(box,origin,false,false,480,false);
    require(d.ok && d.written,"a rectangle");
    close(d.pos_x,100,0,"not forced: x of the left top corner (corner 3)");
    close(d.pos_y,480-150,0,"y of corner 3, counted from the top of the output");
    close(d.pos_z,0.25,0,"z of corner 3");
    close(d.size_x,200,0,"size x");close(d.size_y,100,0,"size y");
    auto skew=box;skew[1][0]+=0.6f;
    d=runtime::screen_data(skew,origin,false,false,480,false);
    require(!d.ok && d.written,"not a rectangle: fails, writing");
    close(d.pos_x,0,0,"failing: x 0");close(d.pos_y,480,0,"failing: y is the output height");close(d.size_x,0,0,"failing: size 0");
    d=runtime::screen_data(skew,origin,false,false,480,true);
    require(d.ok,"forced: any box");
    close(d.size_x,200.6,1e-4,"forced: the extent in x");close(d.size_y,100,1e-4,"forced: the extent in y");
    close(d.pos_x,200.3,1e-4,"forced: the centre in x");close(d.pos_y,480-100,1e-4,"forced: the centre in y, from the top");
    // the running maximum starts at -1: a box left of the window keeps -1 as its right edge
    const std::array<std::array<float,3>,4> left{{{-10,20,0},{-10,10,0},{-30,10,0},{-30,20,0}}};
    d=runtime::screen_data(left,origin,false,false,480,true);
    close(d.size_x,29,1e-5,"forced: max x stays -1 (-1 - -30)");
    // a text geometry: the position is the projected origin; without a font nothing is written
    d=runtime::screen_data(box,origin,true,false,480,false);
    close(d.pos_x,11,0,"text: origin x");close(d.pos_y,480-22,0,"text: origin y from the top");close(d.pos_z,0.75,0,"text: origin z");
    close(d.size_x,200,0,"text: the box size");
    d=runtime::screen_data(box,origin,true,true,480,false);
    require(!d.ok && !d.written,"text without a font: returns before writing");

    // a perspective camera as a new scene's (fov 45, 720 x 576, eye at z 500) and a parent moved by (10, 0, 0)
    const float f=2.4142135f,aspect=720.0f/576.0f,n=0.1f,far_clip=2000.0f;
    std::array<float,16> projection{f/aspect,0,0,0, 0,f,0,0, 0,0,(far_clip+n)/(n-far_clip),-1, 0,0,2*far_clip*n/(n-far_clip),0};
    projection[14]+=projection[10]*-500.0f;projection[15]+=-1.0f*-500.0f;  // P * translate(0, 0, -500)
    const std::array<float,16> parent{1,0,0,0, 0,1,0,0, 0,0,1,0, 10,0,0,1};
    const auto project=[&](float x,float y,float z) {  // Vertex3D::project 4C4300 of parent * (x y z)
        const float wx=x+10,wy=y,wz=z;
        float clip[4];
        for(int r=0;r<4;++r) clip[r]=projection[r]*wx+projection[4+r]*wy+projection[8+r]*wz+projection[12+r];
        return std::array<float,3>{clip[0]/clip[3]*360+360,clip[1]/clip[3]*288+288,(clip[2]/clip[3]+1)*0.5f};
    };
    const auto p=project(3,4,5);
    const auto back=runtime::unproject({p[0],p[1],p[2]},parent,projection,720,576);
    require(back.has_value(),"unproject");
    close((*back)[0],3,1e-2,"unproject x");close((*back)[1],4,1e-2,"unproject y");close((*back)[2],5,0.5,"unproject z (float depth)");
    require(!runtime::unproject({1,1,0.5},parent,std::array<float,16>{},720,576),"a singular matrix: no result");
    // set_screen_position: the container moves so that its left top corner lands on the target, at the same depth
    const std::array<std::array<float,3>,4> at{{p,p,p,p}};
    const auto current=runtime::screen_data(at,origin,false,false,576,false);
    const auto delta=runtime::screen_position_delta(current,400,300,parent,projection,720,576);
    require(delta.has_value(),"a delta");
    const auto moved=project(3+(*delta)[0],4+(*delta)[1],5+(*delta)[2]);
    close(moved[0],400,0.05,"moved: x on the target");close(576-moved[1],300,0.05,"moved: y on the target, from the top");
    close((*delta)[2],0,0.5,"same depth: no z move for a camera looking down z");
    require(!runtime::screen_position_delta(runtime::screen_data(skew,origin,false,false,576,false),1,1,parent,projection,720,576),
            "no move when get_screen_data fails");
}

std::pair<double,double> sizes(const std::string& answer) {
    std::istringstream in(answer.substr(answer.find(' ')+1));
    double x=0,y=0;int ok=0;in>>x>>y>>ok;
    if(!ok) throw std::runtime_error("SCREEN_SIZE GET failed: "+answer);
    return {x,y};
}

int test_hd(const std::filesystem::path& pool,const std::filesystem::path& cfg) {
    const auto scene=pool/"scene"/"domesticAds"/"EnhancedTags"/"AchesPainsIndex_HD_2013.peak";
    if(!std::filesystem::exists(scene) || !std::filesystem::exists(cfg)) {std::cout<<"HD unit not mounted; engine part skipped\n";return 77;}
    const auto root=std::filesystem::temp_directory_path()/"videlicet_screen_size_tests";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root);
    std::filesystem::copy_file(cfg,root/"VIZ.cfg");  // the engine reads the unit's configuration from its own copy
    viz::EngineOptions options;options.pool=pool;options.config_directory=root;
    viz::Engine engine(options);
    const auto run=[&](const std::string& command) {const auto answer=engine.execute(command);return answer?*answer:std::string("(none)");};
    require(run("1 MAIN SWITCH_EXTERNAL")=="1 ","control mode");
    require(run("2 SCENE*domesticAds/EnhancedTags/AchesPainsIndex_HD_2013 LOAD")=="2 1","load");
    const std::string logo="SCENE*domesticAds/EnhancedTags/AchesPainsIndex_HD_2013*TREE*$SponsorLogo*TRANSFORMATION*SCREEN_SIZE";
    const auto before=sizes(run("3 "+logo+" GET"));
    const auto image=render::decode_image_reference(pool,"IMAGE*domesticAds/SponsorLogo/HD_TEST");
    require(image.width>0 && image.height>0,"the logo image");
    std::cout<<"SponsorLogo before RESET "<<before.first<<" x "<<before.second<<", image "<<image.width<<" x "<<image.height<<"\n";
    // the authored logo already shows at its image's pixel size (scale 0.46 of the image geometry at 1920 x 1080): the measurement agrees
    close(before.first,image.width,0.5,"saved logo width on screen");
    close(before.second,image.height,0.5,"saved logo height on screen");
    run("4 "+logo+" SET 100 50");
    const auto set=sizes(run("5 "+logo+" GET"));
    close(set.first,100,0.5,"SET 100 50: width");
    close(set.second,50,0.5,"SET 100 50: height");
    run("6 "+logo+" RESET");
    const auto after=sizes(run("7 "+logo+" GET"));
    std::cout<<"after SET 100 50 and RESET "<<after.first<<" x "<<after.second<<"\n";
    close(after.first,image.width,0.5,"RESET: screen width is the image width");
    close(after.second,image.height,0.5,"RESET: screen height is the image height");
    require(run("8 "+logo+" FOO").find("need command SET or GET")!=std::string::npos,"other verbs fail");

    // SCREEN_POSITION (get_screen_position 6761E0 / set_screen_position 675F90) and FULL_2D_SCREEN_DATA (get_screen_data bForce true) on the same logo:
    // the left top corner, and the centre of the extent = corner + size / 2 for its axis-aligned rectangle
    const std::string at="SCENE*domesticAds/EnhancedTags/AchesPainsIndex_HD_2013*TREE*$SponsorLogo*TRANSFORMATION*";
    const auto corner=sizes(run("20 "+at+"SCREEN_POSITION GET"));
    std::istringstream full(run("21 "+at+"FULL_2D_SCREEN_DATA GET").substr(3));
    double fx=0,fy=0,fw=0,fh=0;full>>fx>>fy>>fw>>fh;
    std::cout<<"SponsorLogo corner "<<corner.first<<" "<<corner.second<<", FULL_2D "<<fx<<" "<<fy<<" "<<fw<<" "<<fh<<"\n";
    close(fw,after.first,0.06,"FULL_2D width = SCREEN_SIZE width");
    close(fh,after.second,0.06,"FULL_2D height = SCREEN_SIZE height");
    close(fx,corner.first+after.first/2,0.06,"FULL_2D x: the centre");
    close(fy,corner.second+after.second/2,0.06,"FULL_2D y: the centre");
    run("22 "+at+"SCREEN_POSITION SET 300 200");
    const auto moved=sizes(run("23 "+at+"SCREEN_POSITION GET"));
    close(moved.first,300,0.05,"SCREEN_POSITION SET: x");
    close(moved.second,200,0.05,"SCREEN_POSITION SET: y, from the top");
    const auto still=sizes(run("24 "+at+"SCREEN_SIZE GET"));
    close(still.first,after.first,0.05,"a move keeps the size");
    require(run("25 "+at+"SCREEN_POSITION RESET").find("ERROR")!=std::string::npos && run("25 "+at+"SCREEN_POSITION RESET").find("need command SET or GET")!=std::string::npos,
            "SCREEN_POSITION: SET or GET");
    require(run("26 "+at+"FULL_2D_SCREEN_DATA SET 1 2").find("need command  GET")!=std::string::npos,"FULL_2D_SCREEN_DATA: GET only");
    require(run("27 "+at+"SCREEN_POSITION SET 1").find("need position X, Y")!=std::string::npos,"SET needs two numbers");

    // A text geometry (get_screen_data 674790): the rectangle is the font's 'L' box, not the text, so it does not follow the string;
    // set_screen_size multiplies both x and y scaling by the y factor.
    const std::string title="SCENE*domesticAds/EnhancedTags/AchesPainsIndex_HD_2013*TREE*$TITLE_TEXT";
    const auto font=render::load_font_file(pool/"FONT"/"domesticAds"/"Akko-Pro-Regular.peak");
    const auto letter=render::font_character_bbox(*font,'L');
    require(letter[2]>letter[0] && letter[3]>letter[1],"the font's L box");
    run("9 "+title+"*GEOM*TEXT SET L");
    const auto short_text=sizes(run("10 "+title+"*TRANSFORMATION*SCREEN_SIZE GET"));
    run("11 "+title+"*GEOM*TEXT SET A much longer title than the letter L");
    const auto long_text=sizes(run("12 "+title+"*TRANSFORMATION*SCREEN_SIZE GET"));
    std::cout<<"TITLE_TEXT 'L' box on screen "<<short_text.first<<" x "<<short_text.second<<"\n";
    close(long_text.first,short_text.first,1e-3,"text width does not follow the string");
    close(long_text.second,short_text.second,1e-3,"text height does not follow the string");
    // the L box keeps its aspect on screen (the title's chain scales x and y alike)
    close(short_text.first/short_text.second,(letter[2]-letter[0])/(letter[3]-letter[1]),1e-2,"screen aspect is the L box aspect");
    run("13 "+title+"*TRANSFORMATION*SCREEN_SIZE SET 400 "+std::to_string(short_text.second*2));
    const auto doubled=sizes(run("14 "+title+"*TRANSFORMATION*SCREEN_SIZE GET"));
    close(doubled.second,short_text.second*2,0.05,"text SET: height");
    close(doubled.first,short_text.first*2,0.05,"text SET: width follows the height factor, not 400");
    std::filesystem::remove_all(root);
    return 0;
}
}

int main(int argc,char** argv) {
    try {
        test_rules();
        test_screen_data_rules();
        if(argc!=3) {std::cerr<<"usage: screen_size_tests <HD pool> <HD VIZ.cfg>\n";return 2;}
        const int hd=test_hd(argv[1],argv[2]);
        if(hd==77) return 77;
        std::cout<<"screen size: ok\n";
    } catch(const std::exception& e) {std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
    return 0;
}
