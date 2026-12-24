/*=========================================================================

    This Plugin constructs a cone.
    It behaves correctly when lit by a spotlight.
    
=========================================================================*/


#include <evCommon.h>
#include <evGeom.h>
#include <stdio.h>
#include <math.h>

static char* PLUGIN_NAME = "Cone";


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
} POINT;

typedef struct POINT3D
{
    float x;
    float y;
    float z;
} POINT3D;

////////////////////////////////////////////////////////////////////////////

typedef struct PLUGIN_DATA
{
    int iStep;
    float fHeight;
    float fDiameter;
    int iCorners;
    int bShowBottom;
    int iAlignment;		// alignment: center, top, bottom
    int bRoundCorner;
} PLUGIN_DATA;

#define MIN_TOP_TESS	5	// max. hight of the top

class CCone
{
protected:
    int m_iTesselation;		// tesselation
    int m_iTesselation2;
    int m_iTopStep;
    float m_fHeight;		// height
    float m_fDiameter;		// diameter
    int m_iCorners;		// resolution of corners
    int m_bShowBottom;		// show bottom (true/false)
    int m_bSharpCorner;
    float m_fYOffset;		// y offset (for center, top, bottom alignment)

private:
    POINT3D *m_pVertices;
    POINT3D *m_pNormalVectors;
    POINT *m_pTextCoord;
    POINT3D m_NormalVector;	// default normal vector (for bottom only)
    float *m_pfRad;
    static void *gm_pBuffer;
    static int gm_iBufferSize;

public:
    CCone(PLUGIN_DATA *pData);
    ~CCone();

    static void Init(); /* initialization stuff */

    int PlugInNewGeom(int LOD);

protected:
    int Start();	// start new geom drawing
    void End();		// end new geom drawing
    int allocateTmp();	// allocate memory needed for construction of the cone
    int initPoints();	// initialize vertices
    void SetTess(int iTess);	// set tesselation
    void drawBottom();	// draw the bottom side
    void drawSides();	// draw the sides

    // access vertices (bottom/side)...
    inline POINT3D* BaseVertices() const{ return m_pVertices; }
    inline POINT3D* SideVertices() const{ return m_pVertices + 1 + (m_iCorners + 1) * m_iTesselation2; }

    // normalize vectors ...
    inline float normX(float x) const	{ return (x+m_fDiameter/2.)/m_fDiameter; }
    inline float normZ(float z) const	{ return (z+m_fDiameter/2.)/m_fDiameter; }

    inline float Angle(int iCorner) const
	{
	    float angle = 2*M_PI*float(iCorner)/float(m_iCorners)+M_PI/2.+M_PI;
	    if (angle > 2.*M_PI) angle -= (M_PI + M_PI);
	    return angle;
	}
    inline float AngleNV(int iCorner) const
	{
	    float angle = M_PI*(float(iCorner<<1)-1)/float(m_iCorners)+M_PI/2.+M_PI;
	    if (angle > 2.*M_PI) angle -= (M_PI + M_PI);
	    return angle;
	}
private:
    inline void _drawCircle(POINT3D *point, int corners, bool side = false) const;
    inline void _drawTesselation(POINT3D* point, int nLines, int nCols, bool side = false) const;
    inline int max(int i1, int i2) const    { return i1<i2 ? i2 : i1; }
};

void *CCone::gm_pBuffer = NULL;
int CCone::gm_iBufferSize = 0;


CCone::CCone(PLUGIN_DATA *pData)
{
    m_pVertices = NULL;
    m_pNormalVectors = NULL;
    m_pTextCoord = NULL;
    SetTess(pData->iStep);
    m_fHeight = pData->fHeight;
    m_fDiameter = pData->fDiameter;
    m_iCorners = pData->iCorners;
    m_bShowBottom = pData->bShowBottom;
    m_bSharpCorner = !pData->bRoundCorner;
    switch(pData->iAlignment) {
    default:	// center
	m_fYOffset = 0.;
	break;
    case 1:	// top
	m_fYOffset = m_fHeight / 2.;
	break;
    case 2:	// bottom
	m_fYOffset = m_fHeight / -2.;
	break;
    }
    m_NormalVector.x = m_NormalVector.z = 0.; // for bottom side
    m_NormalVector.y = -1.;
}

CCone::~CCone()
{
}

void CCone::SetTess(int iTess)
{
    m_iTesselation = max(iTess, 1);
    m_iTesselation2 = m_iTesselation + (m_iTesselation < MIN_TOP_TESS);
    m_iTopStep = max(MIN_TOP_TESS, m_iTesselation);
}

void CCone::Init()
{
    evRegisterPlugin(PLUGIN_NAME);
    evRegisterParameterInt  ("Tesselation", "Tesselation", 5, 1, 100);
    evRegisterParameterFloat("height", "Height", 100.0, 0.0, 1000.0);
    evRegisterParameterFloat("diameter", "Diameter", 100.0, 0.0, 1000.0);
    evRegisterParameterInt("corners", "Corners", 30, 3, 100);
    evRegisterParameterBool("show_bottom", "Show Bottom", true);
    const char* alignment[4] = {"Center", "Bottom", "Top", NULL};
    evRegisterParameterRadio("center", "Center", 0, alignment);
    evRegisterParameterBool("smooth",  "Smooth", true);
}
////////////////////////////////////////////////////////////////////////////

PLUGINFUNC void PLUGIN_INIT()
{
    CCone::Init();
}

/*=========================================================================

  PLUGIN_NEW_GEOM

  this function is called if the user wants to create a new object
  of this type.

=========================================================================*/

PLUGINFUNC void PLUGIN_NEW_GEOM(void *dataptr, int LOD)
{
    CCone object((PLUGIN_DATA*)dataptr);
    object.PlugInNewGeom(LOD);
}

// construct a new cone object...

int CCone::PlugInNewGeom(int LOD)
{
    // check for valid object and LOD parameter ...
    if (LOD < 0 || LOD > 5)
	return false;

    const float div[6] = { 1.0, 1.6, 2.0, 2.6, 4.0, 5.3 };
    if (div[LOD] > 1.) {
        if (!m_bSharpCorner) m_iCorners = float(m_iCorners) / div[LOD];
	SetTess(float(m_iTesselation) / div[LOD]);
    }
    if (m_iCorners < 3) m_iCorners = 3;

    // start new geom
    if (Start() == false)
	return false;

    // initialize the points, needed for construction the cone object..
    initPoints();

    // construct the cone object ...
    drawBottom();
    drawSides();

    End();  // finalize ...

    return true;
}

int CCone::initPoints()
{
    POINT3D *pBaseVertices = BaseVertices();
    POINT3D *pSideVertices = SideVertices();

    // center ...
    pBaseVertices[0].x = 0.;
    pBaseVertices[0].z = 0.;
    pBaseVertices[0].y = m_fHeight / -2. + m_fYOffset;

    pSideVertices[0].x = 0.;
    pSideVertices[0].y = pBaseVertices[0].y + m_fHeight;
    pSideVertices[0].z = 0.;

    m_pNormalVectors[0].x = 0.;
    m_pNormalVectors[0].y = 1.;
    m_pNormalVectors[0].z = 0.;

    // calculate some frequently used values...
    int i;
    float r = m_fDiameter/2.;
    float alpha = fatan(r/m_fHeight) * 2. / M_PI;   // y normal vector (cone side)
    m_pfRad[0] = r / float(m_iTopStep);
    for (i = 1; i < m_iTesselation+1; i++) // calculate the diameter of each tesselated section
	m_pfRad[i] = r * float(i) / float(m_iTesselation);

    int ioff = m_iTesselation == m_iTesselation2; // special offset, for minimal top tesselation
    float fTesselationHeight = m_fHeight / float(m_iTesselation);

    // make points...
    for(i = 0; i < m_iCorners + 1; i ++) {

	register int index = i+1;

	float angle = Angle(i);
	float fcos_angle = fcos(angle);
	float fsin_angle = fsin(angle);
	float fsin_angleNV, fcos_angleNV;

	if (m_bSharpCorner) {
	    // if the cone is not drawn with smooth corners,
	    // we need to calculate one normal vector for
	    // each segment (this vector is in the middle between
	    // its corners).
	    float angleNV = AngleNV(i);
	    fcos_angleNV = fcos(angleNV);
	    fsin_angleNV = fsin(angleNV);
	} else {
	    // otherwise, we need one normal vector for each corner
	    // (in this case, each segment gets two normal vectors)
	    fcos_angleNV = fcos_angle;
	    fsin_angleNV = fsin_angle;
	}

	// calculate normal vector for sides ...
	// (if the height is zero, the normal vector is exactly x,y,z: 0,1,0)
	m_pNormalVectors[index].x = m_fHeight>0. ? fcos_angleNV : 0.;
	m_pNormalVectors[index].y = m_fHeight>0. ? alpha : 1.;
	m_pNormalVectors[index].z = m_fHeight>0. ? fsin_angleNV : 0.;

	// set texture coordinates
	m_pTextCoord[i].x = 1. - float(i) / float(m_iCorners);
	m_pTextCoord[i].y = 1. / float(m_iTopStep);

	// set coordinate point (bottom and sides)
	pSideVertices[index].x = pBaseVertices[index].x = fcos_angle * m_pfRad[0];
	pSideVertices[index].z = pBaseVertices[index].z = fsin_angle * m_pfRad[0];
	pBaseVertices[index].y = pBaseVertices[0].y;
	pSideVertices[index].y = pSideVertices[0].y - m_fHeight / float(m_iTopStep);

	// make points (for tesselation)...
	for (int j = 1; j < m_iTesselation2; j ++) {
	    register int iTess = j+ioff;
	    index = 1 + (m_iCorners + 1) * j + i;
	    pSideVertices[index].x = pBaseVertices[index].x = fcos_angle * m_pfRad[iTess];
	    pSideVertices[index].z = pBaseVertices[index].z = fsin_angle * m_pfRad[iTess];
	    pBaseVertices[index].y = pBaseVertices[0].y; // bottom always on base
	    pSideVertices[index].y = pSideVertices[0].y - fTesselationHeight * iTess;
	}
    }
    return 0;
}

// draw the bottom of the cone...
void CCone::drawBottom()
{
    // bottom...
    if (m_bShowBottom == true) {
	_drawCircle(BaseVertices(), m_iCorners);
	if (m_iTesselation2 > 1) // draw tesselated part of the bottom ...
	    _drawTesselation(BaseVertices()+1, m_iTesselation2-1, m_iCorners);
    }
}

// draw the sides of the cone...
void CCone::drawSides()
{
    POINT3D *pPoints = SideVertices();
    _drawCircle(pPoints, m_iCorners, true);
    if (m_iTesselation2 > 1) // draw tesselated part of the bottom ...
	_drawTesselation(pPoints+1, m_iTesselation2-1, m_iCorners, true);
}

// start the new geom. object...
int CCone::Start()
{
    if (allocateTmp() == false)
	return false;
    evNewGeom(PLUGIN_NAME, EV_TRIANGLE_MESH, true, true, false);
    return true;
}


void CCone::End()
{
    evEndGeom();
}

// allocate memory needed for constrution the cone...
int CCone::allocateTmp()
{
    int iNeededSize = (4 + (m_iCorners+1) * (m_iTesselation2 << 1) + m_iCorners) * sizeof(POINT3D) +
		      (m_iCorners + 1) * sizeof(POINT) +
		      sizeof(float) * (m_iTesselation + 1);

    if (iNeededSize > gm_iBufferSize || gm_pBuffer == NULL) {
	gm_pBuffer = new char [gm_iBufferSize = iNeededSize];
	if (gm_pBuffer == NULL)
	    return false;
    }

    m_pVertices = (POINT3D*)gm_pBuffer;
    m_pNormalVectors = m_pVertices + (2 + (m_iCorners+1) * (m_iTesselation2 << 1));
    m_pTextCoord = (POINT*)(m_pNormalVectors + m_iCorners + 2);
    m_pfRad = (float*)(m_pTextCoord + m_iCorners + 1);
    return true;
}

// draw a circular object;
// POINT3D *point ... points to the circle points, where point[0] specifies
//		      the center of the circle.
// int corners    ... specifies the number of corners
// int side       ... true  = drawing the peak of the cone
//		      false = drawing the bottom of the cone

void CCone::_drawCircle(POINT3D *point, int corners, bool side) const
{
    // build a triangle fan
    evNewMesh(EV_TRIANGLE_STRIP);

    // the center first
    // (point is an array of POINT3D points; the starting point
    // specifies the center of the circle)

    int step = side ? -1 : 1;
    int end = side ? 0 : corners+2;
    int start = side ? corners+1 : 1;
    const POINT3D *pNV;
    POINT texcoord[3];
    texcoord[0].x = normX(point[0].x);
    texcoord[0].y = normZ(point[0].z);
    for (int i = start; i != end; i+=step) {
	register int index = i>corners?i-corners:i;
	if (side) {
	    texcoord[0].y = 1.;
	    texcoord[1].y = 1. - m_pTextCoord[i-1].y;
	    pNV = m_pNormalVectors + index;
	    if (m_bSharpCorner) {
		if (i != start)
		    evNewMesh(EV_TRIANGLE_STRIP);
		texcoord[0].x = .5;
		texcoord[1].x = 0.;
	    } else {
		texcoord[0].x = texcoord[1].x = m_pTextCoord[i-1].x;
	    }
	} else {
	    // bottom
	    pNV = &m_NormalVector;
	    texcoord[1].x = normX(point[i].x);
	    texcoord[1].y = normZ(point[i].z);
	}
	evNormal(pNV->x, pNV->y, pNV->z);
	evTexCoord(texcoord[0].x, texcoord[0].y);
	evVertex(point[0].x, point[0].y, point[0].z);
	evTexCoord(texcoord[1].x, texcoord[1].y);
	evVertex(point[index].x, point[index].y, point[index].z);

	// to make sharp corners, each section must be
	// drawn with separatly, with one normal-vector
	if (side && m_bSharpCorner) {
	    index = index+step<1 ? index+step+corners : index+step;
	    texcoord[1].x = 1.;
	    evTexCoord(texcoord[1].x, texcoord[1].y);
	    evVertex(point[index].x, point[index].y, point[index].z);

	    if (i+step==end-step) return;
	}
    }
}

// draw the tesselated parts of the cone
// POINT3D *point ... holds the points for the object to be drawn.
//		      "point" constists of nLines * (nCols+1) 3d coordinate
//		      points.
// int nLines	  ... specifies the number of lines for the object
// int nCols	  ... specifies the number of columns for the object
// bool side      ... true  = drawing the side of the cone
//		      false = drawing the bottom of the cone

void CCone::_drawTesselation(POINT3D* point, int nLines, int nCols, bool side) const
{
    int step = side ? -1 : 1;
    int end = side ? -1 : nCols+1;
    int start = side ? nCols : 0;
    const POINT3D *pNV;
    POINT texcoord[2];
    float fTX = 1. / float(m_iTesselation);
    float fTXYOffset = (m_iTesselation==m_iTesselation2 ? m_pTextCoord[0].y : 0.);
    float fyTX;

    for(int y=0; y<nLines; y++) {
	evNewMesh(EV_TRIANGLE_STRIP);
	for(int x=start; x!=end; x+=step) {
	    register int base = y * (nCols + 1);

	    // set normal vector ...
	    if (side) {
		pNV = m_pNormalVectors + x + 1;
		fyTX = y*fTX+fTXYOffset;
		texcoord[0].y = 1.-(y?fyTX:m_pTextCoord[0].y);
		texcoord[1].y = 1.-(fyTX+fTX);
		if (m_bSharpCorner) {
		    if (x+step == end)
			break;
		    if (x != start)
			evNewMesh(EV_TRIANGLE_STRIP);

		    texcoord[0].x = texcoord[1].x = 0.;
		} else {
		    texcoord[0].x = m_pTextCoord[x].x;
		    texcoord[1].x = texcoord[0].x;
		}
	    } else {
		// bottom
		pNV = &m_NormalVector;
		texcoord[0].x = normX(point[base + x].x);
		texcoord[0].y = normZ(point[base + x].z);
		texcoord[1].x = normX(point[base + x + nCols + 1].x);
		texcoord[1].y = normZ(point[base + x + nCols + 1].z);
	    }

	    evNormal(pNV->x, pNV->y, pNV->z);
	    evTexCoord(texcoord[0].x, texcoord[0].y);
	    evVertex(point[base + x].x, point[base + x].y, point[base + x].z);
	    evTexCoord(texcoord[1].x, texcoord[1].y);
	    evVertex(point[base + x + nCols + 1].x, point[base + x + nCols + 1].y, point[base + x + nCols + 1].z);

	    // to make sharp corners, each section must be
	    // drawn separatly, with one normal-vector per segment!
	    if (side && m_bSharpCorner) {
		register int index = x+step==end ? start : x+step;
		texcoord[0].x = texcoord[1].x = 1.;
		texcoord[0].y = 1.-(y?fyTX:m_pTextCoord[0].y);
		texcoord[1].y = 1.-(fyTX+fTX);

		evTexCoord(texcoord[0].x, texcoord[0].y);
		evVertex(point[base + index].x, point[base + index].y, point[base + index].z);
		evTexCoord(texcoord[1].x, texcoord[1].y);
		evVertex(point[base + index + nCols + 1].x, point[base + index + nCols + 1].y, point[base + index + nCols + 1].z);
	    }
	}
    }
}
