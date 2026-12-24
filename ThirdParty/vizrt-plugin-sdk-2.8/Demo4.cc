/*=========================================================================

	PLUGIN DESCRIPTION
	
	All containers underneeth are moved in x
   
	Drag this onto a group, or container, which has other container underneeth... all of them
	will be moved in x by the value set in the plugin editor!
   
	This plugin should show you, how to handle data allocation in plugins

=========================================================================*/


#include <evObjects.h>
#include <evCommon.h>
#include <stdio.h>
#include <math.h>
#include <string.h>

static char* PLUGIN_NAME = "Demo4";
static char* PLUGIN_FOLDER = "Demos";


struct PLUGIN_DATA
{
 	float x_value;					// x value in plugin editor
  	float y_value;					// y value in plugin editor
  	float z_value;					// z value in plugin editor
 
	int no_container;
 	POSITION* pos_objects;			// array of all pos_object -> so manipulate position directly
	float* x_value_array;			// array of the x_value in the pos_object, so one can calculate from the original value
	float* y_value_array;			// array of the y_value in the pos_object, so one can calculate from the original value
	float* z_value_array;			// array of the z_value in the pos_object, so one can calculate from the original value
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
    evRegisterPlugin(PLUGIN_NAME);
    evRegisterPluginFolder(PLUGIN_FOLDER);
    evRegisterPluginType(EV_FUNCTION_CONTAINER);
   	evRegisterParameterFloat	("x_value", "X Value", 0.0, -10000.0, 10000.0);
   	evRegisterParameterFloat	("y_value", "Y Value", 0.0, -10000.0, 10000.0);
   	evRegisterParameterFloat	("z_value", "Z Value", 0.0, -10000.0, 10000.0);
    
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

	data->no_container = 0;
    
	// find the container on which the plugin is dragged to
	CONTAINER container;
	container.local();
	if (!container.valid())
		return;
	
	// go one level down
	container.level_down();

	// get all containers from the next level under my local container
	while(container.valid())
	{
		data->no_container++;
		container.next();
	}

	// we have no containers, forget about it
	if (data->no_container == 0)
		return;

	// allocate a table for all the position objects we need
	data->pos_objects = new POSITION[data->no_container];
	if (data->pos_objects == NULL)
	{
		printf("Plugin %s: out of memory\n", PLUGIN_NAME);
		return;
	}
	
	// allocate a table to remember the old position values
	data->x_value_array = new float[data->no_container];
	if (data->x_value_array == NULL)
	{
		printf("Plugin %s: out of memory\n", PLUGIN_NAME);
		return;
	}
	
	data->y_value_array = new float[data->no_container];
	if (data->y_value_array == NULL)
	{
		printf("Plugin %s: out of memory\n", PLUGIN_NAME);
		return;
	}
	
	data->z_value_array = new float[data->no_container];
	if (data->z_value_array == NULL)
	{
		printf("Plugin %s: out of memory\n", PLUGIN_NAME);
		return;
	}

	
	// initialize the position objects and the position values of our tables
	container.local();
	container.level_down();
	
	float x, y, z;
	
	// get all containers from the next level under my local container
	int counter = 0;
	while(container.valid())
	{
		// store the values in my table
		data->pos_objects[counter] = container;
		data->pos_objects[counter].get(&x, &y, &z);
		
		data->x_value_array[counter] = x;
		data->y_value_array[counter] = y;
		data->z_value_array[counter] = z;
		container.next();
		
		counter++;
	}
}

/*=========================================================================

  PLUGIN_CLEANUP_FUNCTION
  
  this function is called when the Plugin object is deleted. Free all memory now!!!

=========================================================================*/
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *dataptr)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;

	// clean up the allocated memory
    if (data->pos_objects != NULL)
		delete []data->pos_objects;
	if (data->x_value_array != NULL)
		delete []data->x_value_array;
	if (data->y_value_array != NULL)
		delete []data->y_value_array;
	if (data->z_value_array != NULL)
		delete []data->z_value_array;
}


//=========================================================================
//  PLUGIN_CLEANUP_FUNCTION
//
//    is called if a parameter in the GUI was changed
//
//=========================================================================
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *dataptr, int par_number)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;
	
	// rebuild the container positions, because a parameter was changed in the GUI
	float x, y, z;

	// recalculate the containers
	for (int i = 0; i < data->no_container; i++)
	{
		x = data->x_value_array[i] + data->x_value;
		y = data->y_value_array[i] + data->y_value;
		z = data->z_value_array[i] + data->z_value;
		data->pos_objects[i].set(x,y,z);
	} 
	
	// redraw the scene
	SCENE::redraw();
}


/*=========================================================================

  PLUGIN_EXEC_PER_FIELD
  
  this function is called every time before a frame is rendered

=========================================================================*/

PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *dataptr)
{
}

