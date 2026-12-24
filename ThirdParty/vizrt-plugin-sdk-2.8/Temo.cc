#include <evCommon.h>
#include <evObjects.h>
#include <stdio.h>
#include <math.h>
#include <string.h>

static char* PLUGIN_NAME = "Temo";
static char* PLUGIN_FOLDER = "Tools";

#define MAX_ARRAY_VALUE 100

struct PLUGIN_DATA
{
    int no_horizontal;
    int no_vertical;
    int show_tile;
	
	GEOMETRY geom;
	TEXTURE texture;

    int old_no_horizontal;
    int old_no_vertical;
    int old_show_tile;
	
	float x_values[MAX_ARRAY_VALUE];
	float y_values[MAX_ARRAY_VALUE];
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
    evRegisterPluginType(EV_FUNCTION);
    evRegisterParameterInt	("no_horizontal", "Number of tiles horizontal", 1, 1, MAX_ARRAY_VALUE);
    evRegisterParameterInt	("no_vertical", "Number of tiles vertical", 1, 1, MAX_ARRAY_VALUE);
    evRegisterParameterInt	("show_tile", "Show Tile Number", 1, 1, 2048);
    evRegisterUserData		(sizeof(GEOMETRY));
    evRegisterUserData		(sizeof(TEXTURE));
    evRegisterUserData		(sizeof(int));
    evRegisterUserData		(sizeof(int));
    evRegisterUserData		(sizeof(int));
    evRegisterUserData		(sizeof(float) * MAX_ARRAY_VALUE);
    evRegisterUserData		(sizeof(float) * MAX_ARRAY_VALUE);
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

    data->old_no_horizontal = - 1;
    data->old_no_vertical = - 1;
    data->old_show_tile = - 1;
	
	data->texture.local();
	data->geom.local();
}


PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *dataptr)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;

	bool redraw_the_scene = false;
	
	// if we do not have access to the texture, get it now
	if (!data->texture.valid())
	{
		data->texture.local();
		redraw_the_scene = true;
	}
	
	// get width & height of image
	int image_width, image_height;
 	data->texture.get_image_width(&image_width);
	data->texture.get_image_height(&image_height);

	// get relation of width & height of the tile
	float x_tile = (float)image_width / data->no_horizontal;
	float y_tile = (float)image_height / data->no_vertical;

	float x_to_y = y_tile / x_tile;

	// the gui shows tiles from 1 to x, but we use arrays here
	int current_tile_number = data->show_tile -1;
	
	// we may not show tiles higher than the maximum allowed
	if (data->no_horizontal * data->no_vertical <= current_tile_number)
		current_tile_number = data->no_horizontal * data->no_vertical -1;
		
	
	 
	// if we do not have access to the geometry, get it now
	if (!data->geom.valid())
	{
		data->geom.local();
		if (data->geom.valid())
		{
			// set width & height of Rectangle to the same relation as tile
			PLUGIN_PARAMETER width("Rectangle", "width");
			PLUGIN_PARAMETER height("Rectangle", "height");
			
			width = 100.0;
			height = x_to_y * 100.0;
			
		    data->geom.set(width);
		    data->geom.set(height);
		}
		else
		    data->texture.set_image_size(100.0, x_to_y * 100.0);
		
		redraw_the_scene = true;
	}

		
	// calculate horizontal tiles
    if (data->old_no_horizontal != data->no_horizontal)
    {
		float value;
		int x_start;
		
		// can number of tiles devided by 2 -> offset is 5 - else no offset
		if (!(data->no_horizontal % 2))
		    x_start = (int)((data->no_horizontal-1)/2) * 10 + 5;
		else 
		    x_start = (int)(data->no_horizontal/2) * 10;
		
		
		// set the array of horizontal values
		value = (float)x_start;
    
		for (int i=0; i < data->no_horizontal; i++)
		{
		    data->x_values[i] = value;
		    value = value - 10.0 ;
		}
		data->old_no_horizontal = data->no_horizontal;
		
		redraw_the_scene = true;
	}
	
	
    // calculate vertical tiles
	if (data->old_no_vertical != data->no_vertical)
	{
		float value;
		int y_start;
		
		if (!(data->no_vertical % 2))
		    y_start = (int)((data->no_vertical-1)/2) * 10 + 5;
		else 
		    y_start = (int)(data->no_vertical/2) * 10;
    
		// set the array of vertical values and calculate to them the relation of width & height
		value = -(float)y_start * x_to_y;
		for (int i=0; i < data->no_vertical; i++)
		{
		    data->y_values[i] = value;
		    value = value + 10.0 * x_to_y;
		}
		data->old_no_vertical = data->no_vertical;
		
		redraw_the_scene = true;
	}
	
	// if we want to see a different time or something else has changed
	if (data->old_show_tile != current_tile_number || redraw_the_scene)
	{
		// set the scaling of texture
		data->texture.set_map_scale_x((float)data->no_horizontal);
		data->texture.set_map_scale_y((float)data->no_horizontal);

		// move the texture to the right place	
		data->texture.set_map_pos_x(data->x_values[current_tile_number % data->no_horizontal]);
		data->texture.set_map_pos_y(data->y_values[current_tile_number / data->no_horizontal]);
	
		data->old_show_tile = current_tile_number;

		redraw_the_scene = true;
	}
	
	// redraw the scene
	if (redraw_the_scene)
		SCENE::redraw();
}
