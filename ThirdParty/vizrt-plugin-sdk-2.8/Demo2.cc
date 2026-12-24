/*=========================================================================

	PLUGIN DESCRIPTION
	
	This plugin demonstrates how to write a Function plugin. 
	It changes all sorts of paramters on a container with Text
	geometry. To run this plugin, create a container and drag a
	font onto it, then drag the plugin onto the Container

=========================================================================*/



#include <evObjects.h>
#include <evCommon.h>
#include "Misc.h"
#include <stdio.h>
#include <math.h>
#include <string.h>


// information for the GUI: the name of the plugin and in which folder it appears
static char* PLUGIN_NAME = "Demo2";
static char* PLUGIN_FOLDER = "Demos";


// this is the data structure the plugin holds per instance
// NEVER use static data in the plugins expect you know what you are doing
// all data should be kept in the PLUGIN_DATA structure
struct PLUGIN_DATA
{
    float direction;
	POSITION position;
	GEOMETRY geometry;
	PLUGIN_PARAMETER shadow_dir;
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
	
	// this is a container plugin. The GUI will let you drop it only on a container
    evRegisterPluginType(EV_FUNCTION_CONTAINER);
	
	// register user data
    evRegisterUserData	    (sizeof(struct PLUGIN_DATA));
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
    

	
    //------------ INIT THE POSITION AND THE MATERIAL ------------
	CONTAINER container;									// get the container where the plugin is on
	container.local();
	
	data->geometry = container;								// get the geometry of the container
	
    container.get_position(data->position);	    			// link my position object to the position of the container
	
	data->position.set(-1200, 0.0, 0.0);					// initialize the container position
	
	MATERIAL material;										// get the material of the container
    container.get_material(material);
    
    material.set_color(0xffdd00ff);							// change its color

	
    //------------ TEXT PROPERTIES: SET TEXT ------------
	
   	PLUGIN_PARAMETER text("Text", "text");  				// get plugin parameter text

	text = "Hello, and have much fun writing Plugins for Everest!"; // set the text
    
    data->geometry .set(text);			    				// set the text to geometry

	    
    //------------ TEXT PROPERTIES: USE SHADOW ------------ 

    PLUGIN_PARAMETER use_drop("Text", "use_drop_shadow");	// get plugin parameter use_drop_shadow

    use_drop = true;			    						//  use drop shadow
    
    data->geometry .set(use_drop);			    			// set it to geometry

	
    //------------ TEXT PROPERTIES: USE SOFT SHADOW ------------ 

	PLUGIN_PARAMETER use_softshadow("Text", "use_soft_shadow");	// get plugin parameter use_soft_shadow

	use_softshadow = true;			    					// yes, use soft shadow
	    
    data->geometry .set(use_softshadow);			   		// set it to geometry

	    
    //------------ TEXT PROPERTIES: COLOR OF SHADOW ------------ 
    
    PLUGIN_PARAMETER drop_shadow_material("Text", "drop_shadow_material");  // get plugin parameter drop shadow material
    
    drop_shadow_material = 0xffdd00ff;	    				// set a color
    
    data->geometry .set(drop_shadow_material);	    		// set it to geometry
 
	
    //------------ TEXT PROPERTIES: SHADOW DIRECTION ------------ 
	// we do not use a local PLUGIN_PARAMETER because we need this object each frame
	// so we store it in the PLUGIN_DATA structure, it is more efficent this way
	
    data->shadow_dir.Init("Text", "drop_shadow_direction");    // get plugin parameter direction
}


/*=========================================================================

  PLUGIN_EXEC_PER_FIELD
  
  this function is called every time before a frame is rendered

=========================================================================*/

PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *dataptr)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;
    
	
    //------------ POSITION OF CONTAINER  ------------ 
	
	float x, y, z;

    data->position.get(&x, &y, &z);	   						// get the position values
    
    if (x > -1200.0)		   	 							// change the x value
		x -= 5.0;
    else
		x = 1200.0;

    data->position.set(x, y, z);							 // set the position
    
     
    //------------ TEXT PROPERTIES: DIRECTION OF SHADOW ------------ 

    if (data->direction < 360.0)		    				// calculate the shadow direction
		data->direction = data->direction + 2.0;
    else
		data->direction = 0.0;

    data->shadow_dir = data->direction;						// assign the value to the plugin parameter
    
    data->geometry.set(data->shadow_dir);		    		// set the parameter to the geometry
	
	// redraw the scene
	SCENE::redraw();
}

