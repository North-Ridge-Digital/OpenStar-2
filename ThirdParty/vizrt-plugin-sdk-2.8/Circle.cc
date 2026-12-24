#include <evCommon.h>
#include <evGeom.h>
#include <stdio.h>
#include <math.h>

static char* PLUGIN_NAME = "Circle";


struct PLUGIN_DATA
{
    int	    no_corners;	    // how many corners do we have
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
    evRegisterParameterInt  ("corners", "Corners", 80, 3, 300);
}



/*=========================================================================

  PLUGIN_NEW_GEOM

  this function is called if the user wants to create a new object
  of this type.

=========================================================================*/

PLUGINFUNC void PLUGIN_NEW_GEOM(void *dataptr, int LOD)
{
    int i;
    float angle;
    int step;

    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;

    float div[6] = { 1.0, 1.6, 2.0, 2.6, 4.0, 5.3 };
    
    step = float(data->no_corners) / div[LOD];
    
    if (step < 3)
	 step = 3;
	 
   // create new geometry object
    evNewGeom("CIRCLE", EV_TRIANGLE_MESH, false, true, false);

    // set object normal
    evNormal(0., 0., 1.);

    // build a triangle fan
    evNewMesh(EV_TRIANGLE_FAN);

    // the center first
    evTexCoord(0.5, 0.5);
    evVertex(0.0, 0.0, 0.0);
    for (i = 0; i < step+1; i++)
    {
		angle = 2.0*M_PI*(float)i/(float)step;
		evTexCoord(fcos(angle)*0.5+0.5, fsin(angle)*0.5+0.5);
		evVertex(fcos(angle) * 50.0, fsin(angle) * 50.0, 0.0);
    }

    // build the outline
    evNewOutline();

    // set object normal
    evNormal(0., 0., 1.);

    for (i = 0; i < step; i++)
    {
		angle = 2.0*M_PI*(float)i/(float)step;
		evTexCoord(fcos(angle)*0.5+0.5, fsin(angle)*0.5+0.5);
		evVertex(fcos(angle) * 50.0, fsin(angle) * 50.0, 0.0);
    }
    
    evEndGeom();
}






