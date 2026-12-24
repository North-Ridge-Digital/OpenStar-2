#include <evObjects.h>
#include <evCommon.h>
#include <stdio.h>
#include <math.h>
#include <Misc.h>

#ifdef _WINNT
	#define _COLOR(l)		(((l) >> 24) | (((l)&0x00ff0000) >> 8) | (((l)&0x0000ff00) << 8) | ((l) << 24))
#else
	#define _COLOR(l)		(l)
#endif

static char* PLUGIN_NAME = "Colorize";
static char* PLUGIN_FOLDER = "Tools";

static void Colorize_objects(void*);
static void Rebuild_objects(void*);


struct PLUGIN_DATA
{
    int		colorize;
    int		anim_mode;
    RGBAColor   default_color;
    int		number_of_color1_a;
    int		number_of_color2_a;
    int		number_of_color3_a;
    int		number_of_color4_a;
    int		number_of_color5_a;
    int		number_of_color6_a;
    int		number_of_color7_a;
    int		number_of_color8_a;
    int		number_of_color9_a;
    int		number_of_color10_a;
    RGBAColor   color1_a;
    RGBAColor   color2_a;
    RGBAColor   color3_a;
    RGBAColor   color4_a;
    RGBAColor   color5_a;
    RGBAColor   color6_a;
    RGBAColor   color7_a;
    RGBAColor   color8_a;
    RGBAColor   color9_a;
    RGBAColor   color10_a;
    int		number_of_color1_b;
    int		number_of_color2_b;
    int		number_of_color3_b;
    int		number_of_color4_b;
    int		number_of_color5_b;
    int		number_of_color6_b;
    int		number_of_color7_b;
    int		number_of_color8_b;
    int		number_of_color9_b;
    int		number_of_color10_b;
    RGBAColor   color1_b;
    RGBAColor   color2_b;
    RGBAColor   color3_b;
    RGBAColor   color4_b;
    RGBAColor   color5_b;
    RGBAColor   color6_b;
    RGBAColor   color7_b;
    RGBAColor   color8_b;
    RGBAColor   color9_b;
    RGBAColor   color10_b;

    int		old_colorize;
    int		number_of_objects;
    MATERIAL*   color_objects;
    RGBAColor*  current_colors;
    RGBAColor*  target_colors;
    int*	was_animated;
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
    // create value array for radio button
    // be sure to terminate with NULL
    const char* apchAnimTypes[] = {"Left", "Right", "Center", "Left+Right", NULL};
    evRegisterPlugin(PLUGIN_NAME);
	evRegisterPluginFolder(PLUGIN_FOLDER);
    evRegisterPluginType(EV_FUNCTION);
    evRegisterParameterInt("colorize",	    "Colorize", 0, 0, 5000);
    evRegisterParameterRadio("anim_type",   "Animation Start", 0, apchAnimTypes);
    evRegisterParameterColor("default",	    "Default Color", 0xFFFFFFFF);
    evRegisterParameterInt("size1_a",	    "Num Color1 A", 0, 0, 1000);
    evRegisterParameterInt("size2_a",	    "Num Color2 A", 0, 0, 1000);
    evRegisterParameterInt("size3_a",	    "Num Color3 A", 0, 0, 1000);
    evRegisterParameterInt("size4_a",	    "Num Color4 A", 0, 0, 1000);
    evRegisterParameterInt("size5_a",	    "Num Color5 A", 0, 0, 1000);
    evRegisterParameterInt("size6_a",	    "Num Color6 A", 0, 0, 1000);
    evRegisterParameterInt("size7_a",	    "Num Color7 A", 0, 0, 1000);
    evRegisterParameterInt("size8_a",	    "Num Color8 A", 0, 0, 1000);
    evRegisterParameterInt("size9_a",	    "Num Color9 A", 0, 0, 1000);
    evRegisterParameterInt("size10_a",	    "Num Color10 A", 0, 0, 1000);
    evRegisterParameterColor("color1_a",    "Color1 A", _COLOR(0xF00000FF));
    evRegisterParameterColor("color2_a",    "Color2 A", _COLOR(0x00F000FF));
    evRegisterParameterColor("color3_a",    "Color3 A", _COLOR(0x0000F0FF));
    evRegisterParameterColor("color4_a",    "Color4 A", _COLOR(0xF0F000FF));
    evRegisterParameterColor("color5_a",    "Color5 A", _COLOR(0xF000F0FF));
    evRegisterParameterColor("color6_a",    "Color6 A", _COLOR(0xF000F0FF));
    evRegisterParameterColor("color7_a",    "Color7 A", _COLOR(0xF000F0FF));
    evRegisterParameterColor("color8_a",    "Color8 A", _COLOR(0xF000F0FF));
    evRegisterParameterColor("color9_a",    "Color9 A", _COLOR(0xF000F0FF));
    evRegisterParameterColor("color10_a",    "Color10 A", _COLOR(0xF000F0FF));
    evRegisterParameterInt("size1_b",	    "Num Color1 B", 0, 0, 1000);
    evRegisterParameterInt("size2_b",	    "Num Color2 B", 0, 0, 1000);
    evRegisterParameterInt("size3_b",	    "Num Color3 B", 0, 0, 1000);
    evRegisterParameterInt("size4_b",	    "Num Color4 B", 0, 0, 1000);
    evRegisterParameterInt("size5_b",	    "Num Color5 B", 0, 0, 1000);
    evRegisterParameterInt("size6_b",	    "Num Color6 B", 0, 0, 1000);
    evRegisterParameterInt("size7_b",	    "Num Color7 B", 0, 0, 1000);
    evRegisterParameterInt("size8_b",	    "Num Color8 B", 0, 0, 1000);
    evRegisterParameterInt("size9_b",	    "Num Color9 B", 0, 0, 1000);
    evRegisterParameterInt("size10_b",	    "Num Color10 B", 0, 0, 1000);
    evRegisterParameterColor("color1_b",    "Color1 B", _COLOR(0xF00000FF));
    evRegisterParameterColor("color2_b",    "Color2 B", _COLOR(0x00F000FF));
    evRegisterParameterColor("color3_b",    "Color3 B", _COLOR(0x0000F0FF));
    evRegisterParameterColor("color4_b",    "Color4 B", _COLOR(0xF0F000FF));
    evRegisterParameterColor("color5_b",    "Color5 B", _COLOR(0xF000F0FF));
    evRegisterParameterColor("color6_b",    "Color6 B", _COLOR(0xF000F0FF));
    evRegisterParameterColor("color7_b",    "Color7 B", _COLOR(0xF000F0FF));
    evRegisterParameterColor("color8_b",    "Color8 B", _COLOR(0xF000F0FF));
    evRegisterParameterColor("color9_b",    "Color9 B", _COLOR(0xF000F0FF));
    evRegisterParameterColor("color10_b",    "Color10 B", _COLOR(0xF000F0FF));
    evRegisterPushButton("rebuild", "Rebuild", 1);
    evRegisterUserData	    (sizeof(int));
    evRegisterUserData	    (sizeof(int));
    evRegisterUserData	    (sizeof(MATERIAL*));
    evRegisterUserData	    (sizeof(RGBAColor*));
    evRegisterUserData	    (sizeof(RGBAColor*));
    evRegisterUserData	    (sizeof(int*));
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

    data->old_colorize = -1;
    int num_a = data->number_of_color1_a +
	        data->number_of_color2_a +
	        data->number_of_color3_a +
	        data->number_of_color4_a +
	        data->number_of_color5_a +
	        data->number_of_color6_a +
	        data->number_of_color7_a +
	        data->number_of_color8_a +
	        data->number_of_color9_a +
	        data->number_of_color10_a;
    int num_b = data->number_of_color1_b +
	        data->number_of_color2_b +
	        data->number_of_color3_b +
	        data->number_of_color4_b +
	        data->number_of_color5_b +
	        data->number_of_color6_b +
	        data->number_of_color7_b +
	        data->number_of_color8_b +
	        data->number_of_color9_b +
	        data->number_of_color10_b;

    data->number_of_objects = 0;
    data->color_objects = NULL;
    data->current_colors = NULL;
    data->target_colors = NULL;
    data->was_animated = NULL;
    
    Rebuild_objects(dataptr);
}


/*=========================================================================

  PLUGIN_CHANGED_CALLBACK
  
  this function is called every time the user changes a parameter
  int par_number: which parameter was it

=========================================================================*/
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *dataptr, int par_number)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;
    
    Colorize_objects(dataptr);
}


/*=========================================================================

  PLUGIN_CLEANUP_FUNCTION
  
  this function is called when the Plugin object is deleted. Free all memory now!!!

=========================================================================*/
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *dataptr)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;

    if (data->color_objects != NULL)
    {
		delete []data->color_objects;
		delete []data->current_colors;
		delete []data->target_colors;
		delete []data->was_animated;
    }
}


/*=========================================================================

  PLUGIN_EXEC_PER_FIELD
  
  this function is called every field

=========================================================================*/
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *dataptr)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;

	if (data->old_colorize != data->colorize)
		Colorize_objects(dataptr);
}


PLUGINFUNC void PLUGIN_EXEC_ACTION(void *dataptr, int handle)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;
    
    Rebuild_objects(dataptr);
}


void Colorize_objects(void *dataptr)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;

    // which objects should be colorized
    int colorize = data->colorize;
    if (colorize > data->number_of_objects)
		colorize = data->number_of_objects;
    
    MATERIAL* tmp_color_objects   = data->color_objects;
    RGBAColor* tmp_target_colors  = data->target_colors;
    RGBAColor* tmp_current_colors = data->current_colors;
    int x, y, z;
    
    // how many objects do we have in our plugin
    int max_objects = data->number_of_objects;

	// to copy alpha values
	float alpha;

    // do the different animations
    switch (data->anim_mode)
    {
	case 0: // animate from the left
	    for(x=0; x<max_objects; x++)
	    {
			if (x < colorize && data->was_animated[x] == 0)
			{
		    	data->color_objects[x].set_color(_COLOR(data->target_colors[x]));

				// set alpha value
				alpha = (float) data->target_colors [x].Alpha () / 2.5;
				data->color_objects [x].set_alpha (alpha);

		    	data->was_animated[x] = 1;
			}
			if (!(x < colorize) && data->was_animated[x] == 1)
			{
		    	data->color_objects[x].set_color(_COLOR(data->current_colors[x]));

				// set alpha value
				alpha = (float) data->current_colors [x].Alpha () / 2.5;
				data->color_objects [x].set_alpha (alpha);

		    	data->was_animated[x] = 0;
			}
	    }
	    break;
	    
	case 1: // animate from the right
	    y = data->number_of_objects -1 - colorize;
	    for(x=0; x<max_objects; x++)
	    {
			if (x > y && data->was_animated[x] == 0)
			{
		    	data->color_objects[x].set_color(_COLOR(data->target_colors[x]));

				// set alpha value
				alpha = (float) data->target_colors [x].Alpha () / 2.5;
				data->color_objects [x].set_alpha (alpha);

		    	data->was_animated[x] = 1;
			}
			if (!(x > y) && data->was_animated[x] == 1)
			{
		    	data->color_objects[x].set_color(_COLOR(data->current_colors[x]));

				// set alpha value
				alpha = (float) data->current_colors [x].Alpha () / 2.5;
				data->color_objects [x].set_alpha (alpha);

		    	data->was_animated[x] = 0;
			}
	    }
	    break;

	case 2: // animate from the center to the borders
	    y = data->number_of_objects / 2 - colorize / 2;
	    z = y + colorize;	    
	    for(x=0; x<max_objects; x++)
	    {
			if (x >= y && x < z && data->was_animated[x] == 0)
			{
		    	data->color_objects[x].set_color(_COLOR(data->target_colors[x]));

				// set alpha value
				alpha = (float) data->target_colors [x].Alpha () / 2.5;
				data->color_objects [x].set_alpha (alpha);

		    	data->was_animated[x] = 1;
			}
			if (!(x >= y && x < z) && data->was_animated[x] == 1)
			{
		    	data->color_objects[x].set_color(_COLOR(data->current_colors[x]));

				// set alpha value
				alpha = (float) data->current_colors [x].Alpha () / 2.5;
				data->color_objects [x].set_alpha (alpha);

		    	data->was_animated[x] = 0;
			}
	    }
	    break;

	case 3: // animate from the borders to the center
	    y = colorize / 2 + colorize % 2; // add the remainder of col/2 to be able to
					     // display odd numbers of colorize
	    z = data->number_of_objects -1 - colorize / 2;
	    for(x=0; x<max_objects; x++)
	    {
			if ((x < y || x > z) && data->was_animated[x] == 0)
			{
		    	data->color_objects[x].set_color(_COLOR(data->target_colors[x]));

				// set alpha value
				alpha = (float) data->target_colors [x].Alpha () / 2.5;
				data->color_objects [x].set_alpha (alpha);

		    	data->was_animated[x] = 1;
			}
			if (!(x < y || x > z) && data->was_animated[x] == 1)
			{
		    	data->color_objects[x].set_color(_COLOR(data->current_colors[x]));

				// set alpha value
				alpha = (float) data->current_colors [x].Alpha () / 2.5;
				data->color_objects [x].set_alpha (alpha);

		    	data->was_animated[x] = 0;
			}
	    }
	    break;
    }
    
    data->old_colorize = data->colorize;

    // redraw the scene
    SCENE::redraw();
}


// rebuild the objects
void Rebuild_objects(void *dataptr)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;

    // how many objects do we have
    int color_number_a = data->number_of_color1_a +
		         data->number_of_color2_a +
		         data->number_of_color3_a +
		         data->number_of_color4_a +
		         data->number_of_color5_a +
		         data->number_of_color6_a +
		         data->number_of_color7_a +
		         data->number_of_color8_a +
		         data->number_of_color9_a +
		         data->number_of_color10_a;

    int color_number_b = data->number_of_color1_b +
		         data->number_of_color2_b +
		         data->number_of_color3_b +
		         data->number_of_color4_b +
		         data->number_of_color5_b +
		         data->number_of_color6_b +
		         data->number_of_color7_b +
		         data->number_of_color8_b +
		         data->number_of_color9_b +
		         data->number_of_color10_b;

    int color_number = color_number_a;
    if (color_number_a < color_number_b)
		color_number = color_number_b;

    // we are not allowed to have 0 elements
    if (color_number == 0)
	    color_number = 1;

    // allocate memory
    if (color_number != data->number_of_objects)
    {
		if (data->color_objects != NULL)
		{
	    	delete []data->color_objects;
	    	delete []data->current_colors;
	    	delete []data->target_colors;
	    	delete []data->was_animated;
		}

		data->number_of_objects = color_number;
		data->color_objects  = new MATERIAL[color_number];
		data->current_colors = new RGBAColor[color_number];
		data->target_colors  = new RGBAColor[color_number];
		data->was_animated   = new int[color_number];
    }
    
        
    int counter1, counter2, counter3, counter4, counter5, counter6, counter7, counter8, counter9, counter10, x;
    
    // build the current colors
    counter1 = data->number_of_color1_a;
    counter2 = data->number_of_color2_a;
    counter3 = data->number_of_color3_a;
    counter4 = data->number_of_color4_a;
    counter5 = data->number_of_color5_a;
    counter6 = data->number_of_color6_a;
    counter7 = data->number_of_color7_a;
    counter8 = data->number_of_color8_a;
    counter9 = data->number_of_color9_a;
    counter10 = data->number_of_color10_a;
    
    float alpha;

    for(x=0; x<color_number; x++)
    {
	    // initialize the objects animation state
        if (x < data->colorize)
    	    data->was_animated[x] = 0;
        else
    	    data->was_animated[x] = 1;

	    if (counter1 > 0)
	    {
	        data->current_colors[x] = data->color1_a;
            counter1--;
	    }
	    else if (counter2 > 0)
	    {
	        data->current_colors[x] = data->color2_a;
	        counter2--;
	    }
	    else if (counter3 > 0)
	    {
	        data->current_colors[x] = data->color3_a;
	        counter3--;
	    }
	    else if (counter4 > 0)
	    {
	        data->current_colors[x] = data->color4_a;
	        counter4--;
	    }
	    else if (counter5 > 0)
	    {
	        data->current_colors[x] = data->color5_a;
	        counter5--;
	    }
	    else if (counter6 > 0)
	    {
	        data->current_colors[x] = data->color6_a;
	        counter6--;
	    }
	    else if (counter7 > 0)
	    {
	        data->current_colors[x] = data->color7_a;
	        counter7--;
	    }
	    else if (counter8 > 0)
	    {
	        data->current_colors[x] = data->color8_a;
	        counter8--;
	    }
	    else if (counter9 > 0)
	    {
	        data->current_colors[x] = data->color9_a;
	        counter9--;
	    }
	    else if (counter10 > 0)
	    {
	        data->current_colors[x] = data->color10_a;
	        counter10--;
	    }
	    else
	        data->current_colors[x] = data->default_color;
    }


    // build the target colors
    counter1 = data->number_of_color1_b;
    counter2 = data->number_of_color2_b;
    counter3 = data->number_of_color3_b;
    counter4 = data->number_of_color4_b;
    counter5 = data->number_of_color5_b;
    counter6 = data->number_of_color6_b;
    counter7 = data->number_of_color7_b;
    counter8 = data->number_of_color8_b;
    counter9 = data->number_of_color9_b;
    counter10 = data->number_of_color10_b;

    for(x=0; x<color_number; x++)
    {
		if (counter1 > 0)
		{
	    	data->target_colors[x] = data->color1_b;
	    	counter1--;
		}
		else if (counter2 > 0)
		{
	    	data->target_colors[x] = data->color2_b;
	    	counter2--;
		}
		else if (counter3 > 0)
		{
	    	data->target_colors[x] = data->color3_b;
	    	counter3--;
		}
		else if (counter4 > 0)
		{
	    	data->target_colors[x] = data->color4_b;
	    	counter4--;
		}
		else if (counter5 > 0)
		{
	    	data->target_colors[x] = data->color5_b;
	    	counter5--;
		}
		else if (counter6 > 0)
		{
	    	data->target_colors[x] = data->color6_b;
	    	counter6--;
		}
		else if (counter7 > 0)
		{
	    	data->target_colors[x] = data->color7_b;
	    	counter7--;
		}
		else if (counter8 > 0)
		{
	    	data->target_colors[x] = data->color8_b;
	    	counter8--;
		}
		else if (counter9 > 0)
		{
	    	data->target_colors[x] = data->color9_b;
	    	counter9--;
		}
		else if (counter10 > 0)
		{
	    	data->target_colors[x] = data->color10_b;
	    	counter10--;
		}
		else
	    	data->target_colors[x] = data->default_color;
   	}

    
    // get the color objects from everest and set the current color
    CONTAINER root;
    root.local();
    root.level_down();

    // get all the material objects from Everest
    x = 0;
    while(root.valid() && x < color_number)
    {
		data->color_objects[x] = root;
		root.next();
		x++;
    }
    
    // colorize the objects now
    Colorize_objects(dataptr);
}
