/*
	Everest Roll Effect Plugin

	This plugin generates a roll effect.

	(c) 1999 Peak Software Technologies GmbH
	Author:  Michael Mittner   mm@peak.co.at
	Date:    09.11.1999           v0.1 alpha
  ---------------------------------------------------------------------
*/

#include <evCommon.h>
#include <evGeom.h>
#include <stdio.h>
#include <math.h>
#include <evObjects.h>

#define PI 3.14159265359
#define PI2 6.28318530718
#define MAXSEGS 600

static char *PLUGIN_NAME = "Roll";

struct PLUGIN_DATA // struct of needed data
  {
	int pdSizeX; // size x direction
	int pdSizeY; // size y direction
	int pdTessel; // tesselation
	float pdAng; // angle of roll
	float pdDiam; // diameter of roll
	float pdSpiral; // helix factor (for cigar roll)
	int pdMode; // rectangle meshes or simply long triangles?
	int pdStyle; // cigar roll or wipe?
	int pdOutLine; // draw an outline?
	float pdTime; // time

	float *cmp; // pointer to correction matrix
	float *normp; // pointer to normal vectors
	int allocd; // actually allocated number of segments (where each segment consists of 3 floats)
  };

struct PLUGIN_DATA* data;

float facdist, facx, facy, dist;
int corner, numsegs;

// [routine that calcs the shared point of two lines]
bool cutlines(float xa1, float ya1, float xa2, float ya2, float xb1, float yb1, float xb2, float yb2, float &xr, float &yr)
  {
    float c1 = xa2 - xa1;
	float c2 = ya2 - ya1;
	float c3 = yb2 - yb1;
	float c4 = xb2 - xb1;
	float c5 = ya1 - yb1;
	float c6 = xa1 - xb1;
	float den = c1 * c3 - c2 * c4;
	
	if (den == 0.0) return false;
		
	float r = (c5 * c4 - c6 * c3) / den;
	float s = (c5 * c1 - c6 * c2) / den;

	xr = xa1 + r * c1;
	yr = ya1 + r * c2;
	
	if (r >= 0.0 && r <= 1.0 && s >= 0.0 && s <= 1) return true;
		
	return false;
  }

PLUGINFUNC void PLUGIN_INIT() // [initializes plugin at everest startup]
  {
	// initialize
	evRegisterPlugin(PLUGIN_NAME);

	// initialize parameters
	const char* modestr[] = {"  Segments  ", "Mesh", NULL};
	const char* stylestr[] = {" Cigar roll ", "Wipe", NULL};

	evRegisterParameterInt("sizex", "Size X", 400, 1, 2000);
	evRegisterParameterInt("sizey", "Size Y", 225, 1, 2000);
	evRegisterParameterInt("tessel", "Tesselation", 60, 10, 500);
	evRegisterParameterFloat("ang", "Angle", 0., -10000, 10000);
	evRegisterParameterFloat("diam", "Diameter", 10, 1, 200);
	evRegisterParameterFloat("spiral", "Helix factor" , 80, 0, 500);
	evRegisterParameterRadio("mode", "Drawing", 0, modestr);
	evRegisterParameterRadio("style", "Style", 0, stylestr);
	evRegisterParameterBool("outline", "Outline", 0);
	evRegisterParameterFloat("time", "Time", 0, 0, 1000);
    
    evRegisterInfoText("info", "viz Roll Plugin v1.01\n\n(c) vi[z]rt\nhttp://www.vizrt.com\n\nParameter list:\nSize X: x size of geometry\nSize Y: y size of geometry\nTesselation: tesselation of geometry\nAngle: rotation of roll effect\nDiameter: diameter of roll effect\nHelix factor: modify this parameter to morph between cylinder and spiral geometry\nDrawing: select <Segments> for faster execution, <Mesh> for better look when used with spotlights\nStyle: choose between roll and wipe effect\nOutline: draws an outline of the geometry\nTime: use this parameter to animate the effect");

	evRegisterUserData(sizeof(float*));
	evRegisterUserData(sizeof(float*));
	evRegisterUserData(sizeof(int));
    
    // we do not want to use level of detail
//    evRegisterUseLOD(false);
  }

// -=+=- transformation/precalculation routines -----------------------------------------------------------------------------------------

void calctheroll(void *dataptr, float tsin, float tcos, float segpos, float rollpos, float length, float *cm, float *no) // [rolls points]
  {
    int tms;
	float tf1, tf2, tf3, diam;
	float tsi3, tco3;
	float absrs;

	data = (struct PLUGIN_DATA*)dataptr;

	if (segpos >= rollpos) // nothing to roll
	{
	  cm[0] = 0;
	  cm[1] = 0;
	  cm[2] = 0;
	  no[0] = 0;
	  no[1] = 0;
	  no[2] = 1;
	}
	else
	{
	  absrs = fabs(rollpos - segpos);
	  if (!data->pdStyle) // cigar roll
	  {
		tms = int(absrs / length); // how many times to be rolled
		tf3 = (absrs - tms * length) * PI2 / length; // rest to be rolled (in rad)
		tsi3 = sin(tf3);
		tco3 = cos(tf3);
		diam = data->pdDiam - ((absrs - length / 2) / dist) * data->pdSpiral / 10.;

		if (diam < 0) diam = 0;

		if ((tms == 0) && (tf3 <= PI)) // flat
		{
	      cm[0] = 0;
	      cm[1] = 0;
	      cm[2] = 0;
		  no[0] = 0;
		  no[1] = 0;
		  no[2] = 1;
		}
		else // roll
		{
		  cm[2] = -(-tco3 - 1) * diam + (data->pdDiam - diam);
		  tf2 = (tsi3 - 1) * diam + (tf3 - 1.5) * length / PI2 - 2 * diam / PI - (data->pdDiam - diam) * (PI / 2);
		  tf2 += tms * length;
		  cm[0] = -tcos * tf2;
		  cm[1] = tsin * tf2;
		  no[0] = -tcos * tsi3;
		  no[1] = tsin * tsi3;
		  no[2] = -tco3;
		}
	  }
	  else // wipe
	  {
		tms = int(absrs / length); // how many times to be rolled
		tf3 = (absrs - tms * length) * PI2 / length; // rest to be rolled (in rad)
		tsi3 = sin(tf3);
		tco3 = cos(tf3);
		if (tms == 0)
		{
		  if (tf3 <= PI) // still flat part
		  {
	        cm[0] = 0;
	        cm[1] = 0;
	        cm[2] = 0;
			no[0] = 0;
			no[1] = 0;
			no[2] = 1;
		  }
		  else // actually rolled part
		  {
		    cm[2] = -(-tco3 - 1) * data->pdDiam;
		    tf2 = (tsi3 - 1) * data->pdDiam + (tf3 - 1.5) * length / PI2 - 2 * data->pdDiam / PI;
			tf2 += tms * length;
		    cm[0] = -tcos * tf2;
		    cm[1] = tsin * tf2;
			no[0] = -tcos * tsi3;
			no[1] = tsin * tsi3;
			no[2] = -tco3;
		  }
		}
		else // already rolled part
		{
		  tf1 = (2 * absrs - length * 1.5);
		  cm[0] = -tcos * tf1;
		  cm[1] = tsin * tf1;
		  cm[2] = data->pdDiam * 2;
		  no[0] = 0;
		  no[1] = 0;
		  no[2] = -1;
		}
	  }
	} //if
	  // center whole geometry
	cm[0] += data->pdSizeX >> 1;
	cm[1] -= data->pdSizeY >> 1;
  }

void precalc(void *dataptr, float thetime)
  {
	int k, k3;
	float segpos;
	int ns13, ns23;

	data = (struct PLUGIN_DATA*)dataptr;

	float length = data->pdDiam * PI2; // length of roll (surface)
	thetime += length / dist * 50; // correct time value

	float tsin = sin(data->pdAng * PI2 / 360);
	float tcos = cos(data->pdAng * PI2 / 360);

	// calc vertices needed to roll image
	float rollpos = thetime * dist / 100; // ac. position of roll

	for (k = numsegs; k >= 0; k--)
	{
	  k3 = k * 3;
	  segpos = k * facdist; // ac. position of segment

	  calctheroll(dataptr, tsin, tcos, segpos, rollpos, length, &data->cmp[k3], &data->normp[k3]);

	}
	ns13 = (numsegs + 1) * 3;
	ns23 = (numsegs + 2) * 3;
	// now the two corner points
	switch (corner)
	{
	  case 1:
	    {
		  segpos = tsin * data->pdSizeY;
		  calctheroll(dataptr, tsin, tcos, segpos, rollpos, length, &data->cmp[ns13], &data->normp[ns13]);
		  segpos = tcos * data->pdSizeX;
		  calctheroll(dataptr, tsin, tcos, segpos, rollpos, length, &data->cmp[ns23], &data->normp[ns23]);
		  break;
		}
	  case 3:
	    {
		  segpos = -tcos * data->pdSizeX;
		  calctheroll(dataptr, tsin, tcos, segpos, rollpos, length, &data->cmp[ns13], &data->normp[ns13]);
		  segpos = tsin * data->pdSizeY;
		  calctheroll(dataptr, tsin, tcos, segpos, rollpos, length, &data->cmp[ns23], &data->normp[ns23]);
		  break;
		}
	  case 5:
	    {
		  segpos = -tsin * data->pdSizeY;
		  calctheroll(dataptr, tsin, tcos, segpos, rollpos, length, &data->cmp[ns13], &data->normp[ns13]);
		  segpos = -tcos * data->pdSizeX;
		  calctheroll(dataptr, tsin, tcos, segpos, rollpos, length, &data->cmp[ns23], &data->normp[ns23]);
		  break;
		}
	  case 7:
	    {
		  segpos = tcos * data->pdSizeX;
		  calctheroll(dataptr, tsin, tcos, segpos, rollpos, length, &data->cmp[ns13], &data->normp[ns13]);
		  segpos = -tsin * data->pdSizeY;
		  calctheroll(dataptr, tsin, tcos, segpos, rollpos, length, &data->cmp[ns23], &data->normp[ns23]);
		  break;
		}
	}
  }

// -=+=- init/memory --------------------------------------------------------------------------------------------------------------------

PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *dataptr) // [initializes plugin functions]
  {
	data = (struct PLUGIN_DATA*)dataptr;

	data->cmp = NULL;
	data->normp = NULL;
	data->allocd = 0;
  }

void checkm(void *dataptr, int number) // [checks dynamic memory structures]
  {
	data = (struct PLUGIN_DATA*)dataptr;

	number += 3; // allocate numsegs++ and then 2 more for the corner points -> 3 more than number
	number *= 3;
	if (data->allocd < number) // not enough memory allocated -> get more
	{
	  // first clear old memory structure
	  if (data->cmp != NULL) delete[] data->cmp;
	  if (data->normp != NULL) delete[] data->normp;
	  // then create new one
	  data->cmp = new float [number]; // x, y and z for each segment
	  data->normp = new float [number];
	  data->allocd = number;
	}
  }

// -=+=- geometry builder ---------------------------------------------------------------------------------------------------------------

bool drawseg(int nr, float xa1, float ya1, float xa2, float ya2, float xb1, float yb1, float xb2, float yb2, void *dataptr)
  {			// [draws a segment]
	data = (struct PLUGIN_DATA*)dataptr;
	float f1, f2, f3, tf;
	float p1x, p1y, p2x, p2y, p3x, p3y, p4x, p4y;
	float dsfx1, dsfy1, dsfx2, dsfy2;
	int numcnt, i, cm1, cm2;
	int spi1, spi2; // all following vars for saving some calculation speed
	float spf1, spf2, spf3, spf4;

	int nr3 = nr * 3;
	int nr1 = (nr + 1) * 3;
	float xa1d = xa1 / data->pdSizeX;
	float ya1d = ya1 / data->pdSizeY + 1.0;
	float xa2d = xa2 / data->pdSizeX;
	float ya2d = ya2 / data->pdSizeY + 1.0;
	float xb1d = xb1 / data->pdSizeX;
	float yb1d = yb1 / data->pdSizeY + 1.0;
	float xb2d = xb2 / data->pdSizeX;
	float yb2d = yb2 / data->pdSizeY + 1.0;

	bool result = false;

	// check if actually drawn segment reaches corners
	if ((xa1 != xb1) && (ya1 != yb1)) // corner at line #1
	{
	  result = true;
	  i = (numsegs + 1) * 3;
	  f1 = data->cmp[i++];
	  f2 = data->cmp[i++];
	  f3 = data->cmp[i];

	  evNewMesh(EV_TRIANGLE_STRIP);
	  switch (corner)
	  {
	    case 1:
		  {
		    evTexCoord(0.0, 0.0);
		    evVertex(-f1, -data->pdSizeY - f2, f3);
		    break;
		  }
	    case 3:
		  {
		    evTexCoord(0.0, 1.0);
		    evVertex(-f1, -f2, f3);
			break;
		  }
	    case 5:
		  {
		    evTexCoord(1.0, 1.0);
		    evVertex(data->pdSizeX - f1, -f2, f3);
			break;
		  }
	    case 7:
		  {
		    evTexCoord(1.0, 0.0);
		    evVertex(data->pdSizeX - f1, -data->pdSizeY - f2, f3);
			break;
		  }
	  }
	  evTexCoord(xb1d, yb1d);
	  evVertex(xb1 - data->cmp[nr1], yb1 - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);

	  evTexCoord(xa1d, ya1d);
	  evVertex(xa1 - data->cmp[nr3], ya1 - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);
	}
	if ((xa2 != xb2) && (ya2 != yb2)) // corner at line #2
	{
	  result = true;
	  i = (numsegs + 2) * 3;
	  f1 = data->cmp[i++];
	  f2 = data->cmp[i++];
	  f3 = data->cmp[i];

	  evNewMesh(EV_TRIANGLE_STRIP);
	  switch (corner)
	  {
	    case 1:
		  {
		    evTexCoord(1.0, 1.0);
		    evVertex(data->pdSizeX - f1, -f2, f3);
			break;
		  }
	    case 3:
		  {
		    evTexCoord(1.0, 0.0);
		    evVertex(data->pdSizeX - f1, -data->pdSizeY - f2, f3);
			break;
		  }
	    case 5:
		  {
		    evTexCoord(0.0, 0.0);
		    evVertex(-f1, -data->pdSizeY - f2, f3);
			break;
		  }
	    case 7:
		  {
		    evTexCoord(0.0, 1.0);
		    evVertex(-f1, -f2, f3);
			break;
		  }
	  }
	  evTexCoord(xa2d, ya2d);
	  evVertex(xa2 - data->cmp[nr3], ya2 - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);

	  evTexCoord(xb2d, yb2d);
	  evVertex(xb2 - data->cmp[nr1], yb2 - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);
	}

	// draw the segment
	if (!data->pdMode) // pdMode==0: draw it directly (the easy way ...)
	{
	  evNewMesh(EV_TRIANGLE_STRIP);

	  evNormalP(&data->normp[nr3]);
	  evTexCoord(xa1d, ya1d);
	  evVertex(xa1 - data->cmp[nr3], ya1 - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);

	  evNormalP(&data->normp[nr1]);
	  evTexCoord(xb1d, yb1d);
	  evVertex(xb1 - data->cmp[nr1], yb1 - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);

	  evNormalP(&data->normp[nr3]);
	  evTexCoord(xa2d, ya2d);
	  evVertex(xa2 - data->cmp[nr3], ya2 - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);

	  evNormalP(&data->normp[nr1]);
	  evTexCoord(xb2d, yb2d);
	  evVertex(xb2 - data->cmp[nr1], yb2 - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);
	}
	else // pdMode==1: subdivide segment (the not so easy way ...)
	{
	  float tsin = sin(data->pdAng * PI2 / 360) * 1000;
	  float tsin90 = sin((data->pdAng + 90) * PI2 / 360) * 1000;
	  float tsin180 = sin((data->pdAng + 180) * PI2 / 360) * 1000;
	  float tsin270 = sin((data->pdAng + 270) * PI2 / 360) * 1000;

	  // first cut the segment edges so that we have rectangles instead of trapeziums
	  spf2 = (90 - data->pdAng) * PI2 / 360;
	  spf1 = sin(spf2);
	  spf2 = cos(spf2);

	  dsfx1 = (tsin90 / tsin180) * facdist; // values for calculation of outline triangles
	  dsfy1 = -spf1 * dsfx1;
	  dsfx1 = -spf2 * dsfx1;

	  dsfx2 = (tsin / tsin90) * facdist;
	  dsfy2 = spf1 * dsfx2;
	  dsfx2 = spf2 * dsfx2;

	  switch (corner) // calc 'em
	  {
	    case 1:
		case 5:
		  {
			if (xa1 == xb1) // #1
			{
			  p1x = xa1;
			  p1y = ya1;
			  p2x = xb1 + dsfx1;
			  p2y = yb1 + dsfy1;
			  evNewMesh(EV_TRIANGLE_STRIP);

			  evNormalP(&data->normp[nr3]);
			  evTexCoord(xa1d, ya1d);
			  evVertex(xa1 - data->cmp[nr3], ya1 - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);

			  evNormalP(&data->normp[nr1]);
			  evTexCoord(xb1d, yb1d);
			  evVertex(xb1 - data->cmp[nr1], yb1 - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);

			  evNormalP(&data->normp[nr1]);
			  evTexCoord(p2x / data->pdSizeX, p2y / data->pdSizeY + 1.0);
			  evVertex(p2x - data->cmp[nr1], p2y - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);
			}
			else
			if (ya1 == yb1)
			{
			  p1x = xa1 + dsfx2;
			  p1y = ya1 + dsfy2;
			  p2x = xb1;
			  p2y = yb1;
			  evNewMesh(EV_TRIANGLE_STRIP);

			  evNormalP(&data->normp[nr3]);
			  evTexCoord(xa1d, ya1d);
			  evVertex(xa1 - data->cmp[nr3], ya1 - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);

			  evNormalP(&data->normp[nr1]);
			  evTexCoord(xb1d, yb1d);
			  evVertex(xb1 - data->cmp[nr1], yb1 - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);

			  evNormalP(&data->normp[nr3]);
			  evTexCoord(p1x / data->pdSizeX, p1y / data->pdSizeY + 1.0);
			  evVertex(p1x - data->cmp[nr3], p1y - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);
			}
			else // corner
			{    // cut lines to complete corner
			  if (cutlines(xa1, ya1, xa1 + tsin, ya1 + tsin90, xb1, yb1, xb1 + tsin270, yb1 + tsin, p1x, p1y))
			  {
			    p2x = xb1;
				p2y = yb1;
			    evNewMesh(EV_TRIANGLE_STRIP);

			    evNormalP(&data->normp[nr3]);
			    evTexCoord(xa1d, ya1d);
			    evVertex(xa1 - data->cmp[nr3], ya1 - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);

			    evNormalP(&data->normp[nr1]);
			    evTexCoord(xb1d, yb1d);
			    evVertex(xb1 - data->cmp[nr1], yb1 - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);

			    evNormalP(&data->normp[nr3]);
			    evTexCoord(p1x / data->pdSizeX, p1y / data->pdSizeY + 1.0);
			    evVertex(p1x - data->cmp[nr3], p1y - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);
			  }
			  else
			  {
			    cutlines(xb1, yb1, xb1 + tsin, yb1 + tsin90, xa1, ya1, xa1 + tsin270, ya1 + tsin, p2x, p2y);
			    p1x = xa1;
				p1y = ya1;
			    evNewMesh(EV_TRIANGLE_STRIP);

			    evNormalP(&data->normp[nr3]);
			    evTexCoord(xa1d, ya1d);
			    evVertex(xa1 - data->cmp[nr3], ya1 - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);

			    evNormalP(&data->normp[nr1]);
			    evTexCoord(xb1d, yb1d);
			    evVertex(xb1 - data->cmp[nr1], yb1 - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);

			    evNormalP(&data->normp[nr1]);
			    evTexCoord(p2x / data->pdSizeX, p2y / data->pdSizeY + 1.0);
			    evVertex(p2x - data->cmp[nr1], p2y - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);
			  }
			} 

			if (xa2 == xb2) // #2
			{
			  p3x = xb2;
			  p3y = yb2;
			  p4x = xa2 - dsfx1;
			  p4y = ya2 - dsfy1;
			  evNewMesh(EV_TRIANGLE_STRIP);

			  evNormalP(&data->normp[nr3]);
			  evTexCoord(xa2d, ya2d);
			  evVertex(xa2 - data->cmp[nr3], ya2 - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);

			  evNormalP(&data->normp[nr3]);
			  evTexCoord(p4x / data->pdSizeX, p4y / data->pdSizeY + 1.0);
			  evVertex(p4x - data->cmp[nr3], p4y - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);

			  evNormalP(&data->normp[nr1]);
			  evTexCoord(xb2d, yb2d);
			  evVertex(xb2 - data->cmp[nr1], yb2 - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);
			}
			else
			if (ya2 == yb2)
			{
			  p3x = xb2 - dsfx2;
			  p3y = yb2 - dsfy2;
			  p4x = xa2;
			  p4y = ya2;
			  evNewMesh(EV_TRIANGLE_STRIP);

			  evNormalP(&data->normp[nr3]);
			  evTexCoord(xa2d, ya2d);
			  evVertex(xa2 - data->cmp[nr3], ya2 - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);

			  evNormalP(&data->normp[nr1]);
			  evTexCoord(p3x / data->pdSizeX, p3y / data->pdSizeY + 1.0);
			  evVertex(p3x - data->cmp[nr1], p3y - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);

			  evNormalP(&data->normp[nr1]);
			  evTexCoord(xb2d, yb2d);
			  evVertex(xb2 - data->cmp[nr1], yb2 - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);
			}
			else
			{   // cut lines to complete corner
			  if (cutlines(xa2, ya2, xa2 + tsin180, ya2 + tsin270, xb2, yb2, xb2 + tsin270,	yb2 + tsin, p4x, p4y))
			  {
			    p3x = xb2;
				p3y = yb2;
			    evNewMesh(EV_TRIANGLE_STRIP);

			    evNormalP(&data->normp[nr3]);
			    evTexCoord(xa2d, ya2d);
			    evVertex(xa2 - data->cmp[nr3], ya2 - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);

			    evNormalP(&data->normp[nr3]);
			    evTexCoord(p4x / data->pdSizeX, p4y / data->pdSizeY + 1.0);
			    evVertex(p4x - data->cmp[nr3], p4y - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);

			    evNormalP(&data->normp[nr1]);
			    evTexCoord(xb2d, yb2d);
			    evVertex(xb2 - data->cmp[nr1], yb2 - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);
			  }
			  else
			  {
			    cutlines(xb2, yb2, xb2 + tsin180, yb2 + tsin270, xa2, ya2, xa2 + tsin270, ya2 + tsin, p3x, p3y);
			    p4x = xa2;
				p4y = ya2;
			    evNewMesh(EV_TRIANGLE_STRIP);

			    evNormalP(&data->normp[nr3]);
			    evTexCoord(xa2d, ya2d);
			    evVertex(xa2 - data->cmp[nr3], ya2 - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);

			    evNormalP(&data->normp[nr1]);
			    evTexCoord(p3x / data->pdSizeX, p3y / data->pdSizeY + 1.0);
			    evVertex(p3x - data->cmp[nr1], p3y - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);

			    evNormalP(&data->normp[nr1]);
			    evTexCoord(xb2d, yb2d);
			    evVertex(xb2 - data->cmp[nr1], yb2 - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);
			  }
			}
		    break;
		  } 
	    case 3:
		case 7:
		  {
			if (xa1 == xb1) // #1
			{
			  p1x = xb1;
			  p1y = yb1;
			  p2x = xa1 - dsfx1;
			  p2y = ya1 - dsfy1;
			  evNewMesh(EV_TRIANGLE_STRIP);

			  evNormalP(&data->normp[nr3]);
			  evTexCoord(xa1d, ya1d);
			  evVertex(xa1 - data->cmp[nr3], ya1 - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);

			  evNormalP(&data->normp[nr1]);
			  evTexCoord(xb1d, yb1d);
			  evVertex(xb1 - data->cmp[nr1], yb1 - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);

			  evNormalP(&data->normp[nr3]);
			  evTexCoord(p2x / data->pdSizeX, p2y / data->pdSizeY + 1.0);
			  evVertex(p2x - data->cmp[nr3], p2y - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);
			}
			else
			if (ya1 == yb1)
			{
			  p1x = xb1 - dsfx2;
			  p1y = yb1 - dsfy2;
			  p2x = xa1;
			  p2y = ya1;
			  evNewMesh(EV_TRIANGLE_STRIP);

			  evNormalP(&data->normp[nr3]);
			  evTexCoord(xa1d, ya1d);
			  evVertex(xa1 - data->cmp[nr3], ya1 - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);

			  evNormalP(&data->normp[nr1]);
			  evTexCoord(xb1d, yb1d);
			  evVertex(xb1 - data->cmp[nr1], yb1 - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);

			  evNormalP(&data->normp[nr1]);
			  evTexCoord(p1x / data->pdSizeX, p1y / data->pdSizeY + 1.0);
			  evVertex(p1x - data->cmp[nr1], p1y - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);
			}
			else // corner
			{		// cut lines to complete corner
			  if (cutlines(xa1, ya1, xa1 + tsin, ya1 + tsin90, xb1, yb1, xb1 + tsin270, yb1 + tsin, p2x, p2y))
			  {
			    p1x = xb1;
				p1y = yb1;
			    evNewMesh(EV_TRIANGLE_STRIP);

			    evNormalP(&data->normp[nr3]);
			    evTexCoord(xa1d, ya1d);
			    evVertex(xa1 - data->cmp[nr3], ya1 - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);

			    evNormalP(&data->normp[nr1]);
			    evTexCoord(xb1d, yb1d);
			    evVertex(xb1 - data->cmp[nr1], yb1 - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);

			    evNormalP(&data->normp[nr3]);
			    evTexCoord(p2x / data->pdSizeX, p2y / data->pdSizeY + 1.0);
			    evVertex(p2x - data->cmp[nr3], p2y - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);
			  }
			  else
			  {
			    cutlines(xb1, yb1, xb1 + tsin, yb1 + tsin90, xa1, ya1, xa1 + tsin270, ya1 + tsin, p1x, p1y);
			    p2x = xa1;
				p2y = ya1;
			    evNewMesh(EV_TRIANGLE_STRIP);

			    evNormalP(&data->normp[nr3]);
			    evTexCoord(xa1d, ya1d);
			    evVertex(xa1 - data->cmp[nr3], ya1 - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);

			    evNormalP(&data->normp[nr1]);
			    evTexCoord(xb1d, yb1d);
			    evVertex(xb1 - data->cmp[nr1], yb1 - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);

			    evNormalP(&data->normp[nr1]);
			    evTexCoord(p1x / data->pdSizeX, p1y / data->pdSizeY + 1.0);
			    evVertex(p1x - data->cmp[nr1], p1y - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);
			  }
			} 

			if (xa2 == xb2) // #2
			{
			  p3x = xa2;
			  p3y = ya2;
			  p4x = xb2 + dsfx1;
			  p4y = yb2 + dsfy1;
			  evNewMesh(EV_TRIANGLE_STRIP);

			  evNormalP(&data->normp[nr3]);
			  evTexCoord(xa2d, ya2d);
			  evVertex(xa2 - data->cmp[nr3], ya2 - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);

			  evNormalP(&data->normp[nr1]);
			  evTexCoord(p4x / data->pdSizeX, p4y / data->pdSizeY + 1.0);
			  evVertex(p4x - data->cmp[nr1], p4y - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);

			  evNormalP(&data->normp[nr1]);
			  evTexCoord(xb2d, yb2d);
			  evVertex(xb2 - data->cmp[nr1], yb2 - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);
			}
			else
			if (ya2 == yb2)
			{
			  p3x = xa2 + dsfx2;
			  p3y = ya2 + dsfy2;
			  p4x = xb2;
			  p4y = yb2;
			  evNewMesh(EV_TRIANGLE_STRIP);

			  evNormalP(&data->normp[nr3]);
			  evTexCoord(xa2d, ya2d);
			  evVertex(xa2 - data->cmp[nr3], ya2 - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);

			  evNormalP(&data->normp[nr3]);
			  evTexCoord(p3x / data->pdSizeX, p3y / data->pdSizeY + 1.0);
			  evVertex(p3x - data->cmp[nr3], p3y - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);

			  evNormalP(&data->normp[nr1]);
			  evTexCoord(xb2d, yb2d);
			  evVertex(xb2 - data->cmp[nr1], yb2 - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);
			}
			else
			{		// cut lines to complete corner
			  if (cutlines(xa2, ya2, xa2 + tsin180, ya2 + tsin270, xb2, yb2, xb2 + tsin270, yb2 + tsin, p3x, p3y))
			  {
			    p4x = xb2;
				p4y = yb2;
			    evNewMesh(EV_TRIANGLE_STRIP);

			    evNormalP(&data->normp[nr3]);
			    evTexCoord(xa2d, ya2d);
			    evVertex(xa2 - data->cmp[nr3], ya2 - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);

			    evNormalP(&data->normp[nr3]);
			    evTexCoord(p3x / data->pdSizeX, p3y / data->pdSizeY + 1.0);
			    evVertex(p3x - data->cmp[nr3], p3y - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);			    

			    evNormalP(&data->normp[nr1]);
			    evTexCoord(xb2d, yb2d);
			    evVertex(xb2 - data->cmp[nr1], yb2 - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);
			  }
			  else
			  {
			    cutlines(xb2, yb2, xb2 + tsin180, yb2 + tsin270, xa2, ya2, xa2 + tsin270, ya2 + tsin, p4x, p4y);
			    p3x = xa2;
				p3y = ya2;
			    evNewMesh(EV_TRIANGLE_STRIP);

			    evNormalP(&data->normp[nr3]);
			    evTexCoord(xa2d, ya2d);
			    evVertex(xa2 - data->cmp[nr3], ya2 - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);

			    evNormalP(&data->normp[nr1]);
			    evTexCoord(p4x / data->pdSizeX, p4y / data->pdSizeY + 1.0);
			    evVertex(p4x - data->cmp[nr1], p4y - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);

			    evNormalP(&data->normp[nr1]);
			    evTexCoord(xb2d, yb2d);
			    evVertex(xb2 - data->cmp[nr1], yb2 - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);
			  }
			}
		    break;
		  }
	    case 2:
		case 4:
		case 6:
		case 8:
		  {
		    p1x = xa1;
			p1y = ya1;
			p2x = xb1;
			p2y = yb1;
			p3x = xb2;
			p3y = yb2;
			p4x = xa2;
			p4y = ya2;
		    break;
		  }
	  } //switch

	  // now after cutting the edges calc&draw the rectangles inside

	  switch (corner)
	  {
	    case 1:
		case 2:
	    case 4:
		case 5:
		case 6:
		case 8:
		  {
		    cm1 = 0;
			cm2 = 3;
		    break;
		  }
	    case 3:
		case 7:
		  {
		    cm1 = 3;
			cm2 = 0;
		    break;
		  }
	  }

	  evNewMesh(EV_TRIANGLE_STRIP);

	  f1 = p4x - p1x;
	  f2 = p4y - p1y;
	  f3 = sqrt(f1 * f1 + f2 * f2); // dist
	  numcnt = int(f3 / facdist);
	  if (numcnt < 1) numcnt = 1;
	  nr1 = nr * 3;
	  nr3 = nr1 + cm2;
	  nr1 += cm1;

	  for (i = 0; i <= numcnt; i++)
	  {
	    spf3 = i * f1 / numcnt;
		spf4 = i * f2 / numcnt;
	    spf1 = spf3 + p2x;
	    spf2 = spf4 + p2y;
	    spf3 += p1x;
	    spf4 += p1y;
	    switch (corner)
		{
		  case 3:
		  case 7:
		    {
			  evNormalP(&data->normp[nr3]);
			  evTexCoord(spf1 / data->pdSizeX, spf2 / data->pdSizeY + 1.0);
			  evVertex(spf1 - data->cmp[nr3], spf2 - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);

			  evNormalP(&data->normp[nr1]);
			  evTexCoord(spf3 / data->pdSizeX, spf4 / data->pdSizeY + 1.0);
			  evVertex(spf3 - data->cmp[nr1], spf4 - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);
			  break;
			}
		  default:
		    {
			  evNormalP(&data->normp[nr1]);
			  evTexCoord(spf3 / data->pdSizeX, spf4 / data->pdSizeY + 1.0);
			  evVertex(spf3 - data->cmp[nr1], spf4 - data->cmp[nr1 + 1], data->cmp[nr1 + 2]);

			  evNormalP(&data->normp[nr3]);
			  evTexCoord(spf1 / data->pdSizeX, spf2 / data->pdSizeY + 1.0);
			  evVertex(spf1 - data->cmp[nr3], spf2 - data->cmp[nr3 + 1], data->cmp[nr3 + 2]);
			  break;
			}
		}
	  }

	} //if
	return result;
  }

PLUGINFUNC void PLUGIN_NEW_GEOM(void *dataptr, int LOD) // [builds new geometry]
  {
	register int i, k;
	float l1x, l1y, l2x, l2y; // to save calced line
	float rp1x, rp1y, rp2x, rp2y; // reference points
	float f;
	float ol[MAXSEGS][4]; // to save outline coordinates
	float tang, tcd;
	float spf1, spf2;
	int p1o = 0;
	int p2o = 0;

	data = (struct PLUGIN_DATA*)dataptr;

	tang = data->pdAng;

	while (tang >= 360) tang -= 360;
	while (tang < 0) tang += 360;
	tcd = tang * PI2 / 360;

	// calc number of segments to be drawn
	spf1 = sin(tcd);
	spf2 = cos(tcd);
	dist = fabs(spf2 * (data->pdSizeX)) + fabs(spf1 * (data->pdSizeY)); // length of roll (longest length inside corners)

	numsegs = int((dist * data->pdTessel) / ((data->pdSizeX > data->pdSizeY) ? (data->pdSizeX) : (data->pdSizeY))); // number of segs

	facdist = dist / numsegs; // width of one segment

	if (spf2 == 0) facx = 0; // x and y factors
	  else facx = facdist / spf2;
	if (spf1 == 0) facy = 0;
	  else facy = -facdist / spf1;

	// find out from which corner to start drawing
	if (tang == 0) corner = 8;
	if (tang > 0 && tang < 90) corner = 1;
	if (tang == 90) corner = 2;
	if (tang > 90 && tang < 180) corner = 3;
	if (tang == 180) corner = 4;
	if (tang > 180 && tang < 270) corner = 5;
	if (tang == 270) corner = 6;
	if (tang > 270) corner = 7;


	// check if enough memory is allocated
	checkm(dataptr, numsegs);

	// set up matrix
	precalc(dataptr, data->pdTime);

	// define reference points
	switch (corner)
	{
	  case 1: // upper left corner
	    {
		  rp1x = 0;
		  rp1y = 0;
		  rp2x = 0;
		  rp2y = 0;		  
		  break;
		}
	  case 2: // top line
	    {
		  rp1x = 0;
		  rp1y = 0;
		  rp2x = data->pdSizeX;
		  rp2y = 0;
		  break;
		}
	  case 3: // upper right corner
	    {
		  rp1x = data->pdSizeX;
		  rp1y = 0;
		  rp2x = data->pdSizeX;
		  rp2y = 0;
		  break;
		}
	  case 4: // right line
	    {
		  rp1x = data->pdSizeX;
		  rp1y = 0;
		  rp2x = data->pdSizeX;
		  rp2y = -data->pdSizeY;
		  break;
		}
	  case 5: // lower right corner
	    {
		  rp1x = data->pdSizeX;
		  rp1y = -data->pdSizeY;
		  rp2x = data->pdSizeX;
		  rp2y = -data->pdSizeY;
		  break;
		}
	  case 6: // bottom line
	    {
		  rp1x = data->pdSizeX;
		  rp1y = -data->pdSizeY;
		  rp2x = 0;
		  rp2y = -data->pdSizeY;
		  break;
		}
	  case 7: // lower right corner
	    {
		  rp1x = 0;
		  rp1y = -data->pdSizeY;
		  rp2x = 0;
		  rp2y = -data->pdSizeY;
		  break;
		}
	  case 8: // left line
	    {
		  rp1x = 0;
		  rp1y = -data->pdSizeY;
		  rp2x = 0;
		  rp2y = 0;
		  break;
		}
	} //switch

	// go!
	evNewGeom("Roll", EV_TRIANGLE_MESH, true, true, false);

	// now for every segment move reference points by the values of x and y factors so that geometry is built step-by-step
	for (i = 0; i < numsegs; i++)
	{
	  switch (corner)
	  {
	    case 1:
		  {
		    l1x = rp1x;
			l1y = rp1y;
			l2x = rp2x;
			l2y = rp2y;
			rp1y += facy; // move first point
			if (rp1y < -data->pdSizeY)
			{
			  f = rp1y + data->pdSizeY;
			  rp1y = -data->pdSizeY;
			  rp1x += fabs(f / facy) * facx;
			}
			rp2x += facx; // move second point
			if (rp2x > data->pdSizeX)
			{
			  f = rp2x - data->pdSizeX;
			  rp2x = data->pdSizeX;
			  rp2y += (f / facx) * facy;
			}
		    break;
		  }
	    case 2:
		  {
		    l1x = rp1x;
			l1y = rp1y;
			l2x = rp2x;
			l2y = rp2y;
			rp1y -= facdist;
			rp2y -= facdist;
		    break;
		  }
	    case 3:
		  {
		    l1x = rp1x;
			l1y = rp1y;
			l2x = rp2x;
			l2y = rp2y;
			rp1x += facx; // move first point
			if (rp1x < 0)
			{
			  f = -rp1x;
			  rp1x = 0;
			  rp1y -= (f / facx) * facy;
			}
			rp2y += facy; // move second point
			if (rp2y < -data->pdSizeY)
			{
			  f = rp2y + data->pdSizeY;
			  rp2y = -data->pdSizeY;
			  rp2x += fabs(f / facy) * facx;
			}
		    break;
		  }
	    case 4:
		  {
		    l1x = rp1x;
			l1y = rp1y;
			l2x = rp2x;
			l2y = rp2y;
			rp1x -= facdist;
			rp2x -= facdist;
		    break;
		  }
	    case 5:
		  {
		    l1x = rp1x;
			l1y = rp1y;
			l2x = rp2x;
			l2y = rp2y;
			rp1y += facy; // move first point
			if (rp1y > 0)
			{
			  f = -rp1y;
			  rp1y = 0;
			  rp1x -= (f / facy) * facx;
			}
			rp2x += facx; // move second point
			if (rp2x < 0)
			{
			  f = -rp2x;
			  rp2x = 0;
			  rp2y -= (f / facx) * facy;
			}
		    break;
		  }
	    case 6:
		  {
		    l1x = rp1x;
			l1y = rp1y;
			l2x = rp2x;
			l2y = rp2y;
			rp1y += facdist;
			rp2y += facdist;
		    break;
		  }
	    case 7:
		  {
		    l1x = rp1x;
			l1y = rp1y;
			l2x = rp2x;
			l2y = rp2y;
			rp1x += facx; // move first point
			if (rp1x > data->pdSizeX)
			{
			  f = rp1x - data->pdSizeX;
			  rp1x = data->pdSizeX;
			  rp1y += (f / facx) * facy;
			}
			rp2y += facy; // move second point
			if (rp2y > 0)
			{
			  f = -rp2y;
			  rp2y = 0;
			  rp2x -= (f / facy) * facx;
			}
		    break;
		  }
	    case 8:
		  {
		    l1x = rp1x;
			l1y = rp1y;
			l2x = rp2x;
			l2y = rp2y;
			rp1x += facdist;
			rp2x += facdist;
		    break;
		  }
	  } //switch
	  if (drawseg(i, l1x, l1y, l2x, l2y, rp1x, rp1y, rp2x, rp2y, dataptr)) // draw the segment
	  { // mark number of segment(s) the corner points are in
	    if ((l1x != rp1x) && (l1y != rp1y)) p1o = i;
	    if ((l2x != rp2x) && (l2y != rp2y)) p2o = i;
	  }
	  ol[i][0] = l1x; // store actual point for outline creation
	  ol[i][1] = l1y;
	  ol[i][2] = l2x;
	  ol[i][3] = l2y;
	} //for

	// now draw outline ----- corner points have to be added
	int i3;

	if (data->pdOutLine)
	{
	  evNewOutline();

	  evNormal(0, 0, 1);

	  for (i = 0; i < numsegs; i++)
	  {
	    i3 = i * 3;
	    evVertex(ol[i][0] - data->cmp[i3], ol[i][1] - data->cmp[i3 + 1], data->cmp[i3 + 2]);
		if (i == p1o) // insert corner point?
		{
		  k = (numsegs + 1) * 3;
	      switch (corner)
		  {
			case 1:
			  {
				evTexCoord(0, -1);
				evVertex(-data->cmp[k], -data->pdSizeY - data->cmp[k + 1], data->cmp[k + 2]);
				break;
			  }
			case 3:
			  {
				evTexCoord(0, 0);
				evVertex(-data->cmp[k], -data->cmp[k + 1], data->cmp[k + 2]);
				break;
			  }
			case 5:
			  {
				evTexCoord(1, 0);
				evVertex(data->pdSizeX - data->cmp[k], -data->cmp[k + 1], data->cmp[k + 2]);
				break;
			  }
			case 7:
			  {
				evTexCoord(1, -1);
				evVertex(data->pdSizeX - data->cmp[k], -data->pdSizeY - data->cmp[k + 1], data->cmp[k + 2]);
				break;
			  }
		  }		  
		}
	  }
	  evVertex(rp2x - data->cmp[i3], rp2y - data->cmp[i3 + 1], data->cmp[i3 + 2]);
	  for (i = numsegs - 1; i >= 0; i--)
	  {
	    i3 = i * 3;
		if (i == p2o) // insert corner point?
		{
		  k = (numsegs + 2) * 3;
		  switch (corner)
		  {
			case 1:
			  {
				evTexCoord(1, 0);
				evVertex(data->pdSizeX - data->cmp[k], -data->cmp[k + 1], data->cmp[k + 2]);
				break;
			  }
			case 3:
			  {
				evTexCoord(1, -1);
				evVertex(data->pdSizeX - data->cmp[k], -data->pdSizeY - data->cmp[k + 1], data->cmp[k + 2]);
				break;
			  }
			case 5:
			  {
				evTexCoord(0, -1);
				evVertex(-data->cmp[k], -data->pdSizeY - data->cmp[k + 1], data->cmp[k + 2]);
				break;
			  }
			case 7:
			  {
				evTexCoord(0, 0);
				evVertex(-data->cmp[k], -data->cmp[k + 1], data->cmp[k + 2]);
				break;
			  }
		  }
		}	
	    evVertex(ol[i][2] - data->cmp[i3], ol[i][3] - data->cmp[i3 + 1], data->cmp[i3 + 2]);
	  }
	}

	evEndGeom();
  }

// -=+=- interface functions ------------------------------------------------------------------------------------------------------------

PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *dataptr, int par_number) // redraw if param is changed
  {
  }

PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *dataptr) // free all memory
  {
    data = (struct PLUGIN_DATA*)dataptr;

	if (data->cmp != NULL) delete [] data->cmp;
	if (data->normp != NULL) delete [] data->normp;
  }

PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *dataptr) // [does nothing except existing]
  {
  }

// -=+=- eof
