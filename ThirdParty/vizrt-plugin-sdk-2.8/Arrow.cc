/*
	Everest Arrow Plugin

	This plugin generates am arrow.

	(c) 2001 Peak Software Technologies GmbH
	Author:  Hubert Oehm 
  ---------------------------------------------------------------------
*/

#include <evCommon.h>
#include <evGeom.h>
#include <evMath.h>
#include <stdio.h>
#include <math.h>

static char *PLUGIN_NAME = "Arrow";

struct PLUGIN_DATA // struct of needed data
{
	float pdX1;
	float pdY1;
	float pdZ1;
	float pdX2;
	float pdY2;
	float pdZ2;
	float pdWidth;
	int pdStyle1;
	int pdStyle2;
    float pdArrowWidth;
    float pdArrowLength;
    float pdDiameter;
};

PLUGINFUNC void PLUGIN_INIT() // initializes plugin at everest startup
{
	// init
	evRegisterPlugin(PLUGIN_NAME);

	// register buttons
	const char* stylestr[3] = { "  Flat  ", "Arrow", NULL };

	evRegisterParameterFloat("Point1X", "Point 1 x",   0.0, -50000.0, 50000.0);
	evRegisterParameterFloat("Point1Y", "Point 1 y",   0.0, -50000.0, 50000.0);
	evRegisterParameterFloat("Point1Z", "Point 1 z",   0.0, -50000.0, 50000.0);
	evRegisterParameterFloat("Point2X", "Point 2 x", 100.0, -50000.0, 50000.0);
	evRegisterParameterFloat("Point2Y", "Point 2 y",   0.0, -50000.0, 50000.0);
	evRegisterParameterFloat("Point2Z", "Point 2 z",   0.0, -50000.0, 50000.0);
	evRegisterParameterFloat("Width", "Width", 5.0, 0.0, 500.0);
	evRegisterParameterRadio("Style1", "Style1", 1, stylestr);
	evRegisterParameterRadio("Style2", "Style2", 1, stylestr);
	evRegisterParameterFloat("ArrowWidth", "Arrow Width", 15, -1000, 1000);
	evRegisterParameterFloat("ArrowLength", "Arrow Length", 25, -1000, 1000);
//	evRegisterParameterFloat("Diameter", "Diameter", 25, -1000, 1000);  // in case we have the circle
}


PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *dataptr) // initialize plugin functions
{
}

PLUGINFUNC void PLUGIN_NEW_GEOM(void *dataptr, int LOD) // build new geometry
{
	struct PLUGIN_DATA* data=(struct PLUGIN_DATA*)dataptr;

	// initialze
	evNewGeom("Arrow", EV_TRIANGLE_MESH, true, false, false);

	evNormal(0, 0, 1);
    
    // from p1 to p2
    evVertex3D p1(data->pdX1, data->pdY1, data->pdZ1);
    evVertex3D p2(data->pdX2, data->pdY2, data->pdZ2);
    evVertex3D pd = p2 - p1; // the direction of my arrow
    
	// what difference do we have in Z between p1 and p2
	float z_difference = pd.get_z();

    // no arrow with len 0
    float length = pd.normalize();
    if (length == 0.0)
    {
        evEndGeom();
        return;
    }

    // normal vector to line
    evVertex2D pn(-pd.get_y(), pd.get_x());

	// calculate the effective size of the arrow cap
    float arrowlen;
    const float sizefac = .82;

    if ((sizefac * length) <= data->pdArrowLength * 2.) // make arrows shorter to fit
        arrowlen = length / 2. * sizefac;
    else 
        arrowlen = data->pdArrowLength;            

    if (arrowlen <= FLT_MIN)
    {
        evEndGeom();
        return;
    }

	// which z-values do I need at the connection points from the cap to the middle part of the arrow
	float arrow_factor = arrowlen / length;
	float arrow_z1 = data->pdZ1 + z_difference * arrow_factor;
	float arrow_z2 = data->pdZ2 - z_difference * arrow_factor;


	// draw the arrow
    evNewMesh(EV_TRIANGLE_STRIP);
    switch (data->pdStyle1)
    {
        case 0:
            // rectangle for flat
            evVertex(data->pdX1 + pn.get_x() * data->pdWidth, data->pdY1 + pn.get_y() * data->pdWidth, data->pdZ1);
            evVertex(data->pdX1 - pn.get_x() * data->pdWidth, data->pdY1 - pn.get_y() * data->pdWidth, data->pdZ1);
            break;

        case 1:
            // first arrow
            evVertex(data->pdX1, data->pdY1, data->pdZ1);
            evVertex(data->pdX1 + pd.get_x() * arrowlen - pn.get_x() * data->pdArrowWidth, 
                     data->pdY1 + pd.get_y() * arrowlen - pn.get_y() * data->pdArrowWidth,
					 arrow_z1);
            evVertex(data->pdX1 + pd.get_x() * arrowlen + pn.get_x() * data->pdArrowWidth, 
                     data->pdY1 + pd.get_y() * arrowlen + pn.get_y() * data->pdArrowWidth,
					 arrow_z1);

            // the rectangle for the arrow
            evNewMesh(EV_TRIANGLE_STRIP);

            evVertex(data->pdX1 + pd.get_x() * arrowlen + pn.get_x() * data->pdWidth, 
                     data->pdY1 + pd.get_y() * arrowlen + pn.get_y() * data->pdWidth,
					 arrow_z1);
            evVertex(data->pdX1 + pd.get_x() * arrowlen - pn.get_x() * data->pdWidth, 
                     data->pdY1 + pd.get_y() * arrowlen - pn.get_y() * data->pdWidth,
					 arrow_z1);
            break;
    }
    switch (data->pdStyle2)
    {
        case 0:
            // rectangle for flat
            evVertex(data->pdX2 + pn.get_x() * data->pdWidth, data->pdY2 + pn.get_y() * data->pdWidth, data->pdZ2);
            evVertex(data->pdX2 - pn.get_x() * data->pdWidth, data->pdY2 - pn.get_y() * data->pdWidth, data->pdZ2);
            break;

        case 1:
            // the rectangle for the arrow
            evVertex(data->pdX2 - pd.get_x() * arrowlen + pn.get_x() * data->pdWidth, 
                     data->pdY2 - pd.get_y() * arrowlen + pn.get_y() * data->pdWidth,
					 arrow_z2);
            evVertex(data->pdX2 - pd.get_x() * arrowlen - pn.get_x() * data->pdWidth, 
                     data->pdY2 - pd.get_y() * arrowlen - pn.get_y() * data->pdWidth,
					 arrow_z2);

            // second arrow
            evNewMesh(EV_TRIANGLE_STRIP);
            evVertex(data->pdX2, data->pdY2, data->pdZ2);
            evVertex(data->pdX2 - pd.get_x() * arrowlen + pn.get_x() * data->pdArrowWidth, 
                     data->pdY2 - pd.get_y() * arrowlen + pn.get_y() * data->pdArrowWidth,
					 arrow_z2);
            evVertex(data->pdX2 - pd.get_x() * arrowlen - pn.get_x() * data->pdArrowWidth, 
                     data->pdY2 - pd.get_y() * arrowlen - pn.get_y() * data->pdArrowWidth,
					 arrow_z2);
            break;
    }
    
    
    // the outline
    evNewOutline();
    evNormal(0, 0, 1);
    switch (data->pdStyle1)
    {
        case 0:
            evVertex(data->pdX1 + pn.get_x() * data->pdWidth, data->pdY1 + pn.get_y() * data->pdWidth, data->pdZ1);
            evVertex(data->pdX1 - pn.get_x() * data->pdWidth, data->pdY1 - pn.get_y() * data->pdWidth, data->pdZ1);
            break;
            
        case 1:
            evVertex(data->pdX1 + pd.get_x() * arrowlen + pn.get_x() * data->pdWidth, 
                     data->pdY1 + pd.get_y() * arrowlen + pn.get_y() * data->pdWidth,
					 arrow_z1);
            
            evVertex(data->pdX1 + pd.get_x() * arrowlen + pn.get_x() * data->pdArrowWidth, 
                     data->pdY1 + pd.get_y() * arrowlen + pn.get_y() * data->pdArrowWidth, 
					 arrow_z1);

            evVertex(data->pdX1, data->pdY1, data->pdZ1);

            evVertex(data->pdX1 + pd.get_x() * arrowlen - pn.get_x() * data->pdArrowWidth, 
                     data->pdY1 + pd.get_y() * arrowlen - pn.get_y() * data->pdArrowWidth,
					 arrow_z1);
            
            evVertex(data->pdX1 + pd.get_x() * arrowlen - pn.get_x() * data->pdWidth, 
                     data->pdY1 + pd.get_y() * arrowlen - pn.get_y() * data->pdWidth,
					 arrow_z1);
            break;
    }
    switch (data->pdStyle2)
    {
        case 0:
            evVertex(data->pdX2 - pn.get_x() * data->pdWidth, data->pdY2 - pn.get_y() * data->pdWidth, data->pdZ2);
            evVertex(data->pdX2 + pn.get_x() * data->pdWidth, data->pdY2 + pn.get_y() * data->pdWidth, data->pdZ2);
            break;
            
        case 1:
            evVertex(data->pdX2 - pd.get_x() * arrowlen - pn.get_x() * data->pdWidth, 
                     data->pdY2 - pd.get_y() * arrowlen - pn.get_y() * data->pdWidth,
					 arrow_z2);
                     
            // the second arrow
            evVertex(data->pdX2 - pd.get_x() * arrowlen - pn.get_x() * data->pdArrowWidth, 
                     data->pdY2 - pd.get_y() * arrowlen - pn.get_y() * data->pdArrowWidth,
					 arrow_z2);

            evVertex(data->pdX2, data->pdY2, data->pdZ2);

            evVertex(data->pdX2 - pd.get_x() * arrowlen + pn.get_x() * data->pdArrowWidth, 
                     data->pdY2 - pd.get_y() * arrowlen + pn.get_y() * data->pdArrowWidth,
					 arrow_z2);
                     
            // the rest of the rectangle
            evVertex(data->pdX2 - pd.get_x() * arrowlen + pn.get_x() * data->pdWidth, 
                     data->pdY2 - pd.get_y() * arrowlen + pn.get_y() * data->pdWidth,
					 arrow_z2);
            break;
    }
	evEndGeom();
}
