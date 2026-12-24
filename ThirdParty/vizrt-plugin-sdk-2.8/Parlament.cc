#include <evObjects.h>
#include <evCommon.h>
#include <stdio.h>
#include <math.h>

static char* PLUGIN_NAME = "Parlament";
static char* PLUGIN_FOLDER = "Tools";

static void Rebuild_geometry(void*, bool create_geom);


#define MAX_NUMBER_OF_ROWS  50

struct PLUGIN_DATA
{
    int 	number_of_elements;	   
    int 	number_of_rows;	   
    float	inner_radius;
    float	outer_radius;
    float	start_angle;
    float	end_angle;

    float	old_inner_radius;
    float	old_outer_radius;
    float	old_start_angle;
    float	old_end_angle;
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
    evRegisterParameterInt("n_of_el",	    "Number Of Elements", 40, 1, 1000);
    evRegisterParameterInt("n_of_row",	    "Number Of Rows", 3, 1, MAX_NUMBER_OF_ROWS);
    evRegisterPushButton("rebuild", "Rebuild Geometry", 1);
    evRegisterParameterFloat("in_rad",	    "Inner Radius", 70., 0., 10000.);
    evRegisterParameterFloat("out_rad",	    "Outer Radius", 200., 0., 10000.);
    evRegisterParameterFloat("start_angle", "Start Angle", -90., -180., 180.);
    evRegisterParameterFloat("end_angle",   "End Angle", 90., -180., 180.);
    evRegisterUserData	    (sizeof(float));
    evRegisterUserData	    (sizeof(float));
    evRegisterUserData	    (sizeof(float));
    evRegisterUserData	    (sizeof(float));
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

    // itialize the old fields
    data->old_inner_radius = data->inner_radius -1.0;
    data->old_outer_radius = data->outer_radius -1.0;
    data->old_start_angle  = data->start_angle -1.0;
    data->old_end_angle    = data->end_angle -1.0;

    Rebuild_geometry(dataptr, true);
}

//=========================================================================
//  PLUGIN_CHANGED_CALLBACK
//
//    is called if a parameter in the GUI was changed
// 	  par_number is the index of the parameter that was changed
//	  this index starts from 0 and increases by each registered parameter
//	  calling evRegisterParameter<Type>
//
//=========================================================================
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *dataptr, int par_number)
{
	PLUGIN_EXEC_PER_FIELD(dataptr);
}


PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *dataptr)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;

    // rebuild if a value has changed
    if (data->inner_radius != data->old_inner_radius ||
		data->outer_radius != data->old_outer_radius ||
		data->start_angle  != data->old_start_angle ||
		data->end_angle    != data->old_end_angle)
    {
		// if we inner and outer radius are invalid and the inner radius was changed, update the outer radius
		if (data->inner_radius > data->outer_radius && data->inner_radius != data->old_inner_radius)
	    	data->outer_radius = data->inner_radius;
		// if we inner and outer radius are invalid and the outer radius was changed, update the inner radius
		if (data->inner_radius > data->outer_radius && data->outer_radius != data->old_outer_radius)
	    	data->inner_radius = data->outer_radius;

		 Rebuild_geometry(dataptr, false);
    }
}


PLUGINFUNC void PLUGIN_EXEC_ACTION(void *dataptr, int handle)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;

    if (handle == 1)
        Rebuild_geometry(dataptr, true);
}



void Rebuild_geometry(void *dataptr, bool create_geom)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;

    // start at my container
    CONTAINER root;
    root.local();

    // get the geometry and the material of the container
    GEOMETRY geometry;
    geometry = root;

    // without geometry this is useless
    if (!geometry.valid())
		return;

    // switch the geometry of the root container inactive
    root.set_geometry_active(false);

    MATERIAL material;
    material = root;
    
    POSITION work_position;
    ROTATION work_rotation;


    // setup calculation of object placement
    int rows = data->number_of_rows;
    
    // how much radius offset do we have for each row
    float row_offset = (data->outer_radius - data->inner_radius) / (float)rows;

    // the angles
    float start_angle_rad   = data->start_angle / 180.0 * M_PI;
    float end_angle_rad	    = data->end_angle   / 180.0 * M_PI;
    float angle_size_rad    = end_angle_rad - start_angle_rad;
    
    
    // calculate the total length where we can place objects and the length of each row
    int tmp;
    float total_length = 0.0;
    float row_length[MAX_NUMBER_OF_ROWS];
    float row_length_per_object[MAX_NUMBER_OF_ROWS];
    for(tmp=0; tmp<rows; tmp++)
    {
		row_length[tmp] = (row_offset * tmp + data->inner_radius) * angle_size_rad;
		total_length += row_length[tmp];
    }
    
    // how much space do we have for each object
    float rows_to_place;
    if (fabs(data->end_angle - data->start_angle) == 360.0)
		rows_to_place = data->number_of_elements;
    else
		rows_to_place = data->number_of_elements - rows;
 	
    
    float length_per_object = total_length / rows_to_place;
    
    // arrange the seats per row
    int number_of_seats_placed=0;
    for(tmp=0; tmp<rows; tmp++)
    {
		int number_seat_of_row = row_length[tmp] / length_per_object;
		if (row_length[tmp] / length_per_object - number_seat_of_row > 0.5)
	    	number_seat_of_row++;

		number_of_seats_placed += number_seat_of_row;
		row_length_per_object[tmp] = row_length[tmp] / (float)number_seat_of_row;
    }    
    
    // did we loose any seats (because of rounding), add the seats to row 0
    if (number_of_seats_placed != rows_to_place)
    {
		int number_seat_of_row = row_length[rows-1] / length_per_object;
		if (row_length[rows-1] / length_per_object - number_seat_of_row > 0.5)
	    	number_seat_of_row++;
		number_seat_of_row += rows_to_place - number_of_seats_placed;

		row_length_per_object[rows-1] = row_length[rows-1] / (float)number_seat_of_row;
    }
    

    // get rid of all containers under the container where the plugin is
    if (create_geom)
		root.delete_under();

    // add the containers
    CONTAINER work = root;
    
    if (create_geom)
		work.add_level_down();
    else
		work.level_down();
    
    
    char string[20];
    
    int row_filled[MAX_NUMBER_OF_ROWS];
    for(tmp=0; tmp<rows; tmp++)
    {
		row_filled[tmp] = 0;
    }
    
    
    // process all the objects
    int object = data->number_of_elements-1;
    while(1)
    {
		// add the geom and the material
		if (create_geom)
		{
	    	if (geometry.valid())
				work.set_geometry(geometry);
	    	if (material.valid())
				work.set_material(material);

	    	sprintf(string, "%d", data->number_of_elements-object);
	    	work.set_name(string);
		}

		work_position = work;
		work_rotation = work;

		// find which row we should will
		int fill_row=0;
		float min_filled_factor = 100.0;
		for(tmp=0; tmp<rows; tmp++)
		{
	    	float factor = row_filled[tmp] * row_length_per_object[tmp] / row_length[tmp];
	    	if (factor < min_filled_factor)
	    	{
				min_filled_factor = factor;
				fill_row = tmp;
	    	}
		}

		// fill object into row <fill_row>
		float factor = row_filled[fill_row] * row_length_per_object[fill_row] / row_length[fill_row];
		float angle = (end_angle_rad - start_angle_rad) * factor + start_angle_rad;

		float radius = row_offset * fill_row + data->inner_radius;

		float pos_x = radius * sin(angle);
		float pos_z = radius * cos(angle);

		row_filled[fill_row]++;

		// calculate the position
		work_position.set(pos_x, pos_z, 0.0);
		work_rotation.set(0.0, 0.0, -angle*180.0/M_PI);

		if (object == 0)
	    	break;

		object--;

		if (create_geom)
	    	work.add_next();
		else
	    	work.next();
    }
    

    data->old_inner_radius = data->inner_radius;
    data->old_outer_radius = data->outer_radius;
    data->old_start_angle  = data->start_angle;
    data->old_end_angle    = data->end_angle;
	
	// w4e created new geometry, so rebuild the SCENETREE in the GUI
	if (create_geom)
	{
		GUI_COMMANDS::tree_editor_update();
		
		// close the toplevel container
		GUI_COMMANDS::container_set_open(root, false);
	}
	
    // cause the scene to redraw
	SCENE::redraw();
}
