/*=========================================================================

    This Plugin constructs a spring.
    It behaves correctly when lit by a spotlight.
    
=========================================================================*/


#include <evCommon.h>
#include <evGeom.h>
#include <stdio.h>
#include <math.h>
#include <Misc.h>
#include <evMath.h>

static char* PLUGIN_NAME = "Spring";


/*=========================================================================

  PLUGIN_INIT

  initializing function for the plugin called during everest 
  system startup. It must register the PLUGIN to everest
  (name, parameters, etc.)

  Use it also for global 
  initializations to be done only once (e.g. vertex calculation
  for a circle with a fixed number of vertices etc.)

=========================================================================*/


////////////////////////////////////////////////////////////////////////////


typedef struct PLUGIN_DATA
{
    int nTesselation;
    int nCorners;
    float fTurns;
    float fGradient;
    float fDiameterTorus;
    float fDiameterCrossSect;
    int bShowBottom;
    int bShowTop;
    int iAlignment;
} PLUGIN_DATA;

class CSpring
{
private:
    int m_iSteps;
    int m_nCorners;
    int m_nTesselation;
    float m_fTurns;
    float m_fGradient;
    float m_fRadiusCrossSect;
    float m_fRadiusTorus;
    float m_fYOffset;
    bool m_bShowBottom;
    bool m_bShowTop;
    evVertex3D *m_center;// center bottom/top circle
    evVertex3D *m_topNV; // normal of bottom/top
    evVertex3D *m_evVertex2D; // array of vertices
    evVertex3D *m_norm;  // array of normals
    evVertex2D   *m_texcoord; // array of texture coordinates associated with each vertex
    evVertex2D   *m_txtcoordCircle;

    static void *gm_pBuffer;
    static int	 gm_iBufferSize;

    enum { alignCenter, alignBottom, alignTop };

public:
    CSpring(PLUGIN_DATA *pData, int LOD);
    ~CSpring();

    static void Init(); /* initialization stuff */

    int PlugInNewGeom();

protected:
    int Start();	// start new geom drawing
    void End();		// end new geom drawing
    int allocateTmp();	// allocate memory needed for construction of the cone
    int initevVertex2Ds();	// initialize vertices
    void drawObject() const;	// construct the object
    void _drawOutline() const;	// draw spring sides
    void _drawCircle(bool bTop = false) const;	// draw bottom/top
};


void *CSpring::gm_pBuffer = NULL;
int CSpring::gm_iBufferSize = 0;


CSpring::CSpring(PLUGIN_DATA *pData, int LOD)
{
    m_evVertex2D = NULL;
    m_norm = NULL;
    m_texcoord = NULL;
    m_txtcoordCircle = NULL;
    m_center = NULL;
    m_topNV = NULL;
// initialization of member variables go here (copy PLUGIN_DATA)!
    m_nCorners = pData->nCorners;
    m_nTesselation = pData->nTesselation;
    m_fTurns = pData->fTurns;
    m_fGradient = pData->fGradient;
    m_fRadiusCrossSect = pData->fDiameterCrossSect / 2.;
    m_fRadiusTorus = pData->fDiameterTorus / 2.;
    m_bShowBottom = pData->bShowBottom;
    m_bShowTop = pData->bShowTop;
    if (m_fGradient == 0. && m_fTurns == 1.)
	m_bShowBottom = m_bShowTop = false; // no bottom/top if simple torus!

    // check for valid object and LOD parameter ...
    if (LOD < 0 || LOD > 5)
	LOD = 0;

    if (LOD) {
    // reduse tesselation/corners...
	const float div[6] = { 1.0, 1.6, 2.0, 2.6, 4.0, 5.3 };
    	m_nTesselation /= div[LOD];
	m_nCorners /= div[LOD];
    }
    if (m_nTesselation < 3) m_nTesselation = 3;
    if (m_nCorners < 3) m_nCorners = 3;
    // calculated needed steps...
    m_iSteps = fceil(float(m_nCorners) * m_fTurns);
    switch (pData->iAlignment) {
    default:
    case alignBottom:
	m_fYOffset = 0.;
	break;
    case alignTop:
	m_fYOffset = -m_fTurns * m_fGradient;
	break;
    case alignCenter:
	m_fYOffset = -m_fTurns * m_fGradient / 2.;
	break;
    }
}

CSpring::~CSpring()
{
    // Don't need to free any memory here!
    // All memory we've used here was allocated globaly!
}


void CSpring::Init()
{
    evRegisterPlugin(PLUGIN_NAME);

// register plugin data ...
    evRegisterParameterInt  ("Tesselation",   "Tesselation",  	20, 3, 200);
    evRegisterParameterInt  ("Corners",	      "Corners",	70, 3, 200);
    evRegisterParameterFloat("Turns",	      "Turns",	    	3., 0., 100.);
    evRegisterParameterFloat("Gradient",      "Gradient",	30., -1000., 1000.);
    evRegisterParameterFloat("DiameterTorus", "Diameter torus",	100., 0., 1000.);
    evRegisterParameterFloat("DiameterCross", "Diameter cross section", 20., 0., 1000.);
    evRegisterParameterBool ("Bottom",	      "Show Bottom",  	true);
    evRegisterParameterBool ("Top",	      "Show Top",	true);
    const char* alignment[] = {"Center", "Bottom", "Top", NULL};
    evRegisterParameterRadio("center", "Center", 1, alignment);
}

////////////////////////////////////////////////////////////////////////////

PLUGINFUNC void PLUGIN_INIT()
{
    CSpring::Init();
}

/*=========================================================================

  PLUGIN_NEW_GEOM

  this function is called if the user wants to create a new object
  of this type.

=========================================================================*/

PLUGINFUNC void PLUGIN_NEW_GEOM(void *dataptr, int LOD)
{
    CSpring object((PLUGIN_DATA*)dataptr, LOD);
    object.PlugInNewGeom();
}

// construct a new cone object...

int CSpring::PlugInNewGeom()
{
    // start new geom
    if (Start() == false)
	return false;

    // initialize the evVertex2Ds, needed for construction the cone object..
    initevVertex2Ds();

    // construct the cone object ...
    drawObject();

    End();  // finalize ...

    return true;
}

int CSpring::initevVertex2Ds()
{
// initializeing the evVertex2Ds for the object ...
    const float twoPi = 2. * M_PI;
    const float fAlpha = (atan2(m_fGradient, m_fRadiusTorus*M_PI) / M_PI * 2.) * m_fRadiusCrossSect / m_fRadiusTorus;
    const float fHeightStep = m_fGradient / float(m_nCorners);
    const int iSteps = m_nCorners * m_fTurns;
    const float fLastStep = float(m_nCorners)*m_fTurns-float(iSteps);

    // factor for texture coordinate per step in X/Y
    const float fXtex = 1. / float(m_nTesselation);
    const float fYtex = 1. / (float(m_nCorners) * m_fTurns);

    int i;

    // go around cross section
    for (i = 0; i < m_nTesselation; i++) {
	register int base = i * (m_iSteps+1);
	register int baseTX = i * (m_iSteps+2);

	// X texture coordinate ...
	m_texcoord[baseTX].x = fXtex * float(i);

	// go around top view
	const float f2Pi_i_corners = (twoPi * float(i+m_nTesselation/2)) / float(m_nTesselation);
	float fsinCrossSect;

	if (m_bShowTop || m_bShowBottom) { // calculate texture coordinate for bottom/top circle...
	    m_txtcoordCircle[i].x = (1.+fsin(f2Pi_i_corners)) / 2.;
	    m_txtcoordCircle[i].y = (1.+fcos(f2Pi_i_corners)) / 2.;
	}

	int j;
	float fYBase, fXY;

	for (j = 0; j <= iSteps; j++) {
	    register int index = base + j;
	    register int indexPrev = index - m_nCorners;

	    m_texcoord[baseTX + j].x = m_texcoord[baseTX].x;
	    m_texcoord[baseTX + j].y = fYtex * float(j);

	    if (j >= m_nCorners) {
		// use values from previous loop!
		m_evVertex2D[index].x = m_evVertex2D[indexPrev].x;
		m_evVertex2D[index].z = m_evVertex2D[indexPrev].z;
		m_evVertex2D[index].y = m_evVertex2D[indexPrev].y + m_fGradient;
		m_norm[index].x = m_norm[indexPrev].x;
		m_norm[index].y = m_norm[indexPrev].y;
		m_norm[index].z = m_norm[indexPrev].z;
	    } else {
		// need to calculate ...
		fYBase = fHeightStep * float(j) + m_fYOffset;

		if (j == 0) { // need to be set only once ...
		    fXY = m_fRadiusTorus + m_fRadiusCrossSect*fcos(f2Pi_i_corners);
		    fsinCrossSect = fsin(f2Pi_i_corners);
		}

		const float f = twoPi*float(j%m_nCorners)/float(m_nCorners);
		const float fdev = f - fAlpha*fsinCrossSect;

		m_evVertex2D[index].x = fXY * fcos(fdev);
		m_evVertex2D[index].z = fXY * fsin(fdev);
		m_evVertex2D[index].y = (j ? m_evVertex2D[index-1].y + fHeightStep : m_fRadiusCrossSect * fsinCrossSect + fYBase);

		const float nx = m_evVertex2D[index].x - m_fRadiusTorus * fcos(f);
		const float nz = m_evVertex2D[index].z - m_fRadiusTorus * fsin(f);
		const float ny = m_evVertex2D[index].y - fYBase;
		const float n = fsqrt(nx*nx + ny*ny + nz*nz);

		m_norm[index].x = nx/n;
		m_norm[index].y = ny/n;
		m_norm[index].z = nz/n;
	    }
	}

	m_texcoord[baseTX + j].y = 1.;
	m_texcoord[baseTX + j].x = m_texcoord[baseTX].x;

	if (j <= m_iSteps) { // add a partial step to the end ...
	    register int index = base + j;

	    fXY = m_fRadiusTorus + m_fRadiusCrossSect*fcos(f2Pi_i_corners);
	    fsinCrossSect = fsin(f2Pi_i_corners);
	    fYBase = fHeightStep * float(j-1) + fHeightStep * fLastStep + m_fYOffset;
	    const float f = twoPi*float((float((j-1)%m_nCorners)+fLastStep)/float(m_nCorners));
	    const float fdev = f - fAlpha*fsinCrossSect;

	    m_evVertex2D[index].x = fXY * fcos(fdev);
	    m_evVertex2D[index].z = fXY * fsin(fdev);
	    m_evVertex2D[index].y = m_fRadiusCrossSect * fsin(f2Pi_i_corners) + fYBase;

	    const float nx = m_evVertex2D[index].x - m_fRadiusTorus * fcos(f);
	    const float nz = m_evVertex2D[index].z - m_fRadiusTorus * fsin(f);
	    const float ny = m_evVertex2D[index].y - fYBase;

	    const float n = fsqrt(nx*nx + ny*ny + nz*nz);

	    m_norm[index].x = nx/n;
	    m_norm[index].y = ny/n;
	    m_norm[index].z = nz/n;
	}
    }
    for (i=0; i<=m_iSteps+1; i++) {
	m_texcoord[(m_iSteps+2)*m_nTesselation+i].y = m_texcoord[i].y;
	m_texcoord[(m_iSteps+2)*m_nTesselation+i].x = 1.;
    }
    if (m_bShowTop || m_bShowBottom) { // calculate texture coordinate for bottom/top circle...
	m_txtcoordCircle[m_nTesselation].x = m_txtcoordCircle[0].x;
	m_txtcoordCircle[m_nTesselation].y = m_txtcoordCircle[0].y;
    }

    // bottom center
    if (m_bShowBottom) {
	m_center[0].x = m_fRadiusTorus;
	m_center[0].y = m_fYOffset;
	m_center[0].z = 0.;

	// calculate normals...
	const float nx = m_evVertex2D[0].x - m_evVertex2D[1].x;
	const float ny = m_evVertex2D[0].y - m_evVertex2D[1].y;
	const float nz = m_evVertex2D[0].z - m_evVertex2D[1].z;
	const float n = fsqrt(nx*nx + ny*ny + nz*nz);
	m_topNV[0].x = nx/n;
	m_topNV[0].z = nz/n;
	m_topNV[0].y = ny/n;
    }
    // top center
    if (m_bShowTop) {
	// calculate center evVertex2D...
	const float f = twoPi*((float((iSteps)%m_nCorners)+fLastStep)/m_nCorners);
	m_center[1].x = m_fRadiusTorus * fcos(f);
	m_center[1].z = m_fRadiusTorus * fsin(f);
	m_center[1].y = fHeightStep * float(iSteps) + fHeightStep * fLastStep + m_fYOffset;

	// calculate normals...
        i = (m_nTesselation * (m_iSteps+1)) + iSteps;
	const float nx = m_evVertex2D[i-1].x - m_evVertex2D[i].x;
	const float ny = m_evVertex2D[i-1].y - m_evVertex2D[i].y;
	const float nz = m_evVertex2D[i-1].z - m_evVertex2D[i].z;
	const float n = fsqrt(nx*nx + ny*ny + nz*nz);
	m_topNV[1].x = nx/n;
	m_topNV[1].z = nz/n;
	m_topNV[1].y = ny/n;
    }
    return 0;
}

// draw the bottom of the cone...

void CSpring::drawObject() const
{
    if (m_bShowBottom)
	_drawCircle(false);	// bottom

    _drawOutline();	// sides

    if (m_bShowTop)
	_drawCircle(true);	// top
}

void CSpring::_drawCircle(bool bTop) const
{
    // build a triangle fan
    evNewMesh(EV_TRIANGLE_FAN);

    // the center first
    evNormal(m_topNV[bTop].x, m_topNV[bTop].y, m_topNV[bTop].z);
    evTexCoord(.5, .5);
    evVertex(m_center[bTop].x, m_center[bTop].y, m_center[bTop].z);

    for (int i=m_nTesselation; i>=0; i--) {
	register int index = bTop ? (m_iSteps+1) * ((m_nTesselation-i)%m_nTesselation) + m_iSteps : (m_iSteps+1) * (i%m_nTesselation);
	evTexCoord(m_txtcoordCircle[i].x, m_txtcoordCircle[i].y);
        evVertex(m_evVertex2D[index].x, m_evVertex2D[index].y, m_evVertex2D[index].z);
    }
}

void CSpring::_drawOutline() const
{
// drawing (constructing) the object ...
    int iSteps = m_iSteps+1;

    for (int i = 0; i < m_nTesselation; i++) {
	evNewMesh(EV_TRIANGLE_STRIP);
	register int index;
	register int indexTX;
	for (int j = iSteps-1; j >= 0; j--) {

	    index = ((i+1)%m_nTesselation) * iSteps + j;
	    indexTX = (i+1) * (iSteps+1) + j;
    	    evNormal(m_norm[index].x, m_norm[index].y, m_norm[index].z);
	    evTexCoord(m_texcoord[indexTX].x, m_texcoord[indexTX].y);
	    evVertex(m_evVertex2D[index].x, m_evVertex2D[index].y, m_evVertex2D[index].z);

	    index = i * iSteps + j;
	    indexTX -= (iSteps+1);
	    evNormal(m_norm[index].x, m_norm[index].y, m_norm[index].z);
	    evTexCoord(m_texcoord[indexTX].x, m_texcoord[indexTX].y);
	    evVertex(m_evVertex2D[index].x, m_evVertex2D[index].y, m_evVertex2D[index].z);
	}
    }
}


// start the new geom. object...
int CSpring::Start()
{
    if (allocateTmp() == false)
	return false;

    // prepare for a new geom object.
    // drawn as triangle mesh;
    // each evVertex2D has its own normal and texture coordinate!

    evNewGeom(PLUGIN_NAME, EV_TRIANGLE_MESH, true, true, false);
    return true;
}

void CSpring::End()
{
    evEndGeom();
}

// allocate memory needed for constrution of the object...
int CSpring::allocateTmp()
{
    int iNeededSize =	(4 + ((1 + m_iSteps) * m_nTesselation) << 1) * sizeof(evVertex3D) +
    			(m_nTesselation+1) * (m_iSteps+3) * sizeof(evVertex2D);

    if (iNeededSize > gm_iBufferSize || gm_pBuffer == NULL) {
	// need to (re-)allocate buffer...
	if (gm_pBuffer) delete gm_pBuffer;
	gm_pBuffer = new char [gm_iBufferSize = iNeededSize];
	if (gm_pBuffer == NULL)
	    return false;
    }
    m_center = (evVertex3D*)gm_pBuffer;			    // bottom/top center
    m_topNV = m_center + 2;
    m_evVertex2D = m_topNV + 2;				    // vertices
    m_norm = m_evVertex2D + (m_nTesselation * (m_iSteps+1));	    // normal vectors
    m_texcoord = (evVertex2D*)(m_norm + (m_nTesselation * (m_iSteps+1)));// texture coordinates
    m_txtcoordCircle = m_texcoord + ((m_nTesselation+1) * (m_iSteps+2));
    return true;
}
