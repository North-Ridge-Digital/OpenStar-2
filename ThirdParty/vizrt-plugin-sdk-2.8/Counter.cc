#include <evObjects.h>
#include <evCommon.h>
#include <stdio.h>
#include <math.h>

static char* PLUGIN_NAME = "Counter";
static char* PLUGIN_FOLDER = "Tools";

struct PLUGIN_DATA
{
    int 	number;
	PLUGIN_PARAMETER text_param;
	GEOMETRY geometry;
};


static void initialize(PLUGIN_DATA* data);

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
    evRegisterPluginType(EV_FUNCTION);
    evRegisterParameterInt("number", "Number", 0, -9999999, 9999999);
    evRegisterPushButton("initialize", "Initialize", 1);
	evRegisterUserData(sizeof(PLUGIN_PARAMETER));
	evRegisterUserData(sizeof(GEOMETRY));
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
	
 	// build an interface (parameter object) to the text object
	data->text_param.Init("Text", "text");
	
	// initialize the data structure (find the right container, geom in everest)
	initialize(data);
}


PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *dataptr)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;
	
	// build the string
	char tmp[32];
	sprintf(tmp, "%d", data->number);
	
	// set the text into the parameter object
	data->text_param = tmp;
	
	// change the text of the geometry
	data->geometry.set(data->text_param);
	
	// force a redraw
	SCENE::redraw();
}


PLUGINFUNC void PLUGIN_EXEC_ACTION(void *dataptr, int handle)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;
	
	if (handle == 1)
		initialize(data);
}



// initialize the data structure (find the right container, geom in everest)
void initialize(PLUGIN_DATA* data)
{
	// start at my container
    CONTAINER root;
    root.local();
	
	// get the geometry
	data->geometry = root;
	
	// i want to know if the geometry is a text object, there is no function call available,
	// so i try to access the geometry with a text parameter, and if it does not work, bring up
	// an error mesage in the log
	if (data->geometry.get(data->text_param) == 0)
	{
		// generate error messages
		char tmp[256];
		char *container_name;
		int ret = root.get_name(&container_name);
		
		// this can not happen, but you never know :-)
		if (container_name == NULL)
		{
			sprintf(tmp, "Plugin <%s>: No valid Container found", PLUGIN_NAME);
	    	GUI_COMMANDS::send_error_msg(tmp);
			return;
		}
		
		// the container does not have a text geometry on it
		sprintf(tmp, "Plugin <%s>: Target Container <%s> is not a Text Object", PLUGIN_NAME, container_name);
    	GUI_COMMANDS::send_error_msg(tmp);
		return;
	}
}

