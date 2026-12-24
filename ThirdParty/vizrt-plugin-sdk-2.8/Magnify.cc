#include <evObjects.h>
#include <evCommon.h>
#include <stdio.h>
#include <math.h>

static char* PLUGIN_NAME = "Magnify";
static char* PLUGIN_FOLDER = "Tools";


struct PLUGIN_DATA
{
    float scale;
    int   effect_type;
    float effect_value;
    float alpha;
    POSITION magnify_position;
    SCALING  magnify_scaling;
    TEXTURE  parent_texture;
    TEXTURE  magnify_texture;
    ALPHA    magnify_alpha;
    float old_effect_type;
    float old_alpha;
    bool initialize;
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
    const char* effect_types[] = { "No Effect", "Blur", "Pixel", NULL };

    evRegisterPlugin(PLUGIN_NAME);
    evRegisterPluginFolder(PLUGIN_FOLDER);
    evRegisterPluginType(EV_FUNCTION);
    evRegisterParameterFloat("scale",  "Scale", 1.0, 0.1, 100.0);
    evRegisterParameterRadio("effect_type", "Effect Type", 0, effect_types);
    evRegisterParameterFloat("effect_value", "Effect Value", 0.0, 0.0, 100.0);
    evRegisterParameterFloat("alpha", "Alpha", 100.0, 0.0, 100.0);
    evRegisterPushButton("rebuild", "Rebuild", 1);

    evRegisterUserData	    (sizeof(POSITION));
    evRegisterUserData	    (sizeof(SCALING));
    evRegisterUserData	    (sizeof(TEXTURE));
    evRegisterUserData	    (sizeof(TEXTURE));
    evRegisterUserData	    (sizeof(ALPHA));
    evRegisterUserData	    (sizeof(float));
    evRegisterUserData	    (sizeof(float));
    evRegisterUserData	    (sizeof(bool));
}


/*=========================================================================

  PLUGIN_CHANGED_CALLBACK
  
  this function is called every time the user changes a plugin parameter

=========================================================================*/
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *dataptr, int par_number)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;

    // if we changed the geometry type, rebuild the plugin
    if (par_number == 4)
    {
	data->initialize = true;
	PLUGIN_EXEC_PER_FIELD(data);
    }

    // redraw the scene
    SCENE::redraw();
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

    data->initialize = true;
}


/*=========================================================================

  PLUGIN_EXEC_PER_FIELD
  
  this function is called every time everest prepares 
  the scene for rendering

=========================================================================*/
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *dataptr)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;

    // initialize the plugin
    // this is not done in PLUGIN_INIT_FUNCTION, because we search containers in the tree
    // and they may not be here when we load a scene and the plugin is created
    if (data->initialize)
    {
		// get the handle to you the parent container
		CONTAINER parent_container;
		parent_container.local();
		parent_container.level_up();

		// set up the texture
		TEXTURE texture;
		data->parent_texture = parent_container;

		// do we have a texture?
		if (!data->parent_texture.valid())
	    	GUI_COMMANDS::send_error_msg("PLUGIN Magnify: Texture needed on parent Container\n");

		// check the mapping type
		int map_type=0;
		data->parent_texture.get_map_type(&map_type);
		if (map_type != TEXTURE::MAP_LINEAR)
	    	GUI_COMMANDS::send_error_msg("PLUGIN Magnify: Parent texture needs linear mapping type\n");


		// get the magnify container
		CONTAINER mag_container;
		mag_container.local();

		// set the texture into my magnify container
		mag_container.set_texture(data->parent_texture);

		// the texture we have must be mipmap to be able to do the effects
		TEXTURE tmp;
		tmp = mag_container;
		tmp.set_qual_type(TEXTURE::QUAL_MIPMAP);

		// get the alpha of the container
		ALPHA alpha;
		alpha = mag_container;

		// create a alpha, because the container does not have one
		if (!alpha.valid())
	    	mag_container.create_alpha();

		// get the position-, scaling- and texture object out of the container
		mag_container.get_position(data->magnify_position);
		mag_container.get_scaling(data->magnify_scaling);
		mag_container.get_texture(data->magnify_texture);
		mag_container.get_alpha(data->magnify_alpha);

		// update the container editor, because we added properties to the container
		GUI_COMMANDS::container_editor_update(mag_container);

		// make sure that the old value are initialized right
		data->old_effect_type = data->effect_type-1;
		data->old_alpha       = data->alpha-1;

		data->initialize = false;
    }

    // get the position of the object
	float pos_x, pos_y, pos_z;
    data->magnify_position.get(&pos_x, &pos_y, &pos_z);

    // get the scaling of the object
	float scale_x, scale_y, scale_z;
	data->magnify_scaling.get(&scale_x, &scale_y, &scale_z);

    // these are the two important textures
    TEXTURE parent_texture  = data->parent_texture;
    TEXTURE magnify_texture = data->magnify_texture;

    // the parent position
    float parent_scale_x, parent_scale_y;
    parent_texture.get_map_scale_x(&parent_scale_x);
    parent_texture.get_map_scale_y(&parent_scale_y);    
    
    // the parent scaling
    float parent_pos_x, parent_pos_y;
    parent_texture.get_map_pos_x(&parent_pos_x);
    parent_texture.get_map_pos_y(&parent_pos_y);    
    
    // set the scaling of the magnify texture
    float texture_scale_x = data->scale / scale_x;
    float texture_scale_y = data->scale / scale_y;
    magnify_texture.set_map_scale_x(texture_scale_x * parent_scale_x);
    magnify_texture.set_map_scale_y(texture_scale_y * parent_scale_y);    

    // set the position of the magnify texture
    magnify_texture.set_map_pos_x((-pos_x * texture_scale_x / 10.0) + parent_pos_x * texture_scale_x);
    magnify_texture.set_map_pos_y((-pos_y * texture_scale_y / 10.0) + parent_pos_y * texture_scale_y);
    
    // copy the linear z-mapping rotation from,the parent to the magnify object
    float rot_z;
    parent_texture.get_map_rot_z(&rot_z);
    magnify_texture.set_map_rot_z(rot_z);
    
    
    // set the texture effects
    if (data->effect_type != data->old_effect_type)
    {
		if (data->effect_type == 2)
	    	magnify_texture.set_effect_type(TEXTURE::EFFECT_MOSAIC);
		else
	    	magnify_texture.set_effect_type(TEXTURE::EFFECT_BLUR);

		data->old_effect_type = data->effect_type;
    }
    if (data->effect_type == 0)
		magnify_texture.set_effect_value(0.0);
    else   
		magnify_texture.set_effect_value(data->effect_value);
    
    // set the transparency of the magnify object
    if (data->alpha != data->old_alpha)
    {
		data->magnify_alpha.set(data->alpha);
		data->old_alpha = data->alpha;
    }
}


PLUGINFUNC void PLUGIN_EXEC_ACTION(void *dataptr, int handle)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;

    // reinitialize the plugin
    PLUGIN_INIT_FUNCTION(dataptr);

    // redraw the scene
    SCENE::redraw();
}


