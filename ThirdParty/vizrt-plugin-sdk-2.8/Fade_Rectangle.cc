#include <evCommon.h>
#include <evGeom.h>
#include <stdio.h>
#include <math.h>
#include <Misc.h>


#define MAX_TESSELATION   25
#define MAX_VALUE_NONE    0
#define MAX_VALUE_LEFT    1
#define MAX_VALUE_RIGHT   2
#define MAX_VALUE_TOP     3
#define MAX_VALUE_BOTTOM  4



static char* PLUGIN_NAME = "Fade_Rectangle";

struct PLUGIN_DATA
{
    int tesselation;
    float width;
    float height;
	int blend_select;
    float blend_range;
    float blend_range_x;
    float blend_range_y;
    float factor;
    unsigned long color;
};


// draw one interpolated sqare
void generate_square(PLUGIN_DATA* data, float fade_factor[], int max_value_width, int max_value_height, 
		    float left, float right, float top, float bottom,
		    int alpha_lt, int alpha_lb, int alpha_rb, int alpha_rt);


/*=========================================================================

  PLUGIN_INIT

  initializing function for the plugin called during everest 
  system startup. It must register the PLUGIN to everest
  (name, parameters, etc.)

  Use it also for global 
  initializations to be done only once (e.g. vertex calculation
  for a circle with a fixed number of vertices etc.)

=========================================================================*/

PLUGINFUNC void PLUGIN_INIT()
{
    const char* blend_select_string[] = {"Locked Blend", "Single Blend", NULL};
	
    evRegisterPlugin(PLUGIN_NAME);
    evRegisterParameterInt("tesselation",  "Tesselation", 10, 1, MAX_TESSELATION);
    evRegisterParameterFloat("width",  "Width", 100.0, 0.0, 9999999.9);
    evRegisterParameterFloat("height", "Height", 100.0, 0.0, 9999999.9);
	evRegisterParameterRadio("blend_select", "Lock Blend", 0, blend_select_string);
			
    evRegisterParameterFloat("blend",  "Blend Range", 5.0, 0.0, 9999999.9);
    evRegisterParameterFloat("blend_x",  "Blend Range X", 5.0, 0.0, 9999999.9);
    evRegisterParameterFloat("blend_y",  "Blend Range Y", 5.0, 0.0, 9999999.9);
	
    evRegisterParameterFloat("factor", "Blend Factor", 5.0, 1.0, 100.0);
    evRegisterParameterColor("color",  "Color", 0xFFFFFFFF);
}


//=========================================================================
//  PLUGIN_GUI_STATUS
//
//    is called if the GUI wants to get the current status of the 
//    plugin user interface
//
//=========================================================================
PLUGINFUNC void PLUGIN_GUI_STATUS(void *dataptr)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;
	
	if (data->blend_select == 0)
	{
		evSendGuiStatus("blend", true);
		evSendGuiStatus("blend_x", false);
		evSendGuiStatus("blend_y", false);
	}
	else
	{
		evSendGuiStatus("blend", false);
		evSendGuiStatus("blend_x", true);
		evSendGuiStatus("blend_y", true);
	}
}

/*=========================================================================

  PLUGIN_NEW_GEOM

  this function is called if the user wants to create a new object
  of this type.

=========================================================================*/

PLUGINFUNC void PLUGIN_NEW_GEOM(void *dataptr, int LOD)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;

    
    // we need a non linear change of the alpha
    float fade_factor[MAX_TESSELATION+1];
    
    int tesselation = data->tesselation;
    
    float tmp_factor = data->factor*data->factor / 5000.0;
    
    float divide = fexp(tmp_factor) - 1.0;
    for(int x=0;x<=tesselation;x++)
    {
		float test = x / (float)tesselation;
		fade_factor[x] = (fexp(test*test*tmp_factor) -1.0) / divide;
    }
    
    float width  = data->width / 2.0;
    float height = data->height / 2.0;
	
	float range_x, range_y;
	
	if (data->blend_select == 0)
	{
		range_x = data->blend_range;
		range_y = data->blend_range;
	}
	else
	{
		range_x = data->blend_range_x;
		range_y = data->blend_range_y;
	}
    if (range_x > width)
		range_x = width;
    if (range_y > height)
		range_y = height;


    // create new geometry object
    evNewGeom("Rect", EV_TRIANGLE_MESH, false, true, true);

    // no blending
    if (range_x == 0.0 && range_y == 0.0)
    {
		// set object normal
		evNormal(0., 0., 1.);

		// build a polygon
		evNewMesh(EV_TRIANGLE_STRIP);
		generate_square(data, fade_factor, MAX_VALUE_NONE, MAX_VALUE_NONE,
				-width, width, height, -height,
		        	255, 255, 255, 255);
    }
    else
    {
		// inner color has no alpha
		int inner_alpha = 255;
		int outer_alpha = RGBAColor(data->color).Alpha();

		// set object normal
		evNormal(0., 0., 1.);

		// top
		generate_square(data, fade_factor, MAX_VALUE_RIGHT, MAX_VALUE_BOTTOM, 
				-width, -width+range_x, height, height-range_y,
		        	outer_alpha, outer_alpha, inner_alpha, outer_alpha);
		generate_square(data, fade_factor, MAX_VALUE_NONE, MAX_VALUE_BOTTOM, 
				-width+range_x, width-range_x, height, height-range_y,
		        	outer_alpha, inner_alpha, inner_alpha, outer_alpha);
		generate_square(data, fade_factor, MAX_VALUE_LEFT, MAX_VALUE_BOTTOM, 
				 width-range_x, width, height, height-range_y,
		        	outer_alpha, inner_alpha, outer_alpha, outer_alpha);


		// middle
		generate_square(data, fade_factor, MAX_VALUE_RIGHT, MAX_VALUE_NONE, 
				-width, -width+range_x, height-range_y, -height+range_y,
		        	outer_alpha, outer_alpha, inner_alpha, inner_alpha);
		generate_square(data, fade_factor, MAX_VALUE_NONE, MAX_VALUE_NONE, 
				-width+range_x, width-range_x, height-range_y, -height+range_y,
		        	inner_alpha, inner_alpha, inner_alpha, inner_alpha);
		generate_square(data, fade_factor,  MAX_VALUE_LEFT, MAX_VALUE_NONE, 
				width-range_x, width, height-range_y, -height+range_y,
		        	inner_alpha, inner_alpha, outer_alpha, outer_alpha);


		// bottom
		generate_square(data, fade_factor, MAX_VALUE_RIGHT, MAX_VALUE_TOP, 
				-width, -width+range_x, -height+range_y, -height,
		        	outer_alpha, outer_alpha, outer_alpha, inner_alpha);
		generate_square(data, fade_factor, MAX_VALUE_NONE, MAX_VALUE_TOP, 
				-width+range_x, width-range_x, -height+range_y, -height,
		        	inner_alpha, outer_alpha, outer_alpha, inner_alpha);
		generate_square(data, fade_factor,  MAX_VALUE_LEFT, MAX_VALUE_TOP, 
				width-range_x, width, -height+range_y, -height,
		        	inner_alpha, outer_alpha, outer_alpha, outer_alpha);
    }

    evEndGeom();
}


// generate one square
void generate_square(PLUGIN_DATA* data, float fade_factor[], int max_value_width, int max_value_height, 
		    float left, float right, float top, float bottom,
		    int alpha_lt, int alpha_lb, int alpha_rb, int alpha_rt)
{
    float diff_width  = right - left;
    float diff_height = top - bottom;
    
    RGBAColor color = data->color;
    
    int alpha_diff_bottom = alpha_rb - alpha_lb;
    int alpha_diff_top    = alpha_rt - alpha_lt;

	float tesselation_x;
	if (max_value_width == MAX_VALUE_NONE)
	{
		tesselation_x = data->tesselation / 3;
		if (tesselation_x == 0)
			tesselation_x = 1;
	}
	else
		tesselation_x = data->tesselation;
	float tesselation_y;
	if (max_value_height == MAX_VALUE_NONE)
	{
		tesselation_y = data->tesselation / 3;
		if (tesselation_y == 0)
			tesselation_y = 1;
	}
	else
		tesselation_y = data->tesselation;
	
    register int x, y;
	for(x=0;x<tesselation_x;x++)
    {
		float factor_left = 0, factor_right = 0;

		float left_width  = left + diff_width*x/tesselation_x;
		float right_width = left + diff_width*(x+1)/tesselation_x;
	
		switch (max_value_width)
		{
	    	case MAX_VALUE_LEFT:
				factor_left  = fade_factor[x];
				factor_right = fade_factor[x+1];
				break;
	    	case MAX_VALUE_RIGHT:
				factor_left  = 1.0 - fade_factor[(int)tesselation_x-x];
				factor_right = 1.0 - fade_factor[(int)tesselation_x-x-1];
				break;
		}

		int left_alpha_bottom  = alpha_lb + alpha_diff_bottom * factor_left;
		int left_alpha_top     = alpha_lt + alpha_diff_top    * factor_left;
		int right_alpha_bottom = alpha_lb + alpha_diff_bottom * factor_right;
		int right_alpha_top    = alpha_lt + alpha_diff_top    * factor_right;

		int left_alpha_diff  = left_alpha_top-left_alpha_bottom;
		int right_alpha_diff = right_alpha_top-right_alpha_bottom;

		float factor_height = 0.0;

		evNewMesh(EV_TRIANGLE_STRIP);
		for(y=0;y<=tesselation_y;y++)
		{
	    	switch (max_value_height)
	    	{
				case MAX_VALUE_TOP:
			    	factor_height = 1.0 - fade_factor[(int)tesselation_y-y];
			    	break;
				case MAX_VALUE_BOTTOM:
			    	factor_height = fade_factor[y];
		    		break;
	    	}

	    	float current_height = bottom + diff_height*y/tesselation_y;
	    	color.SetAlpha(left_alpha_bottom+left_alpha_diff*factor_height);
	    	evColor(color);
	    	evVertex(left_width,  current_height, 0.0);
	    	color.SetAlpha(right_alpha_bottom+right_alpha_diff*factor_height);
	    	evColor(color);
	    	evVertex(right_width, current_height, 0.0);
		}
    }
}
