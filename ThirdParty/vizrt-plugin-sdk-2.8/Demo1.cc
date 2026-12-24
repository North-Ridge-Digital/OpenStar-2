/*=========================================================================

	PLUGIN DESCRIPTION
	
	This plugin demonstrates how to write a Scene plugin. It shows how to
	access Scene properties, access the Scenetree and add Containers to
	the Scenetree. It also assigns Material, Texture and Geometry to
	a container.
	The container will rotate and change its size automatically
	you can move the container by changing the pos_x value in the plugin editor

=========================================================================*/


#include <evObjects.h>
#include <evCommon.h>
#include "Misc.h"
#include <stdio.h>
#include <math.h>
#include <string.h>


// information for the GUI: the name of the plugin and in which folder it appears
static char* PLUGIN_NAME = "Demo1";
static char* PLUGIN_FOLDER = "Demos";


// this is the data structure the plugin holds per instance
// NEVER use static data in the plugins expect you know what you are doing
// all data should be kept in the PLUGIN_DATA structure
struct PLUGIN_DATA
{
    float pos_x;
    float rotation_speed;

	PLUGIN_PARAMETER size_z;
	CONTAINER container;
	POSITION pos;
	TEXTURE texture;
	GEOMETRY geom;
	SCENE scene;
	ROTATION rot;
	MATERIAL mat;
	float current_scale_direction;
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
	
	
	
	// Register the GUI parameters for the plugin
    evRegisterParameterFloat	("pos_x", "Position X", 0.0, -1000.0, 1000.0);
    evRegisterParameterFloat	("rot_speed", "Rotation Speed", 1.0, 0.0, 10.0);

	// register userdata. This is used to declare data you need in an instance of
	// the plugin.
	evRegisterUserData(sizeof(PLUGIN_PARAMETER));
	evRegisterUserData(sizeof(CONTAINER));
	evRegisterUserData(sizeof(POSITION));
	evRegisterUserData(sizeof(TEXTURE));
	evRegisterUserData(sizeof(GEOMETRY));
	evRegisterUserData(sizeof(SCENE));
	evRegisterUserData(sizeof(ROTATION));
	evRegisterUserData(sizeof(MATERIAL));
	evRegisterUserData(sizeof(float));
	
	/////////////////////////////////////////////////////////
	// or we could do:
	//
 	// evRegisterUserData( sizeof( struct PLUGIN_DATA ));
	//
	// this registers user data the size of PLUGIN_DATA, which is 8 bytes
	// too much (because of the two float parameter, which has to be registered
	// using evRegisterParameterFloat). We loose 8 bytes per plugin, but save
	// a lot of typing. It also saves us from trouble if we add data to the
	// PLUGIN_DATA structure and 'forget' to register it with evRegisterUserData
	// Everest does not like that
	/////////////////////////////////////////////////////////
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

	
	// initialize working variables
	data->current_scale_direction = 0.1;
	
	
	//------------ SET BACKGROUND COLOR OF SCENE ------------ 

	// get the current scene
	data->scene.local();							

	// do we have a valid scene. This always works, if not something terrible is going on
	if (data->scene.valid())
	{
		// printf are shown on the console
		printf("scene valid\n");
	}

	// get the background material (it is a color, but the material is used to
	// communicate with Everest) from the scene and put it into our "local" material
	// object in the PLUGIN_DATA structure. We have a POINTER into the Everest
	// data structures now. If we change the data->mat, the data in Everest is
	// changed too. This is not a Pointer to a memory address, but the result is the same.
	// You can not crash Everest by deleting a referenced object or creating an illegal
	// reference. All of this is handled by the Everest plugin interface.
	data->scene.get_background_color(data->mat);	
	
	// set a color in RGBA format (unsigned long) into the material
	// and the background color of our scene changes.
	data->mat.set_color(0x00dd00);

	
	//------------ CREATE A CONTAINER WITH MATERIAL, TEXTURE, KEY AND ALPHA  ------------ 

	// get the root container of the scene tree
	data->container = ROOT;

	// do we have a root container ?
	if (!data->container.valid())
	{
		// add a container to the sceentree. Our data->container variable points to the new container
		data->container.add_next();									

		// add a gemetry
		// BUILT_IN*GEOM means that we want to add a Geometry plugin
		// Cube is the name of the plugin (can also be Circle, Cone...)
		data->container.create_geometry("BUILT_IN*GEOM*Cube");
		
		// Create a material for the container.
		// if a parameter is provided, the material database is searched for this material
		data->container.create_material("MATERIAL*7");
		
		// create a key object for the container
		data->container.create_key();
		
		// create a alpha object for the container
		data->container.create_alpha();
		
		// create a texture using the image "demo1" from the image database
		if (!data->container.create_texture("IMAGE*demo1"));
		{
	    	// if this did not work, send an error message to the GUI (it will show up in the LOG)
			// that the image demo1 does not exist
			GUI_COMMANDS::send_error_msg("There is no image with location 'IMAGE*demo1'");
		}
	}

	
	//------------ CHANGE THE MAPPING TYPE OF TEXTURE  ------------ 

	// get the texture of the container
	data->container.get_texture(data->texture);						
	
	// set the mapping type of the texture
	data->texture.set_map_type(TEXTURE::MAP_VERTEX);				

	
	//------------ GIVE THE CONTAINER A NAME  ------------ 

	// set the name to the container
	data->container.set_name("NEW_NAME");							

	// tell the GUI to rebuild the tree editor, because we changed it
	// Remember? we added a container before :-)
    GUI_COMMANDS::tree_editor_update();

	
	//------------ JUST TO SHOW WHATS POSSIBLE  ------------ 

	// print all plugins and its parameters to the console
	PLUGIN_PARAMETER::print_info();
	
	// print all parameters of Cube-plugin to the console
	PLUGIN_PARAMETER::print_info("Cube");							

	
	// get the geometry of container with the name "NEW_NAME"
	// we could also do 'data->geom = data->container' but i want to show
	// that you can search the tree for a container name
	data->geom = "NEW_NAME";

	// did we find it?
	if (!data->geom.valid())
		GUI_COMMANDS::send_error_msg("new Geometry is not valid");

	
	//------------  WE WANT TO CHANGE THE SIZE_Z PARAMETER OF THE CUBE  ------------ 

	// create a plugin paramter structure
	// this is an object which describes how to access a parameter of a plugin.
	// do NOT change anything inside this object or you can get into real trouble
	data->size_z.Init("Cube", "size_Z");

	// did we find the 'size_Z' parameter in plugin 'Cube'
	if (!data->size_z.valid())										// ok ?
		GUI_COMMANDS::send_error_msg("PluginParameter size_z is not valid");	// errormsg
	

	// the plugin parameters are NOT pointers into Everest. If you want to set a value
	// you assign the value to the paramter and then assign the parameter to the plugin.
	// You can use one plugin parameter for many plugins. e.g You have 50 circles in your
	// scene and want to assign them different number of corners
	/*
		PLUGIN_PARAMETER circle_corners("Circle", "corners");
		
		GEOMETRY circle[50];
		
		// initialize the circles here, assign each GEOMERTY object a circle in your scene tree
		
		// first 10 circles should have 6 corners
		circle_corners = 6;
		
		int x;
		for(x = 0; x < 10; x++)
		{
			circle[x].set(circle_corners);
		}
		
		// first 20 circles should have 15 corners
		circle_corners = 15;
		for(x = 10; x < 30; x++)
		{
			circle[x].set(circle_corners);
		}
		
		// Understood?
	*/

			
	//------------  WE WANT TO CHANGE THE POSITION AND THE ROTATION OF A CONTAINER  ------------ 
	
	// initialize a POSITION object that points to the position of our container
	data->container.get_position(data->pos);

	// did we get the position of the container?	
	if (!data->pos.valid())
		printf("this will never happen\n");
	
	// initialize a ROTATION object that points to the rotation of our container
	data->container.get_rotation(data->rot);
}


/*=========================================================================

  PLUGIN_EXEC_PER_FIELD
  
  this function is called every time before a frame is rendered

=========================================================================*/

PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *dataptr)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;
	
	
	float x, y, z;

 
	//------------ CHANGE THE SIZE OF THE CUBE  ------------ 

	if (data->size_z.valid())
	{
		// get the value of out geometry (the cube) into our 'size_z' plugin parameter
		// only data is copied here, no 'pointer' link into everest is established
		data->geom.get(data->size_z);

		float size_z = data->size_z;
		
		// change the size_z
		if (data->current_scale_direction > 0.0)
		{
			if (size_z > 300.0)
				data->current_scale_direction = -data->current_scale_direction;
		}
		else
		{
			if (size_z < 50.0)
				data->current_scale_direction = -data->current_scale_direction;
		}
		data->size_z = data->size_z + data->current_scale_direction;

		
		// put the value back into Everest
		data->geom.set(data->size_z);
	}

	
	//------------ ROTATE THE CUBE  ------------ 
	
	// do we have a valid connection to the rotation
	// Everest will NOT crash when this ROTATION object is not valid and we try to access it, 
	// but it makes debugging a lot easier if you feedback which object is valid and which is not
	if (data->rot.valid())
	{
		// get the values of the rotation
		data->rot.get(&x, &y, &z);									
		
		// increment the y value
		// this function is called every time a frame is rendered, if we do not realtime (e.g 25 fps)
		// the cube will rotate slower. The cube will also rotate faster in NTSC compared to PAL (60 vs 50 fps)
		y += data->rotation_speed;
		
		// set the new value to the rotation
		data->rot.set(x, y, z);
		
		// we do not have to do a "data->container.set_rotation(data->rot)' because data->rot is a link to 
		// the containers rotation. As soon as we change data->rot, the rotation in Everest is changed.
		// "data->container.set_rotation(data->rot)' is usefull, if you want to copy one rotation object
		// into several containers
	}

	//------------ SET THE POSITION OF A CONTAINER  ------------ 
	if (data->rot.valid())
	{
		// get the values of position
		data->pos.get(&x, &y, &z);
		
		// set the value of editor to x position
		x = data->pos_x;
		
		// set the values to pos
		data->pos.set(x, y, z);										
	}
	
	// redraw the scene
	SCENE::redraw();
}
