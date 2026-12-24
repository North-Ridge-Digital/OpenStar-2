/*=========================================================================

    This Plugin constructs a curved wall.
    
=========================================================================*/


#include <evCommon.h>
#include <evGeom.h>
#include <stdio.h>
#include <math.h>

static char* PLUGIN_NAME = "Wall";

struct PLUGIN_DATA
{
    float   size;
    float   width;
    float   depth;
    float   end;
    int	    step;
    int	    center;
    int    front;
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
    const char* name_array[] = {"Center", "Bottom", "Top", NULL};

    evRegisterPlugin(PLUGIN_NAME);
    evRegisterParameterFloat  ("height", "Height", 80.0, -1000.0, 1000.0);
    evRegisterParameterFloat  ("width", "Width", 100.0, 0.0, 1000.0);
    evRegisterParameterFloat  ("depth", "Depth", 50.0, 0.0, 1000.0);
    evRegisterParameterFloat  ("angle", "Angle", 133.0, 0.0, 180.0);
    evRegisterParameterInt  ("corners", "Corners", 80, 3, 200);
    evRegisterParameterRadio  ("center", "Center", 1, name_array);
    evRegisterParameterBool ("front", "Front", false);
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
    int ret = 0;
    int step = 0;
    int i = 0;
    int p = 0;
    float size = 0.0, diameterx = 0.0, diameterz = 0.0, center = 0.0;
    float offset=0;
    float startangle = 0.0;
    float endangle = 0.0;
    int begin = 0;

    float theta = 0.0;
    
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;

    float div[6] = { 1.0, 1.6, 2.0, 2.6, 4.0, 5.3 };
    
    if (data->end == 360)
	step = data->step;
    else
    {
	if (data->end > 0.0)
	    step = data->step / (360.0/data->end);
	else
	    step = 0;
    }

    step = float(step) / div[LOD];
    
    if (step < 3)
	step = 3;
	    
    size = data->size;
    diameterx = data->width;
    diameterz = data->depth;
    if (!data->front)
	diameterz*= -1.0;
    center = data->center;
    if (size < 0.0)
    {
	size *= -1.0;
	if (center == 1)
	    center = 2;
	else
	    if (center == 2)
		center = 1;
    }

    if (center == 1)
	offset = size/2.0;
    if (center == 2)
	offset = size/-2.0;
	
    endangle = (2.0*M_PI)/(360.0/data->end);
    startangle = (2.0*M_PI)/(360.0/ (0.0-90.0 + (180.0-data->end) / 2.0) );
    
    evNewGeom("WALL", EV_TRIANGLE_MESH, true, false, false);
    
    vertices = new POINTS[(step+1) * 2];

	// calculate z offset
    theta = (M_PI/2.0) + startangle;
    float z_offset = fsin(theta) * diameterz/2.0;
    
    vert = 0;
    for (i = 0; i <= step; i++)
    {
	theta = endangle*(float)i/(float)step + (M_PI/2.0) + startangle;

	// top vertex
	vertices[vert].x = fcos(theta) * diameterx/2.0;
	vertices[vert].y = size/2.0+offset;
	vertices[vert].z = fsin(theta) * diameterz/2.0 - z_offset;
	vert++;

	// bottom vertex
	vertices[vert].x = vertices[vert-1].x;
	vertices[vert].y = size/-2.0+offset;
	vertices[vert].z = vertices[vert-1].z;
	vert++;
    }
    
    // wall
    evNewMesh(EV_TRIANGLE_STRIP);
    for(i=step;i>=0;i--)				
    {
	theta = endangle*(float)i/(float)step + (M_PI/2.0) + startangle;
	// normal
	float xn = fcos(theta) * diameterx/2.0;
	float zn = fsin(theta) * diameterz/2.0;
	float len = fsqrt(xn*xn + zn*zn);
	float xn_norm = xn * 1.0/len;
	float zn_norm = zn * 1.0/len;
	if (data->front)
	    evNormal( xn_norm, 0.0, zn_norm );
	else
	    evNormal(-xn_norm, 0.0, -zn_norm );
	
	evVertex(vertices[2 * i].x, vertices[2 * i].y, vertices[2 * i].z);
	evVertex(vertices[2 * i + 1].x, vertices[2 * i + 1].y, vertices[2 * i + 1].z);
    }
    
    evEndGeom();

    delete[] vertices;    
}






