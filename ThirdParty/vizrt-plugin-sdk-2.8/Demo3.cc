/*=========================================================================

	PLUGIN DESCRIPTION
	
	This plugin demonstrates how to write a Scene plugin.
	It changes the camera position and direction of the currently selected camera
	Load a scene and drag the plugin into SETUP/PLUGIN

=========================================================================*/


#include <evObjects.h>
#include <evCommon.h>
#include <stdio.h>
#include <math.h>
#include <string.h>


// information for the GUI: the name of the plugin and in which folder it appears
static char* PLUGIN_NAME = "Demo3";
static char* PLUGIN_FOLDER = "Demos";


// this is the data structure the plugin holds per instance
// NEVER use static data in the plugins expect you know what you are doing
// all data should be kept in the PLUGIN_DATA structure
struct PLUGIN_DATA
{
	CAMERA camera;
	POSITION pos;
	float pos_x, pos_y, pos_z;
	float pan, tilt, twist;
};



/*=========================================================================

  PLUGIN_INIT

  initializing function for the plugin called during everest 
  system startup. It must register the PLUGIN to everest
  (name, parameters, etc.)

  Use it also for global initializations to be done only once

=========================================================================*/

PLUGINFUNC void PLUGIN_INIT()
{
	// the name of the plugin
    evRegisterPlugin(PLUGIN_NAME);
	
	// in which folder will it show up
    evRegisterPluginFolder(PLUGIN_FOLDER);
	
	// what type of plugin is it
	// You must drag a scene plugin into SETUP/PLUGIN of you Everest GUI
    evRegisterPluginType(EV_FUNCTION_SCENE);
	
	
	// create a reset button
	evRegisterPushButton("reset_pos", "Reset Position", 1);
	evRegisterPushButton("reset_dir", "Reset Direction", 2);
	
	
	// register user data
	evRegisterUserData(sizeof (struct PLUGIN_DATA));
}
	
	

/*=========================================================================

  PLUGIN_INIT_FUNCTION
  
  this function is called every time the user assigns this plugin
  to a new container or the scene

=========================================================================*/

PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *dataptr)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;

    //------------ INIT  ------------ 
    data->camera = CURRENT_CAMERA;
	
	// or if we want to have a specific camera
	/*  SCENE scene;
		scene.local();
		int current_camera;
		scene.get_current_camera(&current_camera);
		camera = current_camera;
	*/
    
    //------------ GET LINK TO POSITION ------------ 
	if (data->camera.valid())
    	data->camera.get_position(data->pos);

	// call the reset function	
	PLUGIN_EXEC_ACTION(dataptr, 1);	// reset position
	PLUGIN_EXEC_ACTION(dataptr, 2); // reset direction
}



/*=========================================================================

  PLUGIN_EXEC_PER_FIELD
  
  this function is called every time before a frame is rendered

=========================================================================*/

PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *dataptr)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;

    
	if (data->camera.valid())
 	{
    	//------------ SET POSITION  ------------ 
		
    	data->pos_x += 0.3;
    	data->pos_y += 0.2;
    	data->pos_z -= 0.4;
    	data->pos.set(data->pos_x, data->pos_y, data->pos_z);

		
    	//------------ SET ORIENTATION  ------------ 

    	data->pan += 0.1;
    	data->tilt += 0.2;
    	data->twist -= 2.2;

		data->camera.set_pan(data->pan);
		data->camera.set_tilt(data->tilt);
		data->camera.set_twist(data->twist);
		
		// redraw the scene
		SCENE::redraw();
	}
}



/*=========================================================================
  PLUGIN_EXEC_ACTION

  is called if a push button is pressed in the GUI
  
=========================================================================*/

PLUGINFUNC void PLUGIN_EXEC_ACTION(void *dataptr, int handle)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;
	
	// if we pressed our position reset button, reset the values
	if (handle == 1)
	{
		data->pos_x = 0.0;
		data->pos_y = 0.0;
		data->pos_z = 500.0;
	}
	
	// if we pressed our direction reset button, reset the values
	if (handle == 2)
	{
		data->pan = 0.0;
		data->tilt = 0.0;
		data->twist = 0.0;
	}
}
