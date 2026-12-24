#include <evCommon.h>
#include <evGeom.h>
#include <stdio.h>
#include <math.h>

static char* PLUGIN_NAME = "Sphere";


struct PLUGIN_DATA
{
    int		    tesselation;	    // how many corners do we have
    float	    rotation_lon;
    float	    angle_lon;		    //opening angle
    int		    texture;	    // how to map texture
};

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
    // create value array for radio button
    // be sure to terminate with NULL
    const char* name_array[] = {"Absolute", "Relative", "Centred", NULL};

    evRegisterPlugin(PLUGIN_NAME);
    
    evRegisterParameterInt  ("tesselation", "Tesselation", 40, 3, 360);
    evRegisterParameterFloat  ("rotation_lon", "Rotation", 0.0, 0.0, 360.0);
    evRegisterParameterFloat  ("angle_lon", "Open Angle", 0.0, 0.0, 360.0);
    evRegisterParameterRadio  ("texture", "Texture", 0, name_array);
}



/*=========================================================================

  PLUGIN_NEW_GEOM

  this function is called if the user wants to create a new object
  of this type.

=========================================================================*/

PLUGINFUNC void PLUGIN_NEW_GEOM(void *dataptr, int LOD)
{
    struct POINTS
    {
	float	x;
	float	y;
	float	z;
    } *vertices;
    int vert = 0;
    int lon = 0;
    int lat = 0;
    int i = 0;
    int step = 0;
    float ty = 0.0, ty_offset = 0.0;
    int offset_lat = 0;
    float anglex = 0.0, angley = 0.0, angley_offset = 0.0;
    float open_lon = 0.0;
    float rot_lon = 0.0;

    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;
    
    float div[6] = { 1.0, 1.6, 2.0, 2.6, 4.0, 5.3 };

    step = float(data->tesselation) / div[LOD];
    
    if (step < 3)
	step = 3;
    
    // create new geometry object
    evNewGeom("SPHERE", EV_TRIANGLE_MESH, true, true, false);
    
    rot_lon = (2.0*M_PI)/(360.0/data->rotation_lon);
    open_lon = 2.0* M_PI - M_PI / (180.0/data->angle_lon);
    
    vertices = new POINTS[(step+1) * (step+1)];

    vert = 0;
    // latitude
    for (lat = 0; lat <= step; lat++)
    {
	angley = M_PI*(float)lat/(float)step;
	angley -= M_PI / 2.0;
	
	// longitude
	for (lon = 0; lon <= step; lon++)
	{
	    anglex = rot_lon + open_lon * (float)lon/(float)step - open_lon;
	    anglex -= M_PI / 2.0;
	    vertices[vert].x = fcos(anglex) * fcos(angley) * 50.0; 
	    vertices[vert].y = fsin(angley) * 50.0;
	    vertices[vert].z = fsin(anglex) * fcos(angley) * 50.0;
	    vert++;
	}
    }
    
    offset_lat = step + 1;

    i = offset_lat;
    for (lat = 1; lat <= step; lat++)
    {
	angley = M_PI*(float)lat/(float)step;
	angley -= M_PI / 2.0;
	angley_offset = M_PI*(float)(lat-1)/(float)step;
	angley_offset -= M_PI / 2.0;
	
	ty = (1.0/step)*lat;
	ty_offset = (1.0/step)*(lat-1);
	
	evNewMesh(EV_TRIANGLE_STRIP);

	for (lon = 0; lon <= step; lon++)
	{
	    anglex = rot_lon + open_lon * (float)lon/(float)step - open_lon;
	    anglex -= M_PI / 2.0;
	    
	    evNormal(fcos(anglex) * fcos(angley_offset), 
		     fsin(angley_offset),
		     fsin(anglex) * fcos(angley_offset));
	    if (data->texture == 0)
		evTexCoord(1.0 - (1.0/step)*lon, ty_offset);
	    if (data->texture == 1)
	    {
		float factor = data->angle_lon / 360.0;
		float start = 1.0 - factor;
		evTexCoord(start - (start/step)*lon, ty_offset);
	    }
	    if (data->texture == 2)
	    {
		float factor = data->angle_lon / 360.0;
		float start = 0.5 + (1.0-factor)/2.0;
		evTexCoord(start - ((1.0-factor)/step)*lon, ty_offset);
	    }
	    evVertex(vertices[i - offset_lat].x, vertices[i - offset_lat].y, vertices[i - offset_lat].z);
	    
	    evNormal(fcos(anglex) * fcos(angley), 
		     fsin(angley),
		     fsin(anglex) * fcos(angley));
	    if (data->texture == 0)
		evTexCoord(1.0 - (1.0/step)*lon, ty);
	    if (data->texture == 1)
	    {
		float factor = data->angle_lon / 360.0;
		float start = 1.0 - factor;
		evTexCoord(start - (start/step)*lon, ty);
	    }
	    if (data->texture == 2)
	    {
		float factor = data->angle_lon / 360.0;
		float start = 0.5 + (1.0-factor)/2.0;
		evTexCoord(start - ((1.0-factor)/step)*lon, ty);
	    }
	    evVertex(vertices[i].x, vertices[i].y, vertices[i].z);
	    i++;
	}
    }
    
    evEndGeom();
    
    delete[] vertices;
}

