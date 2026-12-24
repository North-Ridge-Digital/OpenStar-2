/*=========================================================================

    This Plugin constructs a rectangle that is tesselated into smaller
    rectangles. It behaves correctly when lit by a spotlight.

=========================================================================*/


#include <evCommon.h>
#include <evGeom.h>
#include <stdio.h>
#include <math.h>



static char* PLUGIN_NAME = "Rectangle";


/*=========================================================================

  PLUGIN_INIT

  initializing function for the plugin called during everest
  system startup. It must register the PLUGIN to everest
  (name, parameters, etc.)

  Use it also for global
  initializations to be done only once (e.g. vertex calculation
  for a circle with a fixed number of vertices etc.)

=========================================================================*/


typedef struct POINT
{
    float x;
    float y;
    POINT(float _x=0., float _y=0.)	{x=_x;y=_y;}
} POINT;

class RECT
{
public:
    float left;
    float top;
    float right;
    float bottom;

public:
    RECT(const float l, const float t, const float r, const float b)
        {left = l; top = t; right = r;  bottom = b;}
    ~RECT() {}
    float Width() const {return right-left;}
    float Height()const {return top-bottom;}
};

class RGBAColor
{
protected:
    union {
    unsigned long m_rgbaValue;
    struct _RGBA {
        unsigned char r;
        unsigned char g;
        unsigned char b;
        unsigned char a;
    } m_rgba;
    };

public:
    RGBAColor(unsigned long clrRGBA = 0L);
    RGBAColor(unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha = 0xff);

    void SetRed(unsigned char red)      { m_rgba.r = red; }
    void SetGreen(unsigned char green)  { m_rgba.g = green; }
    void SetBlue(unsigned char blue)    { m_rgba.b = blue; }
    void SetAlpha(unsigned char alpha)  { m_rgba.a = alpha; }

    unsigned char Red() const       { return m_rgba.r; }
    unsigned char Green() const     { return m_rgba.g; }
    unsigned char Blue() const      { return m_rgba.b; }
    unsigned char Alpha() const     { return m_rgba.a; }
    operator unsigned long ()       { return m_rgbaValue; }
    const RGBAColor& operator= (unsigned long rgba) { m_rgbaValue = rgba; return *this;}
};

RGBAColor::RGBAColor(unsigned long clrRGBA)
{
    m_rgbaValue = clrRGBA;
}

RGBAColor::RGBAColor(unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
    m_rgba.r = red;
    m_rgba.g = green;
    m_rgba.b = blue;
    m_rgba.a = alpha;
}

////////////////////////////////////////////////////////////////////////////

typedef struct PLUGIN_DATA
{
    int iStep;
    float fBevel;
    float fWidth;
    float fHeight;
    int iCorners;
    int iUseVertexColors;
    unsigned long clrUprLeft;
    unsigned long clrLwrLeft;
    unsigned long clrUprRight;
    unsigned long clrLwrRight;
} PLUGIN_DATA;


class CRectangle
{
protected:
    int m_iStep;                // tesselation
    float m_fBevel;             // bevel = width of round corners
    float m_fWidth;             // width of rectangle
    float m_fHeight;            // height of rectangle
    int m_iCorners;             // resolution of corners
    int m_iUseVertexColors;     // true = use vertex colors; false = off
	int cur_oV;					// current number of outline vertices
    RGBAColor m_clrUprLeft;     // color for upper/left corner
    RGBAColor m_clrLwrLeft;     // color for lower/left corner
    RGBAColor m_clrUprRight;    // color for upper/right corner
    RGBAColor m_clrLwrRight;    // color for lower/right corner

    enum Corner {cornTopLeft, cornTopRight, cornBottomLeft, cornBottomRight,
                olTop, olRight, olBottom, olLeft};

private:
    POINT *m_pVertices;
    int m_nVerticesSize;
    POINT *m_oVertices;
    int m_oVerticesSize;

public:
    CRectangle(PLUGIN_DATA *pData);
    ~CRectangle();

    static void Init(); /* initialization stuff */

    int PlugInNewGeom(int LOD);

protected:
    void Start();       // start new geom drawing
    void End();         // end new geom drawing
    int allocateVertices(int nSize);
    int allocateOutlineVertices(int nSize);
    int drawRect(int nStep, const RECT& rc);
    int drawCorner(int nCorners, int nTesselation, const RECT& rc, Corner where);
	void drawOutline();
    unsigned long pointColor(float x, float y) const;

    inline float normX(float x) const   { return (x+m_fWidth/2.)/m_fWidth; }
    inline float normY(float y) const   { return (y+m_fHeight/2.)/m_fHeight; }
    void addToOutline(const POINT& pt, Corner where);
    void calcOutline(int step, const RECT& rc, Corner where);

private:
    inline void _drawTriangleStrip(POINT* point, int nLines, int nCols) const;
};

CRectangle::CRectangle(PLUGIN_DATA *pData)
{
    m_nVerticesSize = 0;
    m_pVertices = NULL;
    m_oVerticesSize = 0;
    m_oVertices = NULL;
    m_iStep = pData->iStep;
    m_fBevel = pData->fBevel;
    m_fWidth = pData->fWidth;
    m_fHeight = pData->fHeight;
    m_iCorners = pData->iCorners;
    m_iUseVertexColors = pData->iUseVertexColors;
    m_clrUprLeft = pData->clrUprLeft;
    m_clrLwrLeft = pData->clrLwrLeft;
    m_clrUprRight = pData->clrUprRight;
    m_clrLwrRight = pData->clrLwrRight;
}

CRectangle::~CRectangle()
{
    if(m_pVertices) delete[] m_pVertices;
    if(m_oVertices) delete[] m_oVertices;
}

void CRectangle::Init()
{
    evRegisterPlugin(PLUGIN_NAME);
    evRegisterParameterInt  ("Tesselation", "Tesselation", 1, 1, 100);
    evRegisterParameterFloat("bevel", "Bevel", 0.0, 0.0, 50.0);
    evRegisterParameterFloat("width", "Width", 100.0, 0.0, 1000.0);
    evRegisterParameterFloat("height", "Height", 100.0, 0.0, 1000.0);
    evRegisterParameterInt("corners", "Corners", 20, 0, 100);
    evRegisterParameterBool ("use_vertexcolors", "Use Vertexcolors", 0);
    evRegisterParameterColor("upperleft", "UpperLeft", 0xFFFFFFFF);
    evRegisterParameterColor("lowerleft",  "LowerLeft", 0xFFFFFFFF);
    evRegisterParameterColor("upperright", "UpperRight", 0xFFFFFFFF);
    evRegisterParameterColor("lowerright",  "LowerRight", 0xFFFFFFFF);
}
////////////////////////////////////////////////////////////////////////////

PLUGINFUNC void PLUGIN_INIT()
{
    CRectangle::Init();
}

/*=========================================================================

  PLUGIN_NEW_GEOM

  this function is called if the user wants to create a new object
  of this type.

=========================================================================*/

PLUGINFUNC void PLUGIN_NEW_GEOM(void *dataptr, int LOD)
{
    CRectangle rect((PLUGIN_DATA*)dataptr);
    rect.PlugInNewGeom(LOD);
}

int CRectangle::PlugInNewGeom(int LOD)
{
    // check for valid object and LOD parameter ...
    if (this == NULL || LOD < 0 || LOD > 5)
        return -1;

    const float div[6] = { 1.0, 1.6, 2.0, 2.6, 4.0, 5.3 };

    if(m_fWidth < m_fBevel*2.) m_fWidth = m_fBevel*2.;
    if(m_fHeight < m_fBevel*2.) m_fHeight = m_fBevel*2.;
    float fHalfWidth = m_fWidth/2.;
    float fHalfHeight= m_fHeight/2.;

    // make points for the 'inner' rectangle ...
    RECT rc(-fHalfWidth + m_fBevel, fHalfHeight - m_fBevel, fHalfWidth - m_fBevel, -fHalfHeight + m_fBevel);

    // start new geom
    Start();
    int nTesselation = float(m_iStep) / div[LOD];
    if (nTesselation < 1) nTesselation = 1;

	int nCorner = 1;
	
    if (m_fBevel > 0. && m_iCorners) {
        nCorner = float(m_iCorners) / div[LOD]; // number of corners for round corners...
        if (nCorner < 1) nCorner = 1;
	}
	
	int nOutlineVertices;
	
	if (m_fBevel <= 0.)
		nOutlineVertices = 4 * nTesselation;
	else
		nOutlineVertices = 4 * (nTesselation + nCorner);

    if (!allocateOutlineVertices(nOutlineVertices))
        return false;

	cur_oV = 0;

    // draw it ...
    int step = float(m_iStep) / div[LOD];
    if(step < 1) step = 1;

    // inner rectangle
    if (rc.left < 0. && rc.top > 0.)
        drawRect(step, rc);

    if (m_fBevel > 0.) 
	{
        if (rc.left < 0.) {
            // top rectangle
            drawRect(step, RECT(rc.left, fHalfHeight, rc.right, rc.top));
            calcOutline(nTesselation, RECT(rc.left, fHalfHeight, rc.right, rc.top), olTop);
		}

    	if (nCorner) 
        	drawCorner(nCorner, nTesselation, rc, cornTopLeft);

        if (rc.top > 0.) {
            // left rectangle
            drawRect(step, RECT(-fHalfWidth, rc.top, rc.left, rc.bottom));
            calcOutline(nTesselation, RECT(-fHalfWidth, rc.top, rc.left, rc.bottom), olLeft);
		}

    	if (nCorner) 
    	   drawCorner(nCorner, nTesselation, rc, cornBottomLeft);

        if (rc.left < 0.) {
           // bottom rectangle
            drawRect(step, RECT(rc.left, rc.bottom, rc.right, -fHalfHeight));
            calcOutline(nTesselation, RECT(rc.left, rc.bottom, rc.right, -fHalfHeight), olBottom);
        }

    	if (nCorner) 
        	drawCorner(nCorner, nTesselation, rc, cornBottomRight);

        if (rc.top > 0.) {
            // right rectangle
            drawRect(step, RECT(rc.right, rc.top, fHalfWidth, rc.bottom));
            calcOutline(nTesselation, RECT(rc.right, rc.top, fHalfWidth, rc.bottom), olRight);
        }

    	if (nCorner) 
        	drawCorner(nCorner, nTesselation, rc, cornTopRight);

    }
	else
	{
        rc = RECT(-fHalfWidth, fHalfHeight, fHalfWidth, -fHalfHeight);
        calcOutline(nTesselation, rc, olTop);
        calcOutline(nTesselation, rc, olLeft);
        calcOutline(nTesselation, rc, olBottom);
        calcOutline(nTesselation, rc, olRight);
    }			

	drawOutline();

    End();  // finalize ...

    return true;
}

int CRectangle::drawRect(int step, const RECT& rc)
{
    if (step < 1) step = 1;

    // allocate memory for points ...
    if (!allocateVertices((step+1)*(step+1)))
        return false;

    float fx = (rc.right-rc.left)/step;
    float fy = (rc.top-rc.bottom)/step;
    int x, y, i;
    i = 0;
    // calculte the points ...
    for(y=0; y<=step; y++)
        for(x=0; x<=step; x++) {
            m_pVertices[i].x = (fx*x)+rc.left;
            m_pVertices[i].y = (fy*y)+rc.bottom;
            i++;
        }

    _drawTriangleStrip(m_pVertices, step, step);
    return true;
}

int CRectangle::drawCorner(int corners, int nTesselation, const RECT& rc, Corner where)
{
    float angle, start_angle, r;
    if (!allocateVertices(1 + (corners + 1) * nTesselation + (nTesselation>1?corners+1:0)))
        return false;

    // which section, do initialization ...
    switch(where) {
    case cornTopRight:
        m_pVertices[0].x = rc.right;
        m_pVertices[0].y = rc.top;
        start_angle = 0.;
        r = m_fHeight/2. - rc.top;
        break;
    case cornTopLeft:
        m_pVertices[0].x = rc.left;
        m_pVertices[0].y = rc.top;
        start_angle = M_PI / 2.;
        r = m_fHeight/2. - rc.top;
        break;
    case cornBottomLeft:
        m_pVertices[0].x = rc.left;
        m_pVertices[0].y = rc.bottom;
        start_angle = M_PI;
        r = rc.bottom + m_fHeight/2.;
        break;
    case cornBottomRight:
        m_pVertices[0].x = rc.right;
        m_pVertices[0].y = rc.bottom;
        start_angle = M_PI + M_PI / 2.;
        r = rc.bottom + m_fHeight/2.;
        break;
    }

    int i, npoints;

    // make points...
    // (starting index is 1, because position 0 is the center!)
    for(npoints=1; npoints<=corners+1; npoints++) {
        angle = M_PI*float(npoints-1)/float(corners)/2.+start_angle;
        m_pVertices[npoints].x = fcos(angle) * r / float(nTesselation) + m_pVertices[0].x;
        m_pVertices[npoints].y = fsin(angle) * r / float(nTesselation) + m_pVertices[0].y;
    }

    // ...more points if tesselation is on.
    if (nTesselation > 1) {
        float *prad = new float [nTesselation];
        for (i = 0; i < nTesselation; i ++)
            prad[i] = r * float(i + 1) / float(nTesselation);

        // make points...
        // (starting index is 1, because position 0 is the center!)
        for (i=1; i<=corners+1; i++) {
            angle = M_PI*float(i-1)/float(corners)/2.+start_angle;
            for (int j=0; j<nTesselation; j++) {
                register int index = npoints + (corners+1) * (nTesselation-j-1) + i-1;
                m_pVertices[index].x = fcos(angle) * prad[j] + m_pVertices[0].x;
                m_pVertices[index].y = fsin(angle) * prad[j] + m_pVertices[0].y;
            }
        }
        npoints += (corners+1)*nTesselation;
        delete prad;
    }

    // build a triangle fan
    evNewMesh(EV_TRIANGLE_FAN);

    if (m_iUseVertexColors == 0) {
        // the center first
        for (i = 0; i < corners+2; i++) {
            evTexCoord(normX(m_pVertices[i].x), normY(m_pVertices[i].y));
            evVertex(m_pVertices[i].x, m_pVertices[i].y, 0.0);
        }
    } else {
        for (i = 0; i < corners+2; i++) {
            evColor(pointColor(m_pVertices[i].x, m_pVertices[i].y));
            evTexCoord(normX(m_pVertices[i].x), normY(m_pVertices[i].y));
            evVertex(m_pVertices[i].x, m_pVertices[i].y, 0.0);
        }
    }

    if (nTesselation > 1) // draw outer part for each corner ...
	{
        _drawTriangleStrip(m_pVertices+corners+2, nTesselation-1, corners);

    	for (i=corners+2; i<2*corners+2; i++)
        	addToOutline(m_pVertices[i], where);
	}
	else
	{
    	// add outline points for corner ...
    	for (i=1; i<corners+1; i++)
        	addToOutline(m_pVertices[i], where);
	}	
    return true;
}

void CRectangle::addToOutline(const POINT& pt, Corner where)
{
    // TODO: add point 'pt' to outline...
    m_oVertices[cur_oV].x = pt.x;
    m_oVertices[cur_oV].y = pt.y;
	cur_oV++;
}

void CRectangle::calcOutline(int step, const RECT& rc, Corner where)
{
    if (step < 1) step = 1;

    int i;
    float f, fixed;

    switch (where) {
    	case olBottom:
        	fixed = where==olTop ? rc.top : rc.bottom;
        	f = (rc.right-rc.left)/step;
        	for (i=0; i<step; i++)
            	addToOutline(POINT(f * i + rc.left, fixed), where);
        	break;
    	case olTop:
        	fixed = where==olTop ? rc.top : rc.bottom;
        	f = (rc.right-rc.left)/step;
        	for (i=step; i>0; i--)
            	addToOutline(POINT(f * i + rc.left, fixed), where);
        	break;
    	case olRight:
        	f = (rc.top-rc.bottom)/step;
        	fixed = where==olLeft ? rc.left : rc.right;
        	for (i=0; i<step; i++)
            	addToOutline(POINT(fixed, f * i + rc.bottom), where);
        	break;
    	case olLeft:
        	f = (rc.top-rc.bottom)/step;
        	fixed = where==olLeft ? rc.left : rc.right;
        	for (i=step; i>0; i--)
            	addToOutline(POINT(fixed, f * i + rc.bottom), where);
        	break;
    }
}

void CRectangle::drawOutline()
{
    // build the outline
    evNewOutline();

    // set object normal
    evNormal(0., 0., 1.);

	for (int i=0; i<cur_oV; i++)
	{
    	if (m_iUseVertexColors == 0) 
		{
        	// the center first
            evTexCoord(normX(m_oVertices[i].x), normY(m_oVertices[i].y));
            evVertex(m_oVertices[i].x, m_oVertices[i].y, 0.0);
    	} 
		else 
		{
            evColor(pointColor(m_oVertices[i].x, m_oVertices[i].y));
            evTexCoord(normX(m_oVertices[i].x), normY(m_oVertices[i].y));
            evVertex(m_oVertices[i].x, m_oVertices[i].y, 0.0);
    	}
	}
}

void CRectangle::Start()
{
    evNewGeom("RECTANGLE", EV_TRIANGLE_MESH, false, true, m_iUseVertexColors != 0);
    evNormal(0., 0., 1.);
}

void CRectangle::End()
{
    evEndGeom();
}

int CRectangle::allocateVertices(int nSize)
{
    if (m_pVertices == NULL || m_nVerticesSize < nSize) {
        if(m_pVertices) delete m_pVertices;
        m_pVertices = new POINT[m_nVerticesSize = nSize];
        if(m_pVertices == NULL) {
            m_nVerticesSize = 0;
            return false;
        }
    }
    return m_pVertices != NULL;
}

int CRectangle::allocateOutlineVertices(int nSize)
{
    if (m_oVertices == NULL || m_oVerticesSize < nSize) {
        if(m_oVertices) delete m_oVertices;
        m_oVertices = new POINT[m_oVerticesSize = nSize];
        if(m_oVertices == NULL) {
            m_oVerticesSize = 0;
            return false;
        }
    }
    return m_oVertices != NULL;
}

void CRectangle::_drawTriangleStrip(POINT* point, int nLines, int nCols) const
{
   if (m_iUseVertexColors == 0) {
        for(int y=0; y<nLines; y++) {
            evNewMesh(EV_TRIANGLE_STRIP);
            register int base = y * (nCols + 1);
            for(int x=nCols; x>=0; x--) {
                evTexCoord(normX(point[base + x].x), normY(point[base + x].y));
                evVertex(point[base + x].x, point[base + x].y, 0.);
                evTexCoord(normX(point[base + x + nCols + 1].x), normY(point[base + x + nCols + 1].y));
                evVertex(point[base + x + nCols + 1].x, point[base + x + nCols + 1].y, 0.);
            }
        }
    } else {
        for(int y=0; y<nLines; y++) {
            evNewMesh(EV_TRIANGLE_STRIP);
            register int base = y * (nCols + 1);
            for(int x=nCols; x>=0; x--) {
                evColor(pointColor(point[base + x].x, point[base + x].y));
                evTexCoord(normX(point[base + x].x), normY(point[base + x].y));
                evVertex(point[base + x].x, point[base + x].y, 0.);
                evColor(pointColor(point[base + x + nCols + 1].x, point[base + x + nCols + 1].y));
                evTexCoord(normX(point[base + x + nCols + 1].x), normY(point[base + x + nCols + 1].y));
                evVertex(point[base + x + nCols + 1].x, point[base + x + nCols + 1].y, 0.);
            }
        }
    }
}

unsigned long CRectangle::pointColor(float x, float y) const
{
    // This function returns the color for the point x,y.
    // Colors are interpolated between the specified colors
    // for the corners: 'm_clrUprLeft', 'm_clrLwrLeft', 'm_clrUprRight'
    // and 'm_clrLwrRight'.
    // Valid coordinates are between -50,-50 and +50,+50!

    float fx = normX(x);
    float fy = normY(y);

    // get color between upper left and upper right corner ...
    RGBAColor auxUpr(m_clrUprLeft.Red()+(m_clrUprRight.Red()-m_clrUprLeft.Red())*fx,
                  m_clrUprLeft.Green()+(m_clrUprRight.Green()-m_clrUprLeft.Green())*fx,
                  m_clrUprLeft.Blue()+(m_clrUprRight.Blue()-m_clrUprLeft.Blue())*fx,
                  m_clrUprLeft.Alpha()+(m_clrUprRight.Alpha()-m_clrUprLeft.Alpha())*fx);

    // get color between lower left and lower right corner ...
    RGBAColor auxLwr(m_clrLwrLeft.Red()+(m_clrLwrRight.Red()-m_clrLwrLeft.Red())*fx,
                  m_clrLwrLeft.Green()+(m_clrLwrRight.Green()-m_clrLwrLeft.Green())*fx,
                  m_clrLwrLeft.Blue()+(m_clrLwrRight.Blue()-m_clrLwrLeft.Blue())*fx,
                  m_clrLwrLeft.Alpha()+(m_clrLwrRight.Alpha()-m_clrLwrLeft.Alpha())*fx);

    // get color between upper interpolated color and lower interpolated color ...
    RGBAColor color(auxLwr.Red()+(auxUpr.Red()-auxLwr.Red())*fy,
                  auxLwr.Green()+(auxUpr.Green()-auxLwr.Green())*fy,
                  auxLwr.Blue()+(auxUpr.Blue()-auxLwr.Blue())*fy,
                  auxLwr.Alpha()+(auxUpr.Alpha()-auxLwr.Alpha())*fy);
    return color;
}
