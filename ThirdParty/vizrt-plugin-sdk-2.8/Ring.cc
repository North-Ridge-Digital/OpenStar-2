/*=========================================================================

	This Plugin constructs a ring.

=========================================================================*/


#include <evCommon.h>
#include <evGeom.h>
#include <stdio.h>
#include <math.h>

static char* PLUGIN_NAME = "Ring";

struct PLUGIN_DATA
{
	int	    no_corners;	    // how many corners do we have
	float inner_radius;
	float outer_radius;
	float   start; // rotation
	float   end; // angle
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
	evRegisterPlugin(PLUGIN_NAME);

	evRegisterParameterInt    ("corners", "Corners", 150, 3, 1000);
	evRegisterParameterFloat  ("InnerRadius", "Inner Radius", 25.0, 0.0, 10000.0);
	evRegisterParameterFloat  ("OuterRadius", "Outer Radius", 50.0, 0.0, 10000.0);
	evRegisterParameterFloat  ("Rotation", "Rotation", 360.0, 0.0, 99999999.0);
	evRegisterParameterFloat  ("Angle", "Angle", 360.0, 0.0, 360.0);
}

/*=========================================================================

  PLUGIN_NEW_GEOM

  this function is called if the user wants to create a new object
  of this type.

=========================================================================*/

PLUGINFUNC void PLUGIN_NEW_GEOM(void *dataptr, int LOD)
{
	struct POINTS {
		float	x;
		float	y;
		float	z;
	} *vertices;

	struct ANGLES {
		float	c;
		float	s;
	} *angles;

	struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;

	// do we have a geometry at all
	if (data->outer_radius == 0.0 || data->end == 0.0) {
		return;
	}

	float div[6] = { 1.0, 1.6, 2.0, 2.6, 4.0, 5.3 };

    
    
    int step = 0;
	if (data->end == 360)
		step = data->no_corners;
	else {
		if (data->end > 0.0)
			step = data->no_corners / (360.0/data->end);
	}
    
    data->start -= ((int)(data->start / 360.0)) * 360.0;

	step = float(step) / div[LOD];

	if (step < 3)
		step = 3;

	float inner_radius = data->inner_radius;
	float outer_radius = data->outer_radius;

	if (data->inner_radius > data->outer_radius)
		inner_radius = data->outer_radius;
	if (data->inner_radius < 0.0)
		inner_radius = 0.0;

	float endangle = (2.0*M_PI)/(360.0/data->end);
	float startangle = (2.0*M_PI)/(360.0/data->start);

	vertices = new POINTS[1+(step+1)*2];
	angles = new ANGLES[step+1];

	evNewGeom("RING", EV_TRIANGLE_MESH, true, false, false);

	int i;
	int vert = 0;
	float theta;
	for (i = 0; i <= step; i++) {
		theta = endangle*(float)i/(float)step + (M_PI/2.0) + startangle;

		angles[i].c = fcos(theta);
		angles[i].s = fsin(theta);

		vertices[vert].x = - angles[i].c * outer_radius;
		vertices[vert].y = angles[i].s * outer_radius;
		vertices[vert].z = 0;
		vert++;
	}

	if (inner_radius > 0.0) {
		for (i = 0; i <= step; i++) {
			vertices[vert].x = - angles[i].c * inner_radius;
			vertices[vert].y = angles[i].s * inner_radius;
			vertices[vert].z = 0;
			vert++;
		}
	}

	int nCorners = step + 1;

	evNormal(0.0, 0.0, 1.0);
	if (inner_radius == 0.0) {
		evNewMesh(EV_TRIANGLE_FAN);
		if (data->end != 360)
			evVertex(0.0,0.0,0.0);
		for (i=step;i>=0;i--) {
			evVertex(vertices[i].x, vertices[i].y, vertices[i].z);
			evTexCoord(angles[i].c*0.5+0.5,angles[i].s*0.5+0.5);
		}
	}
	else {
		evNewMesh(EV_TRIANGLE_STRIP);
		for (i=step;i>=0;i--)
		{
			evVertex(vertices[i + nCorners].x, vertices[i + nCorners].y, vertices[i + nCorners].z);
			evVertex(vertices[i].x, vertices[i].y, vertices[i].z);
			evTexCoord(angles[i].c*0.5+0.5,angles[i].s*0.5+0.5);
		}
	}

	evNewOutline();

	int ov = data->end == 360 ? 1 : 0;
	if (inner_radius == 0.0) {
		if (data->end != 360)
			evVertex(0.0,0.0,0.0);
		for (i=step-ov;i>=0;i--)
			evVertex(vertices[i].x, vertices[i].y, vertices[i].z);
	}
	else {
		for (i=step-ov;i>=0;i--)
			evVertex(vertices[i].x, vertices[i].y, vertices[i].z);
		if (data->end == 360)
			evNewOutline();
		int m = nCorners*2-ov;
		for (i=nCorners; i<m; i++)
			evVertex(vertices[i].x, vertices[i].y, vertices[i].z);
	}

	evEndGeom();

	delete[] vertices;
	delete[] angles;
}
