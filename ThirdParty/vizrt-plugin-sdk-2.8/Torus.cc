/*=========================================================================

    This Plugin constructs a torus.
    It behaves correctly when lit by a spotlight.
    
=========================================================================*/


#include <evCommon.h>
#include <evGeom.h>
#include <stdio.h>
#include <math.h>
#include <Misc.h>
#include <evMath.h>

static char* PLUGIN_NAME = "Torus";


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
    float fRadiusTorus;
    float fRadiusCrossSect;
} PLUGIN_DATA;

class CTorus
{
private:
    int m_nCorners;
    int m_nTesselation;
    float m_fRadiusCrossSect;
    float m_fRadiusTorus;
    evVertex3D *m_evVertex2D; // array of vertices
    evVertex3D *m_norm;  // array of normals
    evVertex2D   *m_texcoord; // array of texture coordinates associated with each vertex

    static void *gm_pBuffer;
    static int	 gm_iBufferSize;

public:
    CTorus(PLUGIN_DATA *pData);
    ~CTorus();

    static void Init(); /* initialization stuff */

    int PlugInNewGeom(int LOD);

protected:
    int Start();	// start new geom drawing
    void End();		// end new geom drawing
    int allocateTmp();	// allocate memory needed for construction of the cone
    int initevVertex2Ds();	// initialize vertices
    void drawObject();	// construct the object
};

void *CTorus::gm_pBuffer = NULL;
int CTorus::gm_iBufferSize = 0;


CTorus::CTorus(PLUGIN_DATA *pData)
{
    m_evVertex2D = NULL;
    m_norm = NULL;
    m_texcoord = NULL;
// initialization of member variables go here (copy PLUGIN_DATA)!
    m_nCorners = pData->nCorners;
    m_nTesselation = pData->nTesselation;
    m_fRadiusCrossSect = pData->fRadiusCrossSect;
    m_fRadiusTorus = pData->fRadiusTorus;
}

CTorus::~CTorus()
{
// no need to free any data ...
}


void CTorus::Init()
{
    evRegisterPlugin(PLUGIN_NAME);

// register plugin data ...
    evRegisterParameterInt  ("Tesselation", "Tesselation", 20, 3, 200);
    evRegisterParameterInt  ("Corners", "Corners", 80, 3, 200);
    evRegisterParameterFloat("RadiusTorus", "Radius", 100., 0., 1000.);
    evRegisterParameterFloat("RadiusCross", "Radius cross section", 30., 0., 1000.);
}

////////////////////////////////////////////////////////////////////////////

PLUGINFUNC void PLUGIN_INIT()
{
    CTorus::Init();
}

/*=========================================================================

  PLUGIN_NEW_GEOM

  this function is called if the user wants to create a new object
  of this type.

=========================================================================*/

PLUGINFUNC void PLUGIN_NEW_GEOM(void *dataptr, int LOD)
{
    CTorus object((PLUGIN_DATA*)dataptr);
    object.PlugInNewGeom(LOD);
}

// construct a new cone object...

int CTorus::PlugInNewGeom(int LOD)
{
    // check for valid object and LOD parameter ...
    if (LOD < 0 || LOD > 5)
	return false;

    const float div[6] = { 1.0, 1.6, 2.0, 2.6, 4.0, 5.3 };
    if (div[LOD] > 1.) {
    // reduse tesselation/corners...
    	m_nTesselation /= div[LOD];
	m_nCorners /= div[LOD];
    }

    if (m_nTesselation < 3) m_nTesselation = 3;
    if (m_nCorners < 3) m_nCorners = 3;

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

int CTorus::initevVertex2Ds()
{
// initializeing the evVertex2Ds for the object ...
    const float twopi = 2.0 * M_PI;

    // factor for texture coordinate per step in X/Y
    const float fXtex = 1. / float(m_nCorners);
    const float fYtex = 1. / float(m_nTesselation);

    int i;

    // go around cross section
    for (i = 0; i < m_nTesselation; i++) {
	register int base = i * m_nCorners;
	register int baseTX = i * (m_nCorners+1);

	// Y texture coordinate ...
	m_texcoord[baseTX].x = fYtex * float(i);

	// go around top view
	const float f2Pi_i_corners = (twopi * float(i+m_nTesselation/2)) / float(m_nTesselation);
	const float evVertex2D_z = m_fRadiusCrossSect * fsin(f2Pi_i_corners);
	const float fXY = m_fRadiusTorus + m_fRadiusCrossSect * fcos(f2Pi_i_corners);

	for (int j = 0; j < m_nCorners; j++) {
	    register int index = base + j;

	    const float fXj = fcos(twopi*float(j)/m_nCorners);
	    const float fYj = fsin(twopi*float(j)/m_nCorners);

	    m_evVertex2D[index].x = fXY * fXj;
	    m_evVertex2D[index].y = fXY * fYj;
	    m_evVertex2D[index].z = evVertex2D_z;

	    m_texcoord[baseTX + j].y = 1. - fXtex * float(j);
	    m_texcoord[baseTX + j].x = m_texcoord[baseTX].x;

	    const float nx = m_evVertex2D[index].x - m_fRadiusTorus * fXj;
	    const float ny = m_evVertex2D[index].y - m_fRadiusTorus * fYj;
	    const float nz = m_evVertex2D[index].z;

	    const float n = fsqrt(nx*nx + ny*ny + nz*nz);

	    m_norm[index].x = nx/n;
	    m_norm[index].y = ny/n;
	    m_norm[index].z = nz/n;
        }
	m_texcoord[baseTX + m_nCorners].y = 0.;
	m_texcoord[baseTX + m_nCorners].x = m_texcoord[baseTX].x;
    }

    for (i=0; i<=m_nCorners; i++) {
	m_texcoord[(m_nCorners+1)*m_nTesselation+i].y = m_texcoord[i].y;
	m_texcoord[(m_nCorners+1)*m_nTesselation+i].x = 1.;
    }
    return 0;
}

// draw the bottom of the cone...
void CTorus::drawObject()
{
// drawing (constructing) the object ...

    for (int i = 0; i < m_nTesselation; i++) {
	evNewMesh(EV_TRIANGLE_STRIP);
	register int index = ((i+1) % m_nTesselation) * m_nCorners;
	register int indexTX = ((i+1)%(m_nTesselation+1)) * (m_nCorners+1);

	evNormal(m_norm[index].x, m_norm[index].y, m_norm[index].z);
	evTexCoord(m_texcoord[indexTX].x, m_texcoord[indexTX].y);
	evVertex(m_evVertex2D[index].x, m_evVertex2D[index].y, m_evVertex2D[index].z);
	for (int j = 0; j < m_nCorners; j++) {
	    index = i * m_nCorners + j;
	    indexTX = i * (m_nCorners+1) + j;

    	    evNormal(m_norm[index].x, m_norm[index].y, m_norm[index].z);
	    evTexCoord(m_texcoord[indexTX].x, m_texcoord[indexTX].y);
	    evVertex(m_evVertex2D[index].x, m_evVertex2D[index].y, m_evVertex2D[index].z);

	    index = ((i+1)%m_nTesselation) * m_nCorners + ((j+1)%m_nCorners);
	    indexTX = (i+1) * (m_nCorners+1) + j+1;

    	    evNormal(m_norm[index].x, m_norm[index].y, m_norm[index].z);
	    evTexCoord(m_texcoord[indexTX].x, m_texcoord[indexTX].y);
	    evVertex(m_evVertex2D[index].x, m_evVertex2D[index].y, m_evVertex2D[index].z);
	}
	index = i * m_nCorners;
	indexTX = i * (m_nCorners+1) + m_nCorners;
	evNormal(m_norm[index].x, m_norm[index].y, m_norm[index].z);
	evTexCoord(m_texcoord[indexTX].x, 0.);
	evVertex(m_evVertex2D[index].x, m_evVertex2D[index].y, m_evVertex2D[index].z);
    }
}

// start the new geom. object...
int CTorus::Start()
{
    if (allocateTmp() == false)
	return false;

    // prepare for a new geom object.
    // drawn as triangle mesh;
    // each evVertex2D has its own normal and texture coordinate!

    evNewGeom(PLUGIN_NAME, EV_TRIANGLE_MESH, true, true, false);
    return true;
}

void CTorus::End()
{
    evEndGeom();
}

// allocate memory needed for constrution of the object...
int CTorus::allocateTmp()
{
    int iNeededSize = sizeof(evVertex3D) * m_nTesselation * (m_nCorners << 1) +
		      sizeof(evVertex2D) * (m_nTesselation+1) * (m_nCorners+1);

    if (iNeededSize > gm_iBufferSize || gm_pBuffer == NULL) {
	gm_pBuffer = new char [gm_iBufferSize = iNeededSize];
	if (gm_pBuffer == NULL)
	    return false;
    }

    m_evVertex2D = (evVertex3D*)gm_pBuffer;				    // vertices
    m_norm = m_evVertex2D + (m_nTesselation * m_nCorners);		    // normal vectors
    m_texcoord = (evVertex2D*)(m_norm + (m_nTesselation * m_nCorners));  // texture coordinates

    return true;
}
