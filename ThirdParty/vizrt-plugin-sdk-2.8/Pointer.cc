/*
	Everest Pointer Plugin

	This plugin generates a pointer.

	(c) 1999 Peak Software Technologies GmbH
	Author:  Michael Mittner   mm@peak.co.at
	Date:    17.11.1999           v0.1 alpha
  ---------------------------------------------------------------------
*/

#include <evCommon.h>
#include <evGeom.h>
#include <stdio.h>
#include <math.h>

#define pi 3.14159265359

static char *PLUGIN_NAME="Pointer";

struct PLUGIN_DATA // struct of needed data
  {
	float pdX1;
	float pdY1;
	float pdX2;
	float pdY2;
	float pdThick;
	int pdP1Style;
	int pdP2Style;
	float pdArLen;
	float pdArThick;
	float pdCiRad;
	int pdCiSeg;
	int pdJStyle;
  };

struct PLUGIN_DATA* data;

float vertices[1024][2]; // saves vertices for outline creation
int fcount1, fcount2; // counter for vertices


PLUGINFUNC void PLUGIN_INIT() // initializes plugin at everest startup
  {
	// init
	evRegisterPlugin(PLUGIN_NAME);

	// register buttons
	const char* stylestr[]={"  Flat  ", "Circle", "Arrow", NULL};
	const char* wdthstr[]={"Line", "Circle", NULL};
	const char* jstlstr[]={"  Round  ", "Miter", NULL};

	evRegisterParameterFloat("p1x", "Point 1 x", 100, -1000, 1000);
	evRegisterParameterFloat("p1y", "Point 1 y", 0, -1000, 1000);
	evRegisterParameterFloat("p2x", "Point 2 x", 150, -1000, 1000);
	evRegisterParameterFloat("p2y", "Point 2 y", 50, -1000, 1000);
	evRegisterParameterFloat("thick", "Width", 2, 1, 50);
	evRegisterParameterRadio("style1", "Cap Style Begin", 1, stylestr);
	evRegisterParameterRadio("style2", "Cap Style End", 2, stylestr);
	evRegisterParameterFloat("arlen", "Arrow Length", 15, 1, 100);
	evRegisterParameterFloat("arth", "Arrow Width", 6, 1, 100);
	evRegisterParameterFloat("cirad", "Circle Radius", 4, 1, 100);
	evRegisterParameterInt("ciseg", "Circle Segments", 20, 3, 100);
	evRegisterParameterRadio("jstl", "Joint Style", 0, jstlstr);
    
    evRegisterInfoText("info", "Pointer v1.1\n\n(c) 1999-2003 vizrt\n\nwritten by mmittner@vizrt.com");
  }

bool cutlines(float xa1, float ya1, float xa2, float ya2, float xb1, float yb1, float xb2, float yb2, float &xr, float &yr)
  {
	float den = (xa2 - xa1) * (yb2 - yb1) - (ya2 - ya1) * (xb2 - xb1);
	
	if (den == 0.0)
		return false;
		
	float r = ((ya1 - yb1) * (xb2 - xb1) - (xa1 - xb1) * (yb2 - yb1)) / den;
	float s = ((ya1 - yb1) *( xa2 - xa1) - (xa1 - xb1) * (ya2 - ya1)) / den;

	xr = xa1 + r * (xa2 - xa1);
	yr = ya1 + r * (ya2 - ya1);
	
	if (r >= 0.0 && r <= 1.0 && s >= 0.0 && s <= 1)
		return true;
		
	return false;
}

PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *dataptr) // initialize plugin functions
{
}

PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *dataptr)
{
}

bool circlepts(float r, float xi, float ang, float &x1r, float &y1r, float &x2r, float &y2r) // calcs circle coordinates
  {
	float fx, fy, fr;
	if (xi>2*r) return false; else 
	  {
		fr = sqrt(2 * xi * r - xi * xi);
		fx = sin((ang + 90) * 2 * pi / 360) * fr;
		fy = cos((ang + 90) * 2 * pi / 360) * fr;
		x1r = sin(ang * 2 * pi / 360) * (r - xi) + fx;
		y1r = cos(ang * 2 * pi / 360) * (r - xi) + fy;
		x2r = sin(ang * 2 * pi / 360) * (r - xi) - fx;
		y2r = cos(ang * 2 * pi / 360) * (r - xi) - fy;
		return true;
	  }
  }

void vertex1(float x, float y) // draws vertex and saves at position fcount1
  {
	evVertex(x, y, 0);
	vertices[fcount1][0] = x;
	vertices[fcount1][1] = y;
	fcount1++;
  }

void vertex2(float x, float y) // draws vertex and saves at position fcount2
  {
	evVertex(x, y, 0);
	vertices[fcount2][0] = x;
	vertices[fcount2][1] = y;
	fcount2--;
  }

void svertex1(float x, float y) // saves vertex at position fcount1
  {
	vertices[fcount1][0] = x;
	vertices[fcount1][1] = y;
	fcount1++;
  }

void svertex2(float x, float y) // saves vertex at position fcount2
  {
	vertices[fcount2][0] = x;
	vertices[fcount2][1] = y;
	fcount2--;
  }

PLUGINFUNC void PLUGIN_NEW_GEOM(void *dataptr, int LOD) // build new geometry
  {
	float f1, f2, f3, f4, tfx, tfy, ang1, ang2, delta, ccorr, ccx1, ccy1, ccx2, ccy2, tf;
	register int i, k;
	int swap1, swap2;
    float swap3;

	data=(struct PLUGIN_DATA*)dataptr;

	// initialze

	fcount1 = 0;
	fcount2 = 1023;

	evNewGeom("Pointer", EV_TRIANGLE_MESH, true, false, false);

	evNormal(0, 0, 1);

	// calc angles and lens -------------------------------------------------------------------------------------------------------------

	if (data->pdY1 != 0) ang1 = atan(data->pdX1 / float(data->pdY1)) * 360 / (2 * pi); else ang1 = 90;

	if ((data->pdY2 - data->pdY1) != 0) ang2 = atan((data->pdX2 - data->pdX1) / float(data->pdY2 - data->pdY1)) * 360 / (2 * pi);
	  else ang2 = 90;

	if (data->pdY1 < 0) ang1 += 180;

	if ((data->pdY1 == 0) && (data->pdX1 < 0)) ang1 += 180;

	if (data->pdY2 < data->pdY1) ang2 += 180;

	if ((data->pdY2 == data->pdY1) && (data->pdX2 < data->pdX1)) ang2 += 180;

	// correction value for circle drawing ----------------------------------------------------------------------------------------------

	if (data->pdCiRad > data->pdThick) ccorr = sqrt(data->pdCiRad * data->pdCiRad - data->pdThick * data->pdThick);
	  else ccorr=0;

	if (data->pdP1Style == 1)
	  {
		ccx1 = sin((ang1) * 2 * pi / 360) * ccorr;
		ccy1 = cos((ang1) * 2 * pi / 360) * ccorr;
	  }
	else
	  {
		ccx1 = 0;
		ccy1 = 0;
	  }
	if (data->pdP2Style == 1)
	  {
		ccx2 =- sin((ang2) * 2 * pi / 360) * ccorr;
		ccy2 =- cos((ang2) * 2 * pi / 360) * ccorr;
	  }
	else
	  {
		ccx2 = 0;
		ccy2 = 0;
	  }

	// arrow or circle line 1 -----------------------------------------------------------------------------------------------------------
	switch (data->pdP1Style)
	  {
		case 0: break;
		case 1: // draw a circle
		  {
			// half circle without cut
			evNewMesh(EV_TRIANGLE_STRIP);
			circlepts(data->pdCiRad, 0, ang1, f1, f2, f3, f4);
			vertex1(-f1, -f2);
			tfx = .2;

			while (tfx < data->pdCiRad + ccorr)
			  {
				circlepts(data->pdCiRad, tfx, ang1, f1, f2, f3, f4);
				vertex1(-f3, -f4);
				vertex2(-f1, -f2);
				tfx += sin(tfx * pi / (2 * data->pdCiRad)) * 2 + .2;
			  }

			circlepts(data->pdCiRad, data->pdCiRad + ccorr, ang1, f1, f2, f3, f4);
			vertex1(-f3, -f4);
			vertex2(-f1, -f2);
			break;
		  }
		case 2: // draw an arrow
	      {
			f1 = sin((ang1 + 90) * 2 * pi / 360) * data->pdArThick;
			f2 = cos((ang1 + 90) * 2 * pi / 360) * data->pdArThick;
			evNewMesh(EV_TRIANGLE_STRIP);
			vertex1(-sin(ang1 * 2 * pi / 360) * (data->pdArLen), -cos(ang1 * 2 * pi / 360) * (data->pdArLen));
			vertex1(f1, f2);
			vertex2(-f1, -f2);
			break;
		  }
	  } //switch

	// correction values for line drawing -----------------------------------------------------------------------------------------------
	f1 = sin((ang1 + 90) * 2 * pi / 360) * data->pdThick;
	f2 = cos((ang1 + 90) * 2 * pi / 360) * data->pdThick;
	f3 = sin((ang2 + 90) * 2 * pi / 360) * data->pdThick;
	f4 = cos((ang2 + 90) * 2 * pi / 360) * data->pdThick;

	delta = ang1 - ang2;
	while (delta < 0) delta += 360;

	// draw the lines -------------------------------------------------------------------------------------------------------------------
	if (delta == 0) // same angle -> simply draw one long line
	  {
		evNewMesh(EV_TRIANGLE_STRIP);
		vertex2(-f1 + ccx1, -f2 + ccy1);
		vertex1(f1 + ccx1, f2 + ccy1);
		vertex2(data->pdX2 - f1, data->pdY2 - f2);
		vertex1(data->pdX2 + f1, data->pdY2 + f2);
	  }
	else
	if (delta < 180) // angle<180 -> cut "upper" line
	  {
		if (cutlines(-f1, -f2, data->pdX1 - f1, data->pdY1 - f2, data->pdX1 - f3, data->pdY1 - f4, data->pdX2 - f3, data->pdY2 - f4,
	      tfx, tfy))
		  {
			// line 1
			evNewMesh(EV_TRIANGLE_FAN);
			vertex1(f1 + ccx1, f2 + ccy1);
			evVertex(data->pdX1 + f1, data->pdY1 + f2, 0);
			evVertex(data->pdX1, data->pdY1, 0);
			evVertex(tfx, tfy, 0);
			vertex2(-f1 + ccx1, -f2 + ccy1);
			svertex2(tfx, tfy);

			// joint
			if (data->pdJStyle == 0)
			  {
				evNewMesh(EV_TRIANGLE_FAN);
				evVertex(data->pdX1, data->pdY1, 0);
				tf = (ang1 + 90);

				while (tf > (ang2 + 90))
				  {
					vertex1(data->pdX1 + sin(tf * 2 * pi / 360) * data->pdThick, data->pdY1 + cos(tf * 2 * pi / 360) * data->pdThick);
					tf -= 360 / data->pdCiSeg;
				  }

				vertex1(data->pdX1 + sin((ang2 + 90) * 2 * pi / 360) * data->pdThick, data->pdY1 +
				cos((ang2 + 90) * 2 * pi / 360) * data->pdThick);
			  }
			else // miter
			  {
				evNewMesh(EV_TRIANGLE_FAN);
				evVertex(data->pdX1, data->pdY1, 0);
				vertex1(data->pdX1 + sin((ang1 + 90) * 2 * pi / 360) * data->pdThick, data->pdY1 +
				  cos((ang1 + 90) * 2 * pi / 360) * data->pdThick);

				vertex1(data->pdX1 - (tfx - data->pdX1), data->pdY1 - (tfy - data->pdY1));
				vertex1(data->pdX1 + sin((ang2 + 90) * 2 * pi / 360) * data->pdThick, data->pdY1 + 
				  cos((ang2 + 90) * 2 * pi / 360) * data->pdThick);
			  }
			// line 2
			evNewMesh(EV_TRIANGLE_FAN);
			vertex1(data->pdX2 + f3 + ccx2, data->pdY2 + f4 + ccy2);
			evVertex(data->pdX2 - f3 + ccx2, data->pdY2 - f4 + ccy2, 0);
			vertex2(tfx, tfy);
			svertex2(data->pdX2 - f3 + ccx2, data->pdY2 - f4 + ccy2);
			evVertex(data->pdX1, data->pdY1, 0);
			evVertex(data->pdX1 + f3, data->pdY1 + f4, 0);
		  }
		else
		  {
			// angle too low to cut
			evNewMesh(EV_TRIANGLE_STRIP);
			evVertex(-f1, -f2, 0);
			evVertex(f1, f2, 0);
			evVertex(data->pdX1 - f1, data->pdY1 - f2, 0);
			evVertex(data->pdX1 + f1, data->pdY1 + f2, 0);
			evNewMesh(EV_TRIANGLE_STRIP);
			evVertex(data->pdX1 - f3, data->pdY1 - f4, 0);
			evVertex(data->pdX1 + f3, data->pdY1 + f4, 0);
			evVertex(data->pdX2 - f3, data->pdY2 - f4, 0);
			evVertex(data->pdX2 + f3, data->pdY2 + f4, 0);
		  }
	  }
	else
	if (delta == 180) // same direction -> just one line to draw
	  {
		evNewMesh(EV_TRIANGLE_STRIP);
		if (sqrt(data->pdX1 * data->pdX1 + data->pdY1 * data->pdY1) >
	      sqrt((data->pdX2 - data->pdX1) * (data->pdX2 - data->pdX1) + (data->pdY2 - data->pdY1) * (data->pdY2 - data->pdY1)))
		  {
			vertex2(-f1 + ccx1, -f2 + ccy1);
			vertex1(f1 + ccx1, f2 + ccy1);
			vertex2(data->pdX1 - f1, data->pdY1 - f2);
			vertex1(data->pdX1 + f1, data->pdY2 + f2);
		  }
		else
		  {
			vertex2(data->pdX2 - f3 + ccx2, data->pdY2 - f4 + ccy2);
			vertex1(data->pdX2 + f3 + ccx2, data->pdY2 + f4 + ccy2);
			vertex2(data->pdX1 - f3, data->pdY1 - f4);
			vertex1(data->pdX1 + f3, data->pdY2 + f4);
		  }
	  }
	else // angle>180 -> cut "lower" line
	  {
		if (cutlines(f1, f2, data->pdX1 + f1, data->pdY1 + f2, data->pdX1 + f3, data->pdY1 + f4, data->pdX2 + f3, data->pdY2 + f4,
		  tfx, tfy))
		  {
			// line 1
			evNewMesh(EV_TRIANGLE_FAN);
			vertex2(-f1 + ccx1, -f2 + ccy1);
			vertex1(f1 + ccx1, f2 + ccy1);
			vertex1(tfx, tfy);
			evVertex(data->pdX1, data->pdY1, 0);
			evVertex(data->pdX1 - f1, data->pdY1 - f2, 0);

			// joint
			if (data->pdJStyle == 0) // round
			  {
				swap1 = fcount2; // vertices have to be swapped for outline creation
				evNewMesh(EV_TRIANGLE_FAN);
				evVertex(data->pdX1, data->pdY1, 0);
				tf = (ang2 - 90);

				while (tf > (ang1 - 90))
				  {
					vertex2(data->pdX1 + sin(tf * 2 * pi / 360) * data->pdThick, data->pdY1 + cos(tf * 2 * pi / 360) * data->pdThick);
					tf -= 360 / data->pdCiSeg;
				  }

				vertex2(data->pdX1 + sin((ang1 - 90) * 2 * pi / 360) * data->pdThick, data->pdY1 +
				  cos((ang1 - 90) * 2 * pi / 360) * data->pdThick);
				swap2 = fcount2 + 1;

				while (swap1 > swap2)
				  {
					swap3 = vertices[swap1][0];
					vertices[swap1][0] = vertices[swap2][0];
					vertices[swap2][0] = swap3;
					swap3 = vertices[swap1][1];
					vertices[swap1][1] = vertices[swap2][1];
					vertices[swap2][1] = swap3;
					swap1--;
					swap2++;
				  }
			  }
			else // miter
			  {
				evNewMesh(EV_TRIANGLE_FAN);
				evVertex(data->pdX1, data->pdY1, 0);
				vertex2(data->pdX1 + sin((ang2 - 90) * 2 * pi / 360) * data->pdThick, data->pdY1 +
				  cos((ang2 - 90) * 2 * pi / 360) * data->pdThick);
				swap1 = fcount2 + 1; // vertices have to be swapped for outline creation
				vertex2(data->pdX1 - (tfx - data->pdX1), data->pdY1 - (tfy - data->pdY1));
				vertex2(data->pdX1 + sin((ang1 - 90) * 2 * pi / 360) * data->pdThick, data->pdY1 +
				  cos((ang1 - 90) * 2 * pi / 360) * data->pdThick);
				swap2 = fcount2 + 1;
				swap3 = vertices[swap1][0];
				vertices[swap1][0] = vertices[swap2][0];
				vertices[swap2][0] = swap3;
				swap3 = vertices[swap1][1];
				vertices[swap1][1] = vertices[swap2][1];
				vertices[swap2][1] = swap3;                
			  }
			// line 2
			evNewMesh(EV_TRIANGLE_FAN);
			vertex2(data->pdX2 - f3 + ccx2, data->pdY2 - f4 + ccy2);
			evVertex(data->pdX1 - f3, data->pdY1 - f4, 0);
			evVertex(data->pdX1, data->pdY1, 0);
			vertex1(tfx, tfy);
			vertex1(data->pdX2 + f3 + ccx2, data->pdY2 + f4 + ccy2);
		  }
		else
		  {
			// angle too low to cut
			evNewMesh(EV_TRIANGLE_STRIP);
			evVertex(-f1, -f2, 0);
			evVertex(f1, f2, 0);
			evVertex(data->pdX1 - f1, data->pdY1 - f2, 0);
			evVertex(data->pdX1 + f1, data->pdY1 + f2, 0);
			evNewMesh(EV_TRIANGLE_STRIP);
			evVertex(data->pdX1 - f3, data->pdY1 - f4, 0);
			evVertex(data->pdX1 + f3, data->pdY1 + f4, 0);
			evVertex(data->pdX2 - f3, data->pdY2 - f4, 0);
			evVertex(data->pdX2 + f3, data->pdY2 + f4, 0);
		  }
	  }

	// arrow or circle line 2 -----------------------------------------------------------------------------------------------------------
	switch (data->pdP2Style)
	  {
		case 0: break;
		case 1: // draw a circle
	      {
			// half circle without cut
			evNewMesh(EV_TRIANGLE_STRIP);
			tfx = data->pdCiRad + ccorr;

			while (tfx > 0)
			  {
				circlepts(data->pdCiRad, tfx, ang2, f1, f2, f3, f4);
				vertex2(data->pdX2 + f3, data->pdY2 + f4);
				vertex1(data->pdX2 + f1, data->pdY2 + f2);
				tfx -= sin(tfx * pi / (2 * data->pdCiRad)) * 2 + .2;
			  }

			circlepts(data->pdCiRad, 0, ang2, f1, f2, f3, f4);
			vertex1(data->pdX2 + f1, data->pdY2 + f2);
			break;
		  }
		case 2: // draw an arrow
	      {
			f1 = sin((ang2 + 90) * 2 * pi / 360) * data->pdArThick;
			f2 = cos((ang2 + 90) * 2 * pi / 360) * data->pdArThick;
			evNewMesh(EV_TRIANGLE_STRIP);
			vertex2(data->pdX2 - f1, data->pdY2 - f2);
			vertex1(data->pdX2 + f1, data->pdY2 + f2);
			vertex1(data->pdX2 + sin(ang2 * 2 * pi / 360) * (data->pdArLen), data->pdY2 + cos(ang2 * 2 * pi / 360) * (data->pdArLen));
			break;
		  }
	  } //switch 

	// draw outline ---------------------------------------------------------------------------------------------------------------------

	evNewOutline();

	evNormal(0, 0, 1);

	for (i = 0; i < fcount1; i++) evVertex(vertices[i][0], vertices[i][1], 0);
	for (i = fcount2 + 1; i < 1024; i++) evVertex(vertices[i][0], vertices[i][1], 0);

	// end ------------------------------------------------------------------------------------------------------------------------------
	evEndGeom();
}
