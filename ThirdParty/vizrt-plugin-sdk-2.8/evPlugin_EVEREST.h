/*! @file
    @brief this file is part of the viz pluginlib.
 */

/* ============================================================================= *
 *                                                                               *
 *  Copyright 2006 PEAK software technologies GmbH                               *
 *  All Rights Reserved.                                                         *
 *                                                                               *
 *  This is PROPRIETARY SOURCE CODE of PEAK software technologies GmbH;          *
 *  the contents of this file may not be disclosed to third parties, copied or   *
 *  duplicated in any form, in whole or in part, without the prior written       *
 *  permission of PEAK software technologies GmbH                                *
 *                                                                               *
 * ============================================================================= */

/*  CAUTION: 
 *  --------
 *  This file contains no user-modifiable data
 *  Under no circumstances change anything in this file without an
 *  explicit order from an employee of PEAK software technologies GmbH
 *
 */

#if ! defined( EV_PLUGIN_EVEREST_H )
#define EV_PLUGIN_EVEREST_H

// #include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class SCENE;
class CONTAINER;
class TEXTURE;
class evVertex3D;


// ---------------------------------------------------------------------
//  
// ---------------------------------------------------------------------
class EVEREST {
public:

    enum vizEditor
    {
        RENDERER ,
        EDITOR,
        POST
    };
    enum vizVideoOutType
    {

        VIDEO_TYPE_NONE ,
        VIDEO_TYPE_TARGA,
        VIDEO_TYPE_INCA,
        VIDEO_TYPE_BLUEFISH,
        VIDEO_TYPE_FX4000SDI,
        VIDEO_TYPE_PANASONIC ,
        VIDEO_TYPE_IRIX ,
        VIDEO_TYPE_MATROX,
        VIDEO_TYPE_NEC,
        VIDEO_TYPE_DUMMY
    };
    enum  vizLayer
    {
        BACK_LAYER,
        MAIN_LAYER,
        FRONT_LAYER

    };

    enum  vizComputerType
    {
        VIZ_IRIX,
        VIZ_VIDEO,
        VIZ_PANASONIC,
        VIZ_PC,
        VIZ_TWC,
        VIZ_SGIPC,
        VIZ_CHYRON_DUET,
        VIZ_UNKONWN
    };
    enum vizRenderType 
    {
        MAINWINDOW   =1 , //main editor 
        SIDEWINDOW   =2 ,//side editor  
        ONAIRWINDOW  =3 , //renderer ( vidoe out ) 
        ICONEDITOR   =4 , // Icone editor 
        POSTWINDOW   =5 , // post render editor  
        RAMPLEWINDOW =6 , // not used 
        TEXTUREWINDOW=7 , // Texture layer editor 
        ONAIR_PREVIEWINDOW = 8, // optinal editor when renderer is offscreen 
    };
    static vizComputerType get_computer_type();
    static int get_scene(vizEditor editor,vizLayer layer,SCENE &scene);
    static int set_scene(vizEditor editor, vizLayer layer,const char *scene);
    static int set_scene(vizEditor editor, vizLayer layer,SCENE &scene);
    static int clear_editor(vizEditor editor, vizLayer layer);
    static int load_scene(const char *sceneName,SCENE &scene);
    static int unload_scene(const char *scene);
    static int unload_scene(SCENE &scene);


    static int set_post_layer_data(vizLayer ilayer, bool active, int iFrameNumber, int iSpare , int fSpare);
    static int set_post_data(vizEditor editor ,vizLayer ilayer, bool active, int iFrameNumber);
    static int set_post_start_time(vizEditor editor ,float fTime);
    static int set_post_end_time(vizEditor editor ,float fTime);
    static int get_post_start_time(vizEditor editor, float *fTime);
    static int get_post_end_time(vizEditor editor, float *fTime);
    static int set_post_device(vizEditor editor ,int id);
    static int get_post_device(vizEditor editor ,int *id);
    static int set_post_clip_name(vizEditor editor, const char * chName);
    static int get_post_clip_name(vizEditor editor, const char **chName);
    static int set_post_record(vizEditor editor,bool bVal);






    // is viz rendering on the 2nd renderer device right now
    static int get_is_2nd_device(bool* value);

    // is Viz in on_air mode
    static int get_is_on_air(bool* value);

    // is Viz running in nle mode
    static int get_is_nle(bool* value);

    static int get_GlobalFontThreadIsOn(bool* value);
    static int get_is_use_FontThread(bool* value);
    
    
    // is Viz in post render mode and recording
    static int get_is_post_recording(bool* value);
    
    static int get_post_current_time(float* value);
    
    // send a command to Viz and get the answer
    static int send_command(const char* command, const char** answer);

    // send a command to Viz to get an icon
    static int get_icon(const char* command, unsigned char** answer);


    // send the answer to a command which was received by viz_exe. 
    // viz will not answer to this command anymore. Use only if you know what you are doing!
    static int send_answer(const char* msg);

    // works like the send_answer, but send an error message instead
    static int send_error(const char* msg);

    // get the system id of the machine we are running on (sysinfo on UNIX, dongle id on NT)
    static int get_sysid(const char** id);
    
    // get the current refresh rate
    static int get_refreshrate (double *value);
    
      // get the output  refresh rate
    static int get_output_refreshrate (double *value);
    
    //get the current retrace counter
    static int get_retracecounter (unsigned long *value);
    
    // get the current mouse position
    static int get_cur_mousepos(int win_id, int *xpos, int *ypos);

    // get the current 3d movement 
    // in the case of no spaceball result will be false 
    // when in move mode bMove will be true and the values will be in iPos and iDir 
    // in evCommon.h you will find an example on how to extract the values 

    static int get_cur_3d_movement(bool *bMove ,unsigned long  *iPos, unsigned long * iDir);

    // get the current button pressed on the space ball 
    // in the case of no spaceball result will be false 
    static int get_cur_3d_button_pressed(unsigned long *iButton);

    // get the rendering window width and height
    static int get_window_size(int *width, int *height);

    // get the post rendering window width and height
    static int get_post_window_size(int *width, int *height);
    
        // set the rendering window cursor
    static int set_window_cursor(int cursor);

    // For loading user defined bitmap cursor (load_cursor() returns the handle in Windows) 
    static int load_cursor(const char* name, int sizeX, int sizeY, int hotspotX, int hotspotY, const char* bitsArray);
    static int set_cursor(const char* name);

    enum vizCursorType 
    {
        VIZ_CURSOR_NONE = 0,
        VIZ_CURSOR_ARROW = 1,
        VIZ_CURSOR_CROSS = 2,
        VIZ_CURSOR_MOVE = 3,
        VIZ_CURSOR_IBEAM = 4,
        VIZ_CURSOR_WAIT = 5,
        VIZ_CURSOR_HELP = 6,
        VIZ_CURSOR_APPSTARTING = 7,
        VIZ_CURSOR_SIZEALL =8
    };
    static int set_builtin_cursor(vizCursorType cursorType);

    // set the rendering window cursor with a specific color
    static int set_window_colored_cursor(int cursor, short r, short g, short b);

    // get the viewport the mouse lies on.
    static int get_viewport_by_XY(int xpos, int ypos, int* viewport);

    // set/reset viewport mask of main renderer 
    static int set_main_viewport_mask(int pos, bool val);
    static int reset_main_viewport_mask(bool val);
    
    // unproject call
    // static int unproject gives you a normalized 3d vertex
    // static int unproject_on_plane gives you a 2d position on a plane that is defined by position and rotation of
    // the container
    static int unproject(int win_id, CONTAINER *container, int xpos, int ypos, evVertex3D &result);
    static int unproject_on_plane(int win_id, CONTAINER *container, int xpos, int ypos, evVertex3D &result);


    static int set_foreground_image(TEXTURE& value);
    static int get_foreground_image(TEXTURE& value);
    static int set_foreground_image_active(bool value);
    static int get_foreground_image_active(bool *value);

    enum PossibleBackGroundColors
    {
        _DONT_CLEAR_BACKGROUND_=-1,
        _CLEAR_TO_WHITE=0,
        _CLEAR_TO_BLACK=1
    };

    static int setCropValues(int channel,int backGroundColor,int cropUp,int cropDown,int cropLeft,int cropRight,int shiftX,int shiftY);

    static int event_sample(bool onoff);
    static int event_write(void);
    static int event_reset(void);
    static int event_debug_flags(unsigned int flags);

    static int set_user_area_params(int x, int y, int width, int height);
    static int get_user_area_params(int *x, int *y, int *width, int *height);
    static int set_user_area_active(bool value);
    static int get_user_area_active(bool *value);
    static int getCurrentViewPort();
    static int isInViewport();

    // This routine tries to convert path using the rules under
    //  viz config -> image file name convert, and returns
    //  the new path if successful, otherwise NULL. 
    //  use paths with '/' like c:/temp (or c:\\temp) because \t is tab
    static const char* config_convert_path(const char* orig_path);

    //
    // License for plugins
    //
    static int is_feature_enabled(int feature, bool *enabled);
    static int is_importable_picture(const char *imageName);
    static int import_image(const char *imageName,int *format , int *width , int *height , unsigned char **data);
    static int done_import_image();
    static int get_data_root_dir(const char **chDir);
    static int get_aspect(float *value );
    static int get_out_renderer_size(int *w , int *h );
    static int get_panasonic_video_data(int x, int y, int width,int height, unsigned char ** data );


    // Get the current rendering window width and height
    static int get_current_window_size(int *width, int *height);
    static int get_viz_editor_type(vizRenderType *eEditorType);

    static int get_onair_preview_window_id(int *iVal);
    // get the on air preview rendering window width and height
    static int get_onair_preview_window_size(int *width, int *height);

    static int get_viz_video_out_type(vizVideoOutType *eVideoOutType);

    static int    set_show_object_bounding_box(bool v);
    static int    set_show_object_motion_path(bool v);
    static int    get_show_object_bounding_box(bool *v);
    static int    get_show_object_motion_path(bool *v);

    enum e_vizEncoding
    {
        e_EncodingDefault   =  0,
        e_EncodingJis   =  1,
        e_EncodingSjis   =  2,
        e_EncodingEuc   =  3,
        e_EncodingUnicode   =  4,
        e_EncodingUtf8   =  5
    
    };
    // Get the font encoding used by viz ( enum encoding ) 
    static int    get_viz_font_encoding(int *v);
    static int    getMapServerParameters(bool *bActive , const char ** ServerIp,
                                                const char ** UserName,const char ** Password,const char ** DefaultProject,
                                                int *iDefaultImageWidth, int *iDefaultImageHeight) ;
    static int   setMapServerParameters(bool bActive , const char * ServerIp,
                                                const char * UserName,const char * Password,const char * DefaultProject,
                                                int iDefaultImageWidth, int iDefaultImageHeight) ;

    // this mode is turned on when picking is performed and is important for open Gl plugins 
    // which turn off zbuffer writing, so when picking is performed they should not do that. 
    static int get_force_zbuffer_enabled(bool *bVal);

    // Whether to draw scene or not (esp when there are viewports, and
    //  we want to save cpu+openGL time for rendering scene too)
    static int set_draw_scene_on_air(bool bVal);

	// Plugins can also send feedback commands
	static int send_feedback_command(const char* str);

	// Get the number of current command, like "222 TREE*GET*OBJECT" will return 222
	static int get_command_number(int *commandNumber);

	static int get_custom_setting(const char * setting, const char ** value);
	static int set_custom_setting(const char * setting, const char * value);

	static int viz_printf(const char * fmt, ...);
	static int DecoupleSoundVolume(int Channel ,bool Decouple  );
	static int SoundVolume(int Channel ,float Volume  );

};

#endif // EV_PLUGIN_EVEREST_H
