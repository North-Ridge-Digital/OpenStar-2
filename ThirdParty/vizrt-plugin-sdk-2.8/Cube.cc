/*=========================================================================

    This Plugin constructs a cube that is tesselated into smaller 
    rectangles. It behaves correctly when lit by a spotlight.
    
=========================================================================*/


#include <evCommon.h>
#include <evGeom.h>
#include <stdio.h>
#include <math.h>

static char* PLUGIN_NAME = "Cube";

struct PLUGIN_DATA
{
	float	sizex;		// size in x (needed to have constant bevel)
	float	sizey;		// size in y (needed to have constant bevel)
	float	sizez;		// size in z (needed to have constant bevel)
	int		centery;	// axis center in y
	int		step;		// level of tesselation
	float	bevel;		// size of bevel
	int		bShowTop;	// show top side (1=on;0=off)
	int		bShowBottom;// show bottom side (1=on;0=off)
	int		bShowFront;	// show front side (1=on;0=off)
	int		bShowBack;	// show back side (1=on;0=off)
	int		bShowLeft;	// show left side (1=on;0=off)
	int		bShowRight;	// show right side (1=on;0=off)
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

	// register plugin name (CAUTION: no special chars or whitespaces)
	evRegisterPlugin(PLUGIN_NAME);

	// register plugin parameter in same order 
	// as defined in our PLUGIN_DATA structure
	evRegisterParameterFloat("size_X", "Size X", 100.0, -1000.0, 1000.0);
	evRegisterParameterFloat("size_Y", "Size Y", 100.0, -1000.0, 1000.0);
	evRegisterParameterFloat("size_Z", "Size Z", 100.0, -1000.0, 1000.0);
	evRegisterParameterRadio("center_Y", "Center Y", 0, name_array);
	evRegisterParameterInt	("tesselation", "Tesselation", 1, 1, 100);
	evRegisterParameterFloat("bevel", "Bevel", 0.0, 0.0, 500.0);
	evRegisterParameterBool	("Top",		"Show Top", true);
	evRegisterParameterBool	("Bottom",	"Show Bottom", true);
	evRegisterParameterBool	("Front",	"Show Front", true);
	evRegisterParameterBool	("Back",	"Show Back", true);
	evRegisterParameterBool	("Left",	"Show Left", true);
	evRegisterParameterBool	("Right",	"Show Right", true);
    evRegisterParameterBool ("show_with_size_0", "Show Size 0", true);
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
		float x;
		float y;
		float z;
	} *vertices;
	struct TPOINTS
	{
		float x;
		float y;
	} *texcoords;
	float fx = 0.0, fy = 0.0, fz = 0.0;
	int vert = 0;
	int x = 0, y = 0, z = 0;
	int step = 0;
	int base = 0;
	int base1 = 0;
	float bevel = 0.0;
	float sizex = 0.0, sizey = 0.0, sizez = 0.0;
	float datasizex = 0.0, datasizey = 0.0, datasizez = 0.0;
	int datacentery = 0;
	int offsetfront = 0, offsetleft = 0, offsetright = 0, offsetback = 0;
	int offsetbottom = 0, offsettop = 0;
	float offsety = 0.0;
	float xc = 0.0, yc = 0.0;
	float boarderx = 0.0, boardery = 0.0, boarderz = 0.0;
	float bevel_boarderx = 0.0, bevel_boardery = 0.0, bevel_boarderz = 0.0;
	int only_corners = 0;

	// cast dataptr to our parameter structure
	struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;

	float div[6] = { 1.0, 1.6, 2.0, 2.6, 4.0, 5.3 };

	step = float(data->step) / div[LOD];

	if (step < 1)
		step = 1;

	bevel = data->bevel;
	datasizex = data->sizex;
	datasizey = data->sizey;
	datasizez = data->sizez;
	datacentery = data->centery;
	
	if (data->show_with_size_0 == false && (datasizex == 0.0 || datasizey == 0.0 || datasizez == 0.0))
	{
		evNewGeom("CUBE", EV_TRIANGLE_MESH, true, false, false);
		evEndGeom();
		return;
	}
	
	if (datasizey < 0.0)
	{
		datasizey *= -1.0;
		if (datacentery == 1)
			datacentery = 2;
		else
			if (datacentery == 2)
			datacentery = 1;
	}

	if (data->bevel > datasizex/2.0)
	{
		only_corners = 1;
		bevel = datasizex/2.0;
	}

	if (data->bevel > datasizey/2.0)
	{
		only_corners = 1;
		bevel = datasizey/2.0;
	}

	if (data->bevel > datasizez/2.0)
	{
		only_corners = 1;
		bevel = datasizez/2.0;
	}

	if (only_corners)
		if (datasizex != datasizey || datasizex != datasizez)
			only_corners = 0;

	boarderx = datasizex / 2.0;
	bevel_boarderx = datasizex / 2.0 - bevel;
	sizex = datasizex - bevel*2.0;

	boardery = datasizey / 2.0;
	bevel_boardery = datasizey / 2.0 - bevel;
	sizey = datasizey - bevel*2.0;

	boarderz = datasizez / 2.0;
	bevel_boarderz = datasizez / 2.0 - bevel;
	sizez = datasizez - bevel*2.0;

	if (datacentery == 1)
		offsety = boardery;

	if (datacentery == 2)
		offsety = -boardery;

	vertices = new POINTS[(step+1)*(step+1)*6];
	texcoords = new TPOINTS[(step+1)*(step+1)*6];

	// create new geometry object
//	if (data->bevel > 0.0)
		evNewGeom("CUBE", EV_TRIANGLE_MESH, true, true, false);
//	else
//		evNewGeom("CUBE", EV_TRIANGLE_MESH, true, false, false);

	fx = sizex/step;
	fy = sizey/step;
	fz = sizez/step;
	vert = 0;
	// front
	for(y=0; y<=step; y++)
		for(x=0; x<=step; x++)
		{
			vertices[vert].x = (fx*x)-bevel_boarderx;
			vertices[vert].y = (fy*y)-bevel_boardery+offsety;
			vertices[vert].z = boarderz;
			texcoords[vert].x = 1.0/step * x;
			texcoords[vert].y = 1.0/step * y;
			vert++;
		}

	// left
	for(y=0; y<=step; y++)
		for(z=0; z<=step; z++)
		{
			vertices[vert].x = -boarderx;
			vertices[vert].y = (fy*y)-bevel_boardery+offsety;
			vertices[vert].z = (fz*z)-bevel_boarderz;
			texcoords[vert].x = 1.0/step * z;
			texcoords[vert].y = 1.0/step * y;
			vert++;
		}

	// right
	for(y=0; y<=step; y++)
		for(z=step; z>=0; z--)
		{
			vertices[vert].x = boarderx;
			vertices[vert].y = (fy*y)-bevel_boardery+offsety;
			vertices[vert].z = (fz*z)-bevel_boarderz;
			texcoords[vert].x = 1.0 - 1.0/step * z;
			texcoords[vert].y = 1.0/step * y;
			vert++;
		}

	// back
	for(y=0; y<=step; y++)
		for(x=step; x>=0; x--)
		{
			vertices[vert].x = (fx*x)-bevel_boarderx;
			vertices[vert].y = (fy*y)-bevel_boardery+offsety;
			vertices[vert].z = -boarderz;
			texcoords[vert].x = 1.0 - 1.0/step * x;
			texcoords[vert].y = 1.0/step * y;
			vert++;
		}

	// bottom
	for(z=0; z<=step; z++)
		for(x=0; x<=step; x++)
		{
			vertices[vert].x = (fx*x)-bevel_boarderx;
			vertices[vert].y = -boardery+offsety;
			vertices[vert].z = (fz*z)-bevel_boarderz;
			texcoords[vert].x = 1.0/step * x;
			texcoords[vert].y = 1.0/step * z;
			vert++;
		}

	// top
	for(z=step; z>=0; z--)
		for(x=0; x<=step; x++)
		{
			vertices[vert].x = (fx*x)-bevel_boarderx;
			vertices[vert].y = boardery+offsety;
			vertices[vert].z = (fz*z)-bevel_boarderz;
			texcoords[vert].x = 1.0/step * x;
			texcoords[vert].y = 1.0 - 1.0/step * z;
			vert++;
		}

	offsetleft = (step+1) * (step+1);
	offsetright = (step+1) * (step+1) * 2;
	offsetback = (step+1) * (step+1) * 3;
	offsetbottom = (step+1) * (step+1) * 4;
	offsettop = (step+1) * (step+1) * 5;

	if (!only_corners)
	{
		// front
		if (data->bShowFront) {
			evNormal(0., 0., 1.);
			for(y=0; y<step; y++)
			{
				evNewMesh(EV_TRIANGLE_STRIP);
				for(x=step; x>=0; x--)
				{
					base = y * (step + 1);
					evTexCoord(texcoords[base + x].x, texcoords[base + x].y);
					evVertex(vertices[base + x].x, vertices[base + x].y, vertices[base + x].z);
					evTexCoord(texcoords[base + x + step + 1].x, texcoords[base + x + step + 1].y);
					evVertex(vertices[base + x + step + 1].x, vertices[base + x + step + 1].y, vertices[base + x + step + 1].z);
				}
			}
		}

		// left
		if (data->bShowLeft) {
			evNormal( -1., 0., 0.);

			for(y=0; y<step; y++)
			{
				evNewMesh(EV_TRIANGLE_STRIP);
				for(z=step; z>=0; z--)
				{
					base = offsetleft + y * (step + 1);
					evTexCoord(texcoords[base + z].x, texcoords[base + z].y);
					evVertex(vertices[base + z].x, vertices[base + z].y, vertices[base + z].z);
					evTexCoord(texcoords[base + z + step + 1].x, texcoords[base + z + step + 1].y);
					evVertex(vertices[base + z + step + 1].x, vertices[base + z + step + 1].y, vertices[base + z + step + 1].z);
				}
			}
		}

		// right
		if (data->bShowRight) {
			evNormal( 1., 0., 0.);
			for(y=0; y<step; y++)
			{
				evNewMesh(EV_TRIANGLE_STRIP);
				for(z=step; z>=0; z--)
				{
					base = offsetright + y * (step + 1);
					evTexCoord(texcoords[base + z].x, texcoords[base + z].y);
					evVertex(vertices[base + z].x, vertices[base + z].y, vertices[base + z].z);
					evTexCoord(texcoords[base + z + step + 1].x, texcoords[base + z + step + 1].y);
					evVertex(vertices[base + z + step + 1].x, vertices[base + z + step + 1].y, vertices[base + z + step + 1].z);
				}
			}
		}

		// back
		if (data->bShowBack) {
			evNormal(0., 0., -1.);
			for(y=0; y<step; y++)
			{
				evNewMesh(EV_TRIANGLE_STRIP);
				for(x=step; x>=0; x--)
				{
					base = offsetback + y * (step + 1);
					evTexCoord(texcoords[base + x].x, texcoords[base + x].y);
					evVertex(vertices[base + x].x, vertices[base + x].y, vertices[base + x].z);
					evTexCoord(texcoords[base + x + step + 1].x, texcoords[base + x + step + 1].y);
					evVertex(vertices[base + x + step + 1].x, vertices[base + x + step + 1].y, vertices[base + x + step + 1].z);
				}
			}
		}

		// bottom
		if (data->bShowBottom) {
			evNormal(0., -1., 0.);
			for(y=0; y<step; y++)
			{
				evNewMesh(EV_TRIANGLE_STRIP);
				for(x=step; x>=0; x--)
				{
					base = offsetbottom + y * (step + 1);
					evTexCoord(texcoords[base + x].x, texcoords[base + x].y);
					evVertex(vertices[base + x].x, vertices[base + x].y, vertices[base + x].z);
					evTexCoord(texcoords[base + x + step + 1].x, texcoords[base + x + step + 1].y);
					evVertex(vertices[base + x + step + 1].x, vertices[base + x + step + 1].y, vertices[base + x + step + 1].z);
				}
			}
		}

		// top
		if (data->bShowTop) {
			evNormal(0., 1., 0.);
			for(y=0; y<step; y++)
			{
				evNewMesh(EV_TRIANGLE_STRIP);
				for(x=step; x>=0; x--)
				{
					base = offsettop + y * (step + 1);
					evTexCoord(texcoords[base + x].x, texcoords[base + x].y);
					evVertex(vertices[base + x].x, vertices[base + x].y, vertices[base + x].z);
					evTexCoord(texcoords[base + x + step + 1].x, texcoords[base + x + step + 1].y);
					evVertex(vertices[base + x + step + 1].x, vertices[base + x + step + 1].y, vertices[base + x + step + 1].z);
				}
			}
		}
	}

	if (data->bevel > 0.0)
	{
		if (!only_corners)
		{
			// bevel left front
			if (data->bShowLeft && data->bShowFront) {
				evNormal(-0.70710678, 0., 0.70710678);
				evNewMesh(EV_TRIANGLE_STRIP);
				for(y=0; y<=step; y++)
				{
					base = offsetleft + y * (step + 1);
					base1 = offsetfront + y * (step + 1);
					evVertex(vertices[base + step].x, vertices[base + step].y, vertices[base + step].z);
					evVertex(vertices[base1].x, vertices[base1].y, vertices[base1].z);
				}
			}

			// bevel right front
			if (data->bShowRight && data->bShowFront) {
				evNormal( 0.70710678, 0., 0.70710678);
				evNewMesh(EV_TRIANGLE_STRIP);
				for(y=0; y<=step; y++)
				{
					base = offsetfront + y * (step + 1);
					base1 = offsetright + y * (step + 1);
					evVertex(vertices[base + step].x, vertices[base + step].y, vertices[base + step].z);
					evVertex(vertices[base1].x, vertices[base1].y, vertices[base1].z);
				}
			}

			// bevel right back
			if (data->bShowRight && data->bShowBack) {
				evNormal( 0.70710678, 0., -0.70710678);
				evNewMesh(EV_TRIANGLE_STRIP);
				for(y=0; y<=step; y++)
				{
					base = offsetright + y * (step + 1);
					base1 = offsetback + y * (step + 1);
					evVertex(vertices[base + step].x, vertices[base + step].y, vertices[base + step].z);
					evVertex(vertices[base1].x, vertices[base1].y, vertices[base1].z);
				}
			}

			// bevel left back
			if (data->bShowLeft && data->bShowBack) {
				evNormal( -0.70710678, 0., -0.70710678);
				evNewMesh(EV_TRIANGLE_STRIP);
				for(y=0; y<=step; y++)
				{
					base = offsetback + y * (step + 1);
					base1 = offsetleft + y * (step + 1);
					evVertex(vertices[base + step].x, vertices[base + step].y, vertices[base + step].z);
					evVertex(vertices[base1].x, vertices[base1].y, vertices[base1].z);
				}
			}

			// bevel top front
			if (data->bShowTop && data->bShowFront) {
				evNormal( 0., 0.70710678, 0.70710678);
				evNewMesh(EV_TRIANGLE_STRIP);
				for(y=0, x=step; y<=step; y++, x--)
				{
					base = offsetfront + (step+1) * (step+1) - 1 - y;
					base1 = offsettop + x;
					evVertex(vertices[base].x, vertices[base].y, vertices[base].z);
					evVertex(vertices[base1].x, vertices[base1].y, vertices[base1].z);
				}
/*				evNormal( -0.70710678, 0.70710678, 0.70710678);
				evVertex(vertices[offsetleft + (step+1) * (step+1) - 1].x, 
					 vertices[offsetleft + (step+1) * (step+1) - 1].y, 
					 vertices[offsetleft + (step+1) * (step+1) - 1].z);
*/
			}

			// bevel top right
			if (data->bShowTop && data->bShowRight) {
				evNormal( 0.70710678, 0.70710678, 0.0);
				evNewMesh(EV_TRIANGLE_STRIP);
				for(y=0; y<=step; y++)
				{
					base = offsetright + (step+1) * (step+1) - 1 - y;
					base1 = offsettop + (step - y) * (step + 1);
					evVertex(vertices[base].x, vertices[base].y, vertices[base].z);
					evVertex(vertices[base1 + step].x, vertices[base1 + step].y, vertices[base1 + step].z);
				}
			}

			// bevel top left
			if (data->bShowLeft && data->bShowTop) {
				evNormal( -0.70710678, 0.70710678, 0.0);
				evNewMesh(EV_TRIANGLE_STRIP);
				for(y=0; y<=step; y++)
				{
					base = offsetleft + (step+1) * (step+1) - 1 - y;
					base1 = offsettop + y * (step + 1);
					evVertex(vertices[base].x, vertices[base].y, vertices[base].z);
					evVertex(vertices[base1].x, vertices[base1].y, vertices[base1].z);
				}
			}

			// bevel top back
			if (data->bShowTop && data->bShowBack) {
				evNormal( 0.0, 0.70710678, -0.70710678);
				evNewMesh(EV_TRIANGLE_STRIP);
				for(y=0; y<=step; y++)
				{
					base = offsetback + (step+1) * (step+1) - 1 - y;
					base1 = offsettop + (step+1) * (step+1) - 1 - step + y;
					evVertex(vertices[base].x, vertices[base].y, vertices[base].z);
					evVertex(vertices[base1].x, vertices[base1].y, vertices[base1].z);
				}
			}

			// bevel front bottom
			if (data->bShowBottom && data->bShowFront) {
				evNormal( 0.0, -0.70710678, 0.70710678);
				evNewMesh(EV_TRIANGLE_STRIP);
				for(y=0, x=step; y<=step; y++, x--)
				{
					base = offsetfront + x;
					base1 = offsetbottom + (step+1) * (step+1) - 1 - y;
					evVertex(vertices[base1].x, vertices[base1].y, vertices[base1].z);
					evVertex(vertices[base].x, vertices[base].y, vertices[base].z);
				}
			}

			// bevel left bottom
			if (data->bShowLeft && data->bShowBottom) {
				evNormal( -0.70710678, -0.70710678, 0.0);
				evNewMesh(EV_TRIANGLE_STRIP);
				for(y=0, x=step; y<=step; y++, x--)
				{
					base = offsetleft + x;
					base1 = offsetbottom + (step+1) * x;
					evVertex(vertices[base1].x, vertices[base1].y, vertices[base1].z);
					evVertex(vertices[base].x, vertices[base].y, vertices[base].z);
				}
			}

			// bevel right bottom
			if (data->bShowRight && data->bShowBottom) {
				evNormal(  0.70710678, -0.70710678, 0.0);
				evNewMesh(EV_TRIANGLE_STRIP);
				for(y=0, x=step; y<=step; y++, x--)
				{
					base = offsetright + x;
					base1 = offsetbottom + y * (step + 1);
					evVertex(vertices[base1+ step].x, vertices[base1+ step].y, vertices[base1+ step].z);
					evVertex(vertices[base].x, vertices[base].y, vertices[base].z);
				}
			}

			// bevel back bottom
			if (data->bShowBack && data->bShowBottom) {
				evNormal(  0.0, -0.70710678, -0.70710678);
				evNewMesh(EV_TRIANGLE_STRIP);
				for(y=0, x=step; y<=step; y++, x--)
				{
					base = offsetback + x;
					base1 = offsetbottom + y;
					evVertex(vertices[base1].x, vertices[base1].y, vertices[base1].z);
					evVertex(vertices[base].x, vertices[base].y, vertices[base].z);
				}
			}
		}

		// bevel top front left
		if (data->bShowTop && data->bShowFront && data->bShowLeft) {
			evNormal( -0.70710678, 0.70710678, 0.70710678);
			evNewMesh(EV_TRIANGLE_STRIP);
			evVertex(vertices[offsetfront + (step+1) * (step+1) - 1 - step].x, 
				 vertices[offsetfront + (step+1) * (step+1) - 1 - step].y, 
				 vertices[offsetfront + (step+1) * (step+1) - 1 - step].z);
			evVertex(vertices[offsettop].x, vertices[offsettop].y, vertices[offsettop].z);
			evVertex(vertices[offsetleft + (step+1) * (step+1) - 1].x, 
				 vertices[offsetleft + (step+1) * (step+1) - 1].y, 
				 vertices[offsetleft + (step+1) * (step+1) - 1].z);
		}
		// bevel top front right
		if (data->bShowTop && data->bShowFront && data->bShowRight) {
			evNormal( 0.70710678, 0.70710678, 0.70710678);
			evNewMesh(EV_TRIANGLE_STRIP);
			evVertex(vertices[offsetright + (step+1) * (step+1) - 1 - step].x, 
				 vertices[offsetright + (step+1) * (step+1) - 1 - step].y, 
				 vertices[offsetright + (step+1) * (step+1) - 1 - step].z);
			evVertex(vertices[offsettop + step].x, vertices[offsettop + step].y, vertices[offsettop + step].z);
			evVertex(vertices[offsetfront + (step+1) * (step+1) - 1].x, 
				 vertices[offsetfront + (step+1) * (step+1) - 1].y, 
				 vertices[offsetfront + (step+1) * (step+1) - 1].z);
		}
		// bevel top back right
		if (data->bShowTop && data->bShowBack && data->bShowRight) {
			evNormal( 0.70710678, 0.70710678, -0.70710678);
			evNewMesh(EV_TRIANGLE_STRIP);
			evVertex(vertices[offsetback + (step+1) * (step+1) - 1 - step].x, 
				 vertices[offsetback + (step+1) * (step+1) - 1 - step].y, 
				 vertices[offsetback + (step+1) * (step+1) - 1 - step].z);
			evVertex(vertices[offsettop + (step+1) * (step+1) - 1].x, 
				 vertices[offsettop + (step+1) * (step+1) - 1].y, 
				 vertices[offsettop + (step+1) * (step+1) - 1].z);
			evVertex(vertices[offsetright + (step+1) * (step+1) - 1].x, 
				 vertices[offsetright + (step+1) * (step+1) - 1].y, 
				 vertices[offsetright + (step+1) * (step+1) - 1].z);
		}
		// bevel top back left
		if (data->bShowTop && data->bShowBack && data->bShowLeft) {
			evNormal( -0.70710678, 0.70710678, -0.70710678);
			evNewMesh(EV_TRIANGLE_STRIP);
			evVertex(vertices[offsetleft + (step+1) * (step+1) - 1 - step].x, 
				 vertices[offsetleft + (step+1) * (step+1) - 1 - step].y, 
				 vertices[offsetleft + (step+1) * (step+1) - 1 - step].z);
			evVertex(vertices[offsettop + (step+1) * (step+1) - 1 - step].x, 
				 vertices[offsettop + (step+1) * (step+1) - 1 - step].y, 
				 vertices[offsettop + (step+1) * (step+1) - 1 - step].z);
			evVertex(vertices[offsetback + (step+1) * (step+1) - 1].x, 
				 vertices[offsetback + (step+1) * (step+1) - 1].y, 
				 vertices[offsetback + (step+1) * (step+1) - 1].z);
		}
		// bevel bottom front left
		if (data->bShowBottom && data->bShowFront && data->bShowLeft) {
			evNormal( -0.70710678, -0.70710678, 0.70710678);
			evNewMesh(EV_TRIANGLE_STRIP);
			evVertex(vertices[offsetbottom + (step+1) * (step+1) - 1 - step].x, 
				 vertices[offsetbottom + (step+1) * (step+1) - 1 - step].y, 
				 vertices[offsetbottom + (step+1) * (step+1) - 1 - step].z);
			evVertex(vertices[offsetfront].x, vertices[offsetfront].y, vertices[offsetfront].z);
			evVertex(vertices[offsetleft + step].x, vertices[offsetleft + step].y, vertices[offsetleft + step].z);
		}
		// bevel bottom front right
		if (data->bShowBottom && data->bShowFront && data->bShowRight) {
			evNormal( 0.70710678, -0.70710678, 0.70710678);
			evNewMesh(EV_TRIANGLE_STRIP);
			evVertex(vertices[offsetbottom + (step+1) * (step+1) - 1].x, 
				 vertices[offsetbottom + (step+1) * (step+1) - 1].y, 
				 vertices[offsetbottom + (step+1) * (step+1) - 1].z);
			evVertex(vertices[offsetright].x, vertices[offsetright].y, vertices[offsetright].z);
			evVertex(vertices[offsetfront + step].x, vertices[offsetfront + step].y, vertices[offsetfront + step].z);
		}
		// bevel bottom back right
		if (data->bShowBottom && data->bShowBack && data->bShowRight) {
			evNormal( 0.70710678, -0.70710678, -0.70710678);
			evNewMesh(EV_TRIANGLE_STRIP);
			evVertex(vertices[offsetbottom + step].x, vertices[offsetbottom + step].y, vertices[offsetbottom + step].z);
			evVertex(vertices[offsetback].x, vertices[offsetback].y, vertices[offsetback].z);
			evVertex(vertices[offsetright + step].x, vertices[offsetright + step].y, vertices[offsetright + step].z);
		}
		// bevel bottom back left
		if (data->bShowBottom && data->bShowBack && data->bShowLeft) {
			evNormal( -0.70710678, -0.70710678, -0.70710678);
			evNewMesh(EV_TRIANGLE_STRIP);
			evVertex(vertices[offsetbottom].x, vertices[offsetbottom].y, vertices[offsetbottom].z);
			evVertex(vertices[offsetleft].x, vertices[offsetleft].y, vertices[offsetleft].z);
			evVertex(vertices[offsetback + step].x, vertices[offsetback + step].y, vertices[offsetback + step].z);
		}
	}

	evEndGeom();  

	delete[] vertices;  
	delete[] texcoords;  
}

