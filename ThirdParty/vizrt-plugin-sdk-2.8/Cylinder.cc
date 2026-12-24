/*=========================================================================

    This Plugin constructs a cylinder.
    
=========================================================================*/


#include <evCommon.h>
#include <evGeom.h>
#include <stdio.h>
#include <math.h>

static char* PLUGIN_NAME = "Cylinder";

struct PLUGIN_DATA
{
    float   size;
    float   diameter;
    float   start;
    float   end;
    int	    step;
    float   hole;
    int	    center;
    float   bevel;
    int     inner_bevel;
    int     top;
    int     bottom;
    int     show_with_size_0;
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
    const char* name_array[] = {"Center", "Bottom", "Top", NULL};

    evRegisterPlugin(PLUGIN_NAME);
    
    evRegisterParameterFloat  ("height", "Height", 100.0, -1000.0, 1000.0);
    evRegisterParameterFloat  ("diameter", "Diameter", 100.0, 0.0, 1000.0);
    evRegisterParameterFloat  ("rotation", "Rotation", 0.0, 0.0, 360.0);
    evRegisterParameterFloat  ("angle", "Angle", 360.0, 0.0, 360.0);
    evRegisterParameterInt  ("corners", "Corners", 80, 3, 200);
    evRegisterParameterFloat  ("hole", "Hole", 0.0, 0.0, 1000.0);
    evRegisterParameterRadio  ("center", "Center", 0, name_array);
    evRegisterParameterFloat  ("bevel", "Bevel", 0.0, 0.0, 500.0);
    evRegisterParameterBool ("inner_bevel", "Inner Bevel", true);
    evRegisterParameterBool ("show_top", "Show Top", true);
    evRegisterParameterBool ("show_bottom", "Show Bottom", true);
    evRegisterParameterBool ("show_with_size_0", "Show Size 0", true);
}



void normalize(float *xn, float *yn, float *zn)
{
    float len = sqrt(*xn**xn+*yn**yn+*zn**zn);
    *xn = *xn / len;
    *yn = *yn / len;
    *zn = *zn / len;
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
    struct ANGLES
    {
	float	c;
	float	s;
    } *angles;
    int vert = 0;
    int ret = 0;
    int step = 0;
    int i = 0;
    int p = 0;
    int only_corners = 0;
    int number_of_bevels = 2;
    float size = 0.0, diameter = 0.0, center = 0.0;
    float offset = 0;
    float bevel = 0.0;
    float beveli = 0.0;
    float hole = 0.0;
    int offsetbevel = 0;			// outer bevel
    int offsetbeveli = 0;			// inner bevel
    int offseti = 0;			// inner side
    float startangle = 0.0;
    float endangle = 0.0;
    int begin = 0;
    float xn = 0.0, yn = 0.0, zn = 0.0;

    float theta = 0.0, phi = 0.0;
    
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;


    // do we have geometry at all
    if (!data->show_with_size_0 && 
	(data->size == 0.0 || data->diameter == 0.0 || data->end == 0.0))
    {
	evNewGeom("CYLINDER", EV_TRIANGLE_MESH, true, false, false);
	evEndGeom();
	return;
    }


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
	    
    if (!data->inner_bevel)
    {
    	number_of_bevels = 1;
    }
    bevel = data->bevel;
   
    hole = data->hole;
    if (data->hole > data->diameter - data->bevel * 2.0 * number_of_bevels)
	hole = data->diameter - data->bevel * 2.0 * number_of_bevels;
    if (hole < 0.0)
    {
	bevel = data->diameter/(2.0 * number_of_bevels);
	hole = 0.0;
    }
    
    size = data->size;
    diameter = data->diameter;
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
    if (bevel > size/2.0)
    {
	only_corners = 1;
	bevel = size/2.0;
    }

    if (hole == 0.0)
    {
	if (bevel > diameter/2.0)
	{
	    only_corners = 1;
	    bevel = diameter/2.0;
	}
    }
    else
    {
	if (bevel > (diameter-hole)/(2.0 * number_of_bevels))
	{
	    only_corners = 1;
	    bevel = (diameter-hole)/(2.0 * number_of_bevels);
	}
    }

    if (only_corners)
	if (size != diameter)
	    only_corners = 0;

    if (center == 1)
	offset = size/2.0;
    if (center == 2)
	offset = size/-2.0;
	
    if (data->inner_bevel)
	beveli = bevel;
    
    endangle = (2.0*M_PI)/(360.0/data->end);
    startangle = (2.0*M_PI)/(360.0/data->start);
    
    vertices = new POINTS[2+(step+1)*8];
    angles = new ANGLES[step+1];
    
    evNewGeom("CYLINDER", EV_TRIANGLE_MESH, true, false, false);
    
    vert = 0;
    vertices[vert].x = 0.0;
    vertices[vert].y = size/2.0+offset;
    vertices[vert].z = 0.0;
    vert++;
    vertices[vert].x = 0.0;
    vertices[vert].y = size/-2.0+offset;
    vertices[vert].z = 0.0;
    vert++;
    for (i = 0; i <= step; i++)
    {
	theta = endangle*(float)i/(float)step + (M_PI/2.0) + startangle;
	angles[i].c = fcos(theta);
	angles[i].s = fsin(theta);

	// top vertex
	vertices[vert].x = angles[i].c * diameter/2.0;
	vertices[vert].y = size/2.0-bevel+offset;
	vertices[vert].z = angles[i].s * diameter/2.0;
	vert++;

	// bottom vertex
	vertices[vert].x = vertices[vert-1].x;
	vertices[vert].y = size/-2.0+bevel+offset;
	vertices[vert].z = vertices[vert-1].z;
	vert++;
    }
    
    if (bevel > 0.0)
    {
	for (i = 0; i <= step; i++)
	{
	    // top vertex
	    vertices[vert].x = angles[i].c * (diameter-bevel*2.0)/2.0;
	    vertices[vert].y = size/2.0+offset;
	    vertices[vert].z = angles[i].s * (diameter-bevel*2.0)/2.0;
	    vert++;
    
	    // bottom vertex
	    vertices[vert].x = vertices[vert-1].x;
	    vertices[vert].y = size/-2.0+offset;
	    vertices[vert].z = vertices[vert-1].z;
	    vert++;
	}
	offsetbevel = (step+1)*2+2;
    }
    
    if (data->hole > 0.0  ||  bevel > 0.0)
    {
	for (i = 0; i <= step; i++)
	{
	    // top vertex
	    vertices[vert].x = angles[i].c * hole/2.0;
	    vertices[vert].y = size/2.0-beveli+offset;
	    vertices[vert].z = angles[i].s * hole/2.0;
	    vert++;
    
	    // bottom vertex
	    vertices[vert].x = vertices[vert-1].x;
	    vertices[vert].y = size/-2.0+beveli+offset;
	    vertices[vert].z = vertices[vert-1].z;
	    vert++;
	}
	if (bevel > 0.0)
	    offseti = offsetbevel + ((step+1) << 1);
	else
	    offseti = (step+2) << 1;

	if (bevel > 0.0)
	{
	    for (i = 0; i <= step; i++)
	    {
		// top vertex
		vertices[vert].x = angles[i].c * (hole+beveli*2.0)/2.0;
		vertices[vert].y = size/2.0+offset;
		vertices[vert].z = angles[i].s * (hole+beveli*2.0)/2.0;
		vert++;
	
		// bottom vertex
		vertices[vert].x = vertices[vert-1].x;
		vertices[vert].y = size/-2.0+offset;
		vertices[vert].z = vertices[vert-1].z;
		vert++;
	    }
	    offsetbeveli = offseti + (step+1)*2;
	}
    }

    // outside
    evNewMesh(EV_TRIANGLE_STRIP);
    for(i=step << 1;i>=0;i-=2)				
    {
	// normal
	evNormal( angles[i >> 1].c, 0.0, angles[i >> 1].s );
	
	evVertex(vertices[i + 2].x, vertices[i + 2].y, vertices[i + 2].z);
	evVertex(vertices[i + 3].x, vertices[i + 3].y, vertices[i + 3].z);
    }
    
    // inside
    if (hole > 0.0)
    {
	evNewMesh(EV_TRIANGLE_STRIP);
	int step2 = step << 1;
	for(i=0;i<=step2;i+=2)				
	{
	    // normal
	    evNormal(-angles[i >> 1].c, 0.0, -angles[i >> 1].s );
	    
	    evVertex(vertices[i + offseti].x, vertices[i + offseti].y, vertices[i + offseti].z);
	    evVertex(vertices[i + 1 + offseti].x, vertices[i + 1 + offseti].y, vertices[i + 1 + offseti].z);
	}
    }
    
    // top circle
    if (data->top)
    {
	evNormal(0., 1., 0.);
	if (data->hole == 0.0)
	{
	    if (bevel > 0.0)
	    {
		evNewMesh(EV_TRIANGLE_STRIP);
		for (i=step << 1;i>=0;i-=2)
		{
		    evVertex(vertices[i + offsetbeveli].x, vertices[i + offsetbeveli].y, vertices[i + offsetbeveli].z);
		    evVertex(vertices[i + offsetbevel].x, vertices[i + offsetbevel].y, vertices[i + offsetbevel].z);
		}
	    }
	    else
	    {
		evNewMesh(EV_TRIANGLE_FAN);
		evVertex(vertices[0].x, vertices[0].y, vertices[0].z);
		for (i=step << 1;i>=0;i-=2)
		    evVertex(vertices[i + 2].x, vertices[i + 2].y, vertices[i + 2].z);
	    }
	}
	else
	{
	    if (!only_corners)
	    {
		evNewMesh(EV_TRIANGLE_STRIP);
		if (bevel > 0.0)
		{
		    for (i=step << 1;i>=0;i-=2)
		    {
			evVertex(vertices[i + offsetbeveli].x, vertices[i + offsetbeveli].y, vertices[i + offsetbeveli].z);
			evVertex(vertices[i + offsetbevel].x, vertices[i + offsetbevel].y, vertices[i + offsetbevel].z);
		    }
		}
		else
		{
		    for (i=step << 1;i>=0;i-=2)
		    {
			evVertex(vertices[i + offseti].x, vertices[i + offseti].y, vertices[i + offseti].z);
			evVertex(vertices[i + 2].x, vertices[i + 2].y, vertices[i + 2].z);
		    }
		}
	    }
	}
    }
    
    // bottom circle
    if (data->bottom)
    {
	evNormal(0., -1., 0.);
	if (data->hole == 0.0)
	{
	    if (bevel > 0.0)
	    {
		evNewMesh(EV_TRIANGLE_STRIP);
		int step2 = (step << 1) + 1;
		for (i = 1; i <= step2; i+=2)
		{
		    evVertex(vertices[i + offsetbeveli].x, 
			     vertices[i + offsetbeveli].y, 
			     vertices[i + offsetbeveli].z);
		    evVertex(vertices[i + offsetbevel].x, 
			     vertices[i + offsetbevel].y, 
			     vertices[i + offsetbevel].z);
		}
	    }
	    else
	    {
		evNewMesh(EV_TRIANGLE_FAN);
		evVertex(vertices[1].x, vertices[1].y, vertices[1].z);
		int step2 = (step << 1) + 3;
		for (i = 3; i <= step2; i+=2)
		    evVertex(vertices[i].x, vertices[i].y, vertices[i].z);
	    }
	}
	else
	{
	    if (!only_corners)
	    {
		evNewMesh(EV_TRIANGLE_STRIP);
		if (bevel > 0.0)
		{
		    int step2 = (step << 1) + 1;
		    for (i = 1; i <= step2; i+=2)
		    {
			evVertex(vertices[i + offsetbeveli].x, 
				 vertices[i + offsetbeveli].y, 
				 vertices[i + offsetbeveli].z);
			evVertex(vertices[i + offsetbevel].x, 
				 vertices[i + offsetbevel].y, 
				 vertices[i + offsetbevel].z);
		    }
		}
		else
		{
		    int step2 = (step << 1) + 1;
		    for (i = 1; i <= step2; i+=2)
		    {
			evVertex(vertices[i + offseti].x, vertices[i + offseti].y, vertices[i + offseti].z);
			evVertex(vertices[i + 2].x, vertices[i + 2].y, vertices[i + 2].z);
		    }
		}
	    }
	}
    }
    
    if (bevel > 0.0)
    {
	if (data->top)
	{
	    // top outer bevel
	    evNewMesh(EV_TRIANGLE_STRIP);
	    for(i=step << 1;i>=0;i-=2)				
	    {
		// normal
		evNormal(angles[i>>1].c * 0.70710678, 0.70710678, angles[i>>1].s * 0.70710678);
		
		evVertex(vertices[i + offsetbevel].x, vertices[i + offsetbevel].y, vertices[i + offsetbevel].z);
		evVertex(vertices[i + 2].x, vertices[i + 2].y, vertices[i + 2].z);
	    }
	    
	    // top inner bevel
	    evNewMesh(EV_TRIANGLE_STRIP);
	    int step2 = step << 1;
	    for(i=0;i<=step2;i+=2)				
	    {
		// normal
		evNormal(angles[i>>1].c * -0.70710678, 0.70710678, angles[i>>1].s * -0.70710678);
		
		evVertex(vertices[i + offsetbeveli].x, vertices[i + offsetbeveli].y, vertices[i + offsetbeveli].z);
		evVertex(vertices[i + offseti].x, vertices[i + offseti].y, vertices[i + offseti].z);
	    }
	}
	
	if (data->bottom)
	{
	    // bottom outer bevel
	    evNewMesh(EV_TRIANGLE_STRIP);
	    for(i=step << 1;i>=0;i-=2)				
	    {
		// normal
		evNormal(angles[i>>1].c * 0.70710678, -0.70710678, angles[i>>1].s * 0.70710678);
		
		evVertex(vertices[i + 3].x, vertices[i + 3].y, vertices[i + 3].z);
		evVertex(vertices[i + 1 +offsetbevel].x, vertices[i + 1 +offsetbevel].y, vertices[i + 1 +offsetbevel].z);
	    }
	    
	    // bottom inner bevel
	    evNewMesh(EV_TRIANGLE_STRIP);
	    int step2 = step << 1;
	    for(i=0;i<=step2;i+=2)				
	    {
		// normal
		evNormal(angles[i>>1].c * -0.70710678, -0.70710678, angles[i>>1].s * -0.70710678);
		
		evVertex(vertices[i + 1 + offseti].x, vertices[i + 1 + offseti].y, vertices[i + 1 + offseti].z);
		evVertex(vertices[i + 1 + offsetbeveli].x, 
			 vertices[i + 1 + offsetbeveli].y, 
			 vertices[i + 1 + offsetbeveli].z);
	    }
	}
	
    }
    
    if (data->end < 360.0)
    {
	// side planes
	evNewMesh(EV_TRIANGLE_STRIP);
	theta = endangle + M_PI + startangle;
	evNormal( fcos(theta), 0.0, fsin(theta) );
	evVertex(vertices[2 * step + 3].x, vertices[2 * step + 3].y, vertices[2 * step + 3].z);
	evVertex(vertices[2 * step + 2].x, vertices[2 * step + 2].y, vertices[2 * step + 2].z);
	if (bevel > 0.0)
	{
	    evVertex(vertices[2 * step + 1 + offsetbevel].x, 
		     vertices[2 * step + 1 + offsetbevel].y, 
		     vertices[2 * step + 1 + offsetbevel].z);
	    evVertex(vertices[2 * step + offsetbevel].x, 
		     vertices[2 * step + offsetbevel].y, 
		     vertices[2 * step + offsetbevel].z);
	    evVertex(vertices[2 * step + 1 + offsetbeveli].x, 
		     vertices[2 * step + 1 + offsetbeveli].y, 
		     vertices[2 * step + 1 + offsetbeveli].z);
	    evVertex(vertices[2 * step + offsetbeveli].x, 
		     vertices[2 * step + offsetbeveli].y, 
		     vertices[2 * step + offsetbeveli].z);
	    evVertex(vertices[2 * step + 1 + offseti].x, 
		     vertices[2 * step + 1 + offseti].y, 
		     vertices[2 * step + 1 + offseti].z);
	    evVertex(vertices[2 * step + offseti].x, 
		     vertices[2 * step + offseti].y, 
		     vertices[2 * step + offseti].z);
	}
	else
	{
	    if (hole == 0.0)
	    {
		evVertex(vertices[1].x, vertices[1].y, vertices[1].z);
		evVertex(vertices[0].x, vertices[0].y, vertices[0].z);
	    }		
	    else
	    {
		evVertex(vertices[2 * step + 1 + offseti].x, vertices[2 * step + 1 + offseti].y, vertices[2 * step + 1 + offseti].z);
		evVertex(vertices[2 * step + offseti].x, vertices[2 * step + offseti].y, vertices[2 * step + offseti].z);
	    }
	}
	
	evNewMesh(EV_TRIANGLE_STRIP);
	theta = 0.0 + startangle;
	evNormal( fcos(theta), 0.0, fsin(theta) );
	if (bevel == 0.0 && hole == 0.0)
	{
	    evVertex(vertices[1].x, vertices[1].y, vertices[1].z);
	    evVertex(vertices[0].x, vertices[0].y, vertices[0].z);
	}
	if (bevel == 0.0 && hole > 0.0)
	{
	    evVertex(vertices[1 + offseti].x, vertices[1 + offseti].y, vertices[1 + offseti].z);
	    evVertex(vertices[offseti].x, vertices[offseti].y, vertices[offseti].z);
	}
	if (bevel > 0.0)
	{
	    evVertex(vertices[1 + offseti].x, vertices[1 + offseti].y, vertices[1 + offseti].z);
	    evVertex(vertices[offseti].x, vertices[offseti].y, vertices[offseti].z);
	    evVertex(vertices[1 + offsetbeveli].x, vertices[1 + offsetbeveli].y, vertices[1 + offsetbeveli].z);
	    evVertex(vertices[offsetbeveli].x, vertices[offsetbeveli].y, vertices[offsetbeveli].z);
	    evVertex(vertices[1 + offsetbevel].x, vertices[1 + offsetbevel].y, vertices[1 + offsetbevel].z);
	    evVertex(vertices[offsetbevel].x, vertices[offsetbevel].y, vertices[offsetbevel].z);
	}
	evVertex(vertices[3].x, vertices[3].y, vertices[3].z);
	evVertex(vertices[2].x, vertices[2].y, vertices[2].z);
    }
    
    evEndGeom();

    delete[] vertices;    
    delete[] angles;    
}






