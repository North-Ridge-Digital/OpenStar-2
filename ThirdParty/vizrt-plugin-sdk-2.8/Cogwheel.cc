/*=========================================================================

    This Plugin constructs a Cogwheel object.
    It behaves correctly when lit by a spotlight.
    
=========================================================================*/


#include <evCommon.h>
#include <evGeom.h>
#include <stdio.h>
#include <math.h>
#include <Misc.h>
#include <evMath.h>

static char* PLUGIN_NAME = "Cogwheel";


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
	float fHeight;
	float fToothHeight;
	float fDiameter;
	float fHole;
	float fBevel;
	int bInnerBevel;
	int bShowTop;
	int bShowBottom;
	int iAlignment;
} PLUGIN_DATA;

#define MIN_TOP_TESS	    5

class CCogwheel
{
protected:
	int m_nTesselation;
	int m_nCircles;
	float m_fHeight;
	float m_fToothHeight;
	float m_fDiameter;
	float m_fHole;
	float m_fBevel;
	int m_nCorners;
	int m_nToothPoints;
	int m_nTeethNV;
	float m_fYOffset;
	float m_fBevelToothPercent;
	bool m_bInnerBevel;
	bool m_bShowTop;
	bool m_bShowBottom;

	evVertex3D *m_point;
	evVertex3D *m_normal;
	evVertex3D *m_pointT;
	evVertex3D *m_normalT;
	evVertex3D *m_HoleNV;
	float   *m_pfRad;

	static void *gm_pBuffer;	    // global used memory for this class!
	static int	 gm_iBufferSize;

	enum {alignCenter, alignBottom, alignTop};

public:
	const float m_twoPi;
	CCogwheel(PLUGIN_DATA *pData, int iOptimize = 0);
	~CCogwheel();

	static void Init(); /* initialization stuff */

	int PlugInNewGeom();

protected:
	int Start();	// start new geom drawing
	void End();		// end new geom drawing
	int allocateTmp();	// allocate memory needed for construction of the cone
	int initPoints();	// initialize vertices
	void drawObject();	// construct the object
	void _drawBottomTop(bool bTop) const;
	void _drawSides() const;
	inline void _drawTooth(int iTooth) const;

	inline float Angle(int iCorner, bool bAdd) const
		{ return m_twoPi*(bAdd ? float(iCorner)+m_fBevelToothPercent:float(iCorner)-m_fBevelToothPercent)/float(m_nCorners); }

	inline float Angle(int iCorner) const
		{ return m_twoPi*float(iCorner)/float(m_nCorners); }

	inline float AngleT(int iCorner) const
		{ return m_twoPi*float( (iCorner<m_nCorners?(iCorner<<1)+1:1) )/float(m_nCorners<<1); }

	// normalize vectors ...
	inline float normX(float x) const	{ return (x+m_fDiameter/2.)/m_fDiameter; }
	inline float normZ(float z) const	{ return (z+m_fDiameter/2.)/m_fDiameter; }

private:
	inline int max(int i1, int i2) const    { return i1<i2 ? i2 : i1; }
};

void *CCogwheel::gm_pBuffer = NULL;
int CCogwheel::gm_iBufferSize = 0;


CCogwheel::CCogwheel(PLUGIN_DATA *pData, int iOptimize)
	: m_twoPi(M_PI * 2.)
{
	m_point = NULL;
	m_pointT = NULL;
	m_normalT = NULL;
	m_normal = NULL;
	m_HoleNV = NULL;

	m_nTesselation = pData->nTesselation;
	if (iOptimize > 0 && iOptimize < 6) {
		const float div[6] = { 1.0, 1.6, 2.0, 2.6, 4.0, 5.3 };
		m_nTesselation /= div[iOptimize];
	}
	if (m_nTesselation < 1) m_nTesselation = 1;
		m_nCorners = pData->nCorners << 1;
	m_fHeight = pData->fHeight;
	m_fToothHeight = pData->fToothHeight;
	m_fDiameter = pData->fDiameter;
	if (m_fHole = pData->fHole)
		m_nTesselation ++; // need one extra circle for hole!

	m_fBevel = pData->fBevel;
	m_bInnerBevel = pData->bInnerBevel;
	m_bShowTop = pData->bShowTop;
	m_bShowBottom = pData->bShowBottom;

	float angle1 = Angle(0);
	float angle2 = Angle(1);
	float x = fcos(angle1) * (m_fDiameter/2.-m_fToothHeight) - fcos(angle2) * (m_fDiameter/2.-m_fToothHeight);
	float y = fsin(angle1) * (m_fDiameter/2.-m_fToothHeight) - fsin(angle2) * (m_fDiameter/2.-m_fToothHeight);
	float fToothWidth = fsqrt(x*x + y*y);
	if (fToothWidth < m_fBevel) // bevel can not be higher than Tooth with!
		m_fBevel = fToothWidth;

	if (m_fBevel/2. > m_fToothHeight) // bevel can not be higher than Tooth hight!
		m_fBevel = m_fToothHeight*2.;

	if (m_fBevel > m_fHeight)	// bevel can not be higher than cogwheel height!
		m_fHeight = m_fBevel;

	m_fBevelToothPercent = (m_fBevel/2.) / fToothWidth;


	float fAllBevel = m_fBevel + (m_bInnerBevel && m_fHole ? m_fBevel : 0.);
	if (m_fDiameter-(m_fToothHeight+m_fToothHeight+fAllBevel) < m_fHole) {	// adjust diameter
		m_fDiameter = m_fHole + m_fToothHeight + m_fToothHeight + fAllBevel;
	}

	switch (pData->iAlignment) {
	default:
	case alignBottom:
		m_fYOffset = 0.;
		break;
	case alignTop:
		m_fYOffset = -m_fHeight;
		break;
	case alignCenter:
		m_fYOffset = -m_fHeight / 2.;
		break;
	}

	m_nToothPoints = 10;
	m_nTeethNV = 18;
	m_nCircles = m_nTesselation + (m_fBevel>0.) + (m_fBevel>0. && m_bInnerBevel && m_fHole>0.);
}

CCogwheel::~CCogwheel()
{
// do not need to free any allocated data
}

// allocate memory needed for constrution the cone...
int CCogwheel::allocateTmp()
{
// allocate memory needed for the construction process here...

	const int nTopBottomVert = m_nCircles * m_nCorners + 1;	   // bottom/top circle vertices
	const int nTopBottomNV = (m_nCorners << 2);
	const int nTeethVert =  (m_nCorners>>1) * m_nToothPoints;   // teeth vertices & normals
	const int nTeethNV = (m_nCorners>>1) * m_nTeethNV;
	const int nHoleNV = (m_fHole ? m_nCorners : 0);
	const int nRadius = m_nCircles + 2;			    // for tesselation radius

	const int iNeededSize = sizeof(float) * nRadius +
				sizeof(evVertex3D) * (nTopBottomVert + nTopBottomNV + nTeethVert + nTeethNV + nHoleNV);

	if (iNeededSize > gm_iBufferSize || gm_pBuffer == NULL) {
		gm_pBuffer = new char [gm_iBufferSize = iNeededSize];
		if (gm_pBuffer == NULL)
			return false;
	}
	m_pfRad = (float*)gm_pBuffer;		    // radius
	m_point = (evVertex3D*)(m_pfRad + nRadius);	    // top/bottom vertices
	m_pointT = m_point + nTopBottomVert;	    // teeth vertices
	m_normalT = m_pointT + nTeethVert;		    // teeth normals
	m_normal = m_normalT + nTeethNV;		    // top/bottom normals
	m_HoleNV = m_normal + nTopBottomNV;		    // hole (inside) normals

	return true;
}


void CCogwheel::Init()
{
	evRegisterPlugin(PLUGIN_NAME);

// register plugin data ...

	evRegisterParameterInt  ("tesselation", "Tesselation", 3, 1, 100);
	evRegisterParameterInt  ("corners", "Corners", 9, 3, 100);
	evRegisterParameterFloat("height", "Height", 20., 0., 1000.);
	evRegisterParameterFloat("THeiht", "Tooth height", 10., 0., 1000.);
	evRegisterParameterFloat("diameter", "Diameter", 100., 0., 1000.);
	evRegisterParameterFloat("hole", "Hole", 0., 0., 1000.);
	evRegisterParameterFloat("bevel", "Bevel", 0., 0., 100.);
	evRegisterParameterBool ("ibevel","Inner bevel", true);
	evRegisterParameterBool ("ShowTop", "Show top", true);
	evRegisterParameterBool ("ShowBottom", "Show bottom", true);
	const char* alignment[4] = {"Center", "Bottom", "Top", NULL};
	evRegisterParameterRadio("center", "Center", 0, alignment);
}

////////////////////////////////////////////////////////////////////////////

PLUGINFUNC void PLUGIN_INIT()
{
	CCogwheel::Init();
}

/*=========================================================================

  PLUGIN_NEW_GEOM

  this function is called if the user wants to create a new object
  of this type.

=========================================================================*/

PLUGINFUNC void PLUGIN_NEW_GEOM(void *dataptr, int LOD)
{
	CCogwheel object((PLUGIN_DATA*)dataptr, LOD);
	object.PlugInNewGeom();
}

// construct a new cone object...

int CCogwheel::PlugInNewGeom()
{
	// initialize the points, needed for construction the cone object..
	if (initPoints() == false)
		return false;

	// start new geom
	Start();

	// construct the cone object ...
	drawObject();

	End();  // finalize ...

	return true;
}

int CCogwheel::initPoints()
{
	if (allocateTmp() == false)
		return false;

// initialize the points for the Cogwheel object...

	// center ...
	m_point[0].x = 0.;
	m_point[0].z = 0.;
	m_point[0].y = 0.;

	// calculate some frequently used values...
	int i, j = 0;
	float fOuterBevel = m_fBevel;
	float fInnerBevel = (m_bInnerBevel && m_fHole ? m_fBevel : 0.);
	float r = (m_fDiameter-(m_fHole+fInnerBevel+fOuterBevel))/2.-m_fToothHeight;
	if (m_fHole > 0) {
		m_pfRad[0] = m_fHole / 2.;
		i = 1;
		if (fInnerBevel) {
			j = 1;
			m_pfRad[i++] = (m_fHole + fInnerBevel) / 2.;
		}
	} else
		i = 0;

	while (i < m_nCircles) { // calculate the diameter of each tesselated section
		m_pfRad[i] = r * float(i+1-j) / float(m_nTesselation) + (m_fHole + fInnerBevel) / 2.;
		i ++;
	}
	if (fOuterBevel)
		m_pfRad[i-1] = m_pfRad[i-2] + fOuterBevel / 2.;
	m_pfRad[m_nCircles] = m_fDiameter/2.;

	// make points...
	for(i = 0; i < m_nCorners; i++) {
		const float angle = Angle(i);
		const float fcos_angle = fcos(angle);
		const float fsin_angle = fsin(angle);
		float fcos_angleBV, fsin_angleBV;
		register int index;

		if (m_fHole) {
			m_HoleNV[i].x = -fcos_angle;
			m_HoleNV[i].y = 0.;
			m_HoleNV[i].z = -fsin_angle;
		}
		evVertex3D ptNV;
		if (m_fBevel) {
			float angle_cntr = AngleT(i+1);	// center angle of tooth
			ptNV = evVertex3D(fcos(angle_cntr), 0., fsin(angle_cntr));

			float f = Angle(i, !(i % 2));
			fcos_angleBV = fcos(f);
			fsin_angleBV = fsin(f);
		} else {
			fcos_angleBV = fcos_angle;
			fsin_angleBV = fsin_angle;
		}

		// make points (for tesselation)...
		for (j = 0; j < m_nCircles; j++) {
			index = 1 + m_nCorners * j + i;
			m_point[index].x = fcos_angle * m_pfRad[j];
			m_point[index].z = fsin_angle * m_pfRad[j];
			if (m_fBevel) {
				if (j<m_nCircles-2) {
					m_point[index].x = fcos_angleBV * m_pfRad[j];
					m_point[index].z = fsin_angleBV * m_pfRad[j];
				}
    			m_point[index].y = (j==0 && fInnerBevel || j==m_nCircles-1 ? m_fBevel / 2. : 0.); // bottom always on base
				if (j == 0) { // inner bevel
					m_normal[(i<<2)+ 0] = fInnerBevel ? evVertex3D(-fcos_angle, -.5, -fsin_angle) : evVertex3D(0, -1., 0.); // bottom
					m_normal[(i<<2)+ 1] = fInnerBevel ? evVertex3D(-fcos_angle, .5, -fsin_angle) : evVertex3D(0, -1., 0.);  // top
				} else if (j == m_nCircles - 1) { // outer bevel
					m_normal[(i<<2)+ 2] = evVertex3D(ptNV.x, -.5, ptNV.z); // bottom
					m_normal[(i<<2)+ 3] = evVertex3D(ptNV.x, .5, ptNV.z);  // top
				}
			} else {
				m_point[index].y = 0.;
				if (j == 0 || j == m_nCircles - 1) {
					m_normal[i<<2] = m_normal[(i<<2) + 1] = evVertex3D(0., 1., 0.);
					m_normal[(i<<2) + 2] = m_normal[(i<<2) + 3] = evVertex3D(0., -1., 0.);
				}
			}
		}

		if (i%2) { // set tooth #'i/2' points...

			float angle_cntr = AngleT(i-1);	// center angle of tooth
			float fcos_cntr = fcos(angle_cntr);
			float fsin_cntr = fsin(angle_cntr);
			evVertex3D offs(m_fToothHeight * fcos_cntr, 0., m_fToothHeight * fsin_cntr);
			evVertex3D bevHeight(fOuterBevel / 2. * fcos_cntr, 0., fOuterBevel / 2. * fsin_cntr);
			evVertex3D bevWidth(bevHeight); bevWidth.rotR90('Y');

			// points for tooth ...
			register int indexT1 = (i>>1) * m_nToothPoints;
			register int indexT2 = ((i>>1) + 1) * m_nToothPoints - 1;

			m_pointT[indexT1 + 1] = m_point[index-1];
			m_pointT[indexT2 - 1] = m_point[index];

			m_pointT[indexT1 + 2] = m_pointT[indexT1 + 1] + offs - bevHeight;
			m_pointT[indexT2 - 2] = m_pointT[indexT2 - 1] + offs - bevHeight;

			m_pointT[indexT1 + 3] = m_pointT[indexT1 + 2] + bevHeight + bevWidth;
			m_pointT[indexT2 - 3] = m_pointT[indexT2 - 2] + bevHeight - bevWidth;

			m_pointT[indexT1 + 4] = m_pointT[indexT1 + 2] + bevWidth;
			m_pointT[indexT2 - 4] = m_pointT[indexT2 - 2] - bevWidth;

			m_pointT[indexT1] = m_pointT[indexT1 + 4] - offs;
			m_pointT[indexT2] = m_pointT[indexT2 - 4] - offs;
			if (m_fBevel) {
				m_point[index-1-m_nCorners ] = evVertex3D(m_pointT[indexT1].x, 0., m_pointT[indexT1].z);
				m_point[index-m_nCorners] = evVertex3D(m_pointT[indexT2].x, 0., m_pointT[indexT2].z);
			}

			m_pointT[indexT1 + 4].y = m_pointT[indexT2 - 4].y =
			m_pointT[indexT1].y = m_pointT[indexT2].y = 0.;

			register int indexNV = (i>>1) * m_nTeethNV;

			// normals for tooth...
			evVertex3D normal(fcos_cntr, 0., fsin_cntr);
			m_normalT[indexNV + 5] = m_normalT[indexNV + 14] = 
			m_normalT[indexNV + 3] = normal;
			m_normalT[indexNV + 5].y = -.5;
			m_normalT[indexNV + 14].y = .5;
			m_normalT[indexNV + 11] = m_normalT[indexNV + 17] = 
			m_normalT[indexNV + 1] = normal.rotL90('Y');
			m_normalT[indexNV + 11].y = -.5;
			m_normalT[indexNV + 17].y = .5;
			m_normalT[indexNV + 12] = m_normalT[indexNV + 16] =
			m_normalT[indexNV + 7] = -normal;
			m_normalT[indexNV + 12].y = -.5;
			m_normalT[indexNV + 16].y = .5;
			evVertex3D v3d(m_normalT[indexNV+3] + m_normalT[indexNV+1]);
			v3d.normalize();
			m_normalT[indexNV + 4] = m_normalT[indexNV + 13] =
			m_normalT[indexNV + 2] = v3d;
			m_normalT[indexNV + 4].y = -.5;
			m_normalT[indexNV + 13].y = .5;
			v3d = m_normalT[indexNV+3] + m_normalT[indexNV+7];
			v3d.normalize();
			m_normalT[indexNV + 10] = m_normalT[indexNV + 15] = 
			m_normalT[indexNV + 6] = v3d;
			m_normalT[indexNV + 10].y = -.5;
			m_normalT[indexNV + 15].y = .5;
			m_normalT[indexNV] = m_normalT[indexNV + 9] = m_normalT[indexNV+3];

			angle_cntr = AngleT(i);
			m_normalT[indexNV + 8] = evVertex3D(fcos(angle_cntr), 0., fsin(angle_cntr));
		}
	}

	return true;
}

// start the new geom. object...
int CCogwheel::Start()
{
	evNewGeom(PLUGIN_NAME, EV_TRIANGLE_MESH, true, false, false);
	return true;
}

void CCogwheel::End()
{
	evEndGeom();
}

// draw the bottom of the cone...
void CCogwheel::drawObject()
{
	if (m_bShowTop)
		_drawBottomTop(true);

	_drawSides();

	if (m_bShowBottom)
		_drawBottomTop(false);
}

void CCogwheel::_drawBottomTop(bool bTop) const
{
	// build a triangle fan

	int i;
	float yPos = m_fYOffset + (bTop ? m_fHeight : 0.);
	float yNV = bTop ? 1. : -1.;

	if (m_fHole == 0.) {
		evNewMesh(EV_TRIANGLE_FAN);

		// the center first
		evNormal(0., yNV, 0.);
		evVertex(m_point[0].x, yPos, m_point[0].z);

		for (i=0; i<=m_nCorners; i++) {
			register int index = 1 + ((bTop ? m_nCorners-i : i) % m_nCorners);
			evVertex(m_point[index].x, yPos, m_point[index].z);
		}
	}

	int start_corner = bTop ? 0 : m_nCorners;
	int end_corner = bTop ? m_nCorners+1 : -1;
	int step = bTop ? 1 : -1;
	int circles = m_nCircles - 1 - (m_fBevel > 0.);
	for (i = (m_fHole && m_fBevel && m_bInnerBevel); i < circles; i++) {

		register int index;
		register int base1 = 1 + (i+1) * m_nCorners;
		register int base2 = 1 + i * m_nCorners;

		evNewMesh(EV_TRIANGLE_STRIP);
		evNormal(0., yNV, 0.);

		for (int j = start_corner; j != end_corner; j += step) {
			index = base1 + (j%m_nCorners);
			evVertex(m_point[index].x, yPos + (bTop ? -m_point[index].y : m_point[index].y), m_point[index].z);

			index = base2 + (j%m_nCorners);
			evVertex(m_point[index].x, yPos + (bTop ? -m_point[index].y : m_point[index].y), m_point[index].z);
		}
	}
}

void CCogwheel::_drawSides() const
{
	int i;
	if (m_fHole) {
		// draw hole...
		evNewMesh(EV_TRIANGLE_STRIP);
		for (i=0; i<=m_nCorners; i++) {
			register int index = (i%m_nCorners) + 1;
			evNormal(m_HoleNV[index-1].x, m_HoleNV[index-1].y, m_HoleNV[index-1].z);
			evVertex(m_point[index].x, m_fHeight + m_fYOffset - m_point[index].y, m_point[index].z);
			evVertex(m_point[index].x, m_fYOffset + m_point[index].y, m_point[index].z);
		}

		if (m_fBevel && m_bInnerBevel) {
			// draw inner bevel ...
			evNewMesh(EV_TRIANGLE_STRIP);
			for (i=0; i<=m_nCorners; i++) {
				register int index1 = 1 + (i%m_nCorners);
				register int index2 = 1 + m_nCorners + (i%m_nCorners);
				register int indexNV = ((i%m_nCorners)<<2);
				evNormal(m_normal[indexNV].x, m_normal[indexNV].y, m_normal[indexNV].z);
				evVertex(m_point[index1].x, m_fYOffset + m_point[index1].y, m_point[index1].z);
				evVertex(m_point[index2].x, m_fYOffset + m_point[index2].y, m_point[index2].z);
			}
			evNewMesh(EV_TRIANGLE_STRIP);
			for (i=0; i<=m_nCorners; i++) {
				register int index1 = 1 + m_nCorners + (i%m_nCorners);
				register int index2 = 1 + (i%m_nCorners);
				register int indexNV = ((i%m_nCorners)<<2) + 1;
				evNormal(m_normal[indexNV].x, m_normal[indexNV].y, m_normal[indexNV].z);
				evVertex(m_point[index1].x, m_fYOffset + m_fHeight - m_point[index1].y, m_point[index1].z);
				evVertex(m_point[index2].x, m_fYOffset + m_fHeight - m_point[index2].y, m_point[index2].z);
			}
		}
	}
	for (i=0; i<m_nCorners; i+=2)
		_drawTooth(i>>1);
}

void CCogwheel::_drawTooth(int iTooth) const
{
	evVertex3D* point = m_pointT + iTooth * m_nToothPoints;
	evVertex3D* normal = m_normalT + iTooth * m_nTeethNV;

	if (m_bShowTop) {
		evNewMesh(EV_TRIANGLE_STRIP);
		evNormal(0., 1., 0.);
		const int iSidePoint[] = {4, 0, 5, 9, -1};
		for(int i=0; iSidePoint[i] > -1; i++)
			evVertex(point[iSidePoint[i]].x, m_fHeight + m_fYOffset - point[iSidePoint[i]].y, point[iSidePoint[i]].z);
	}
	if (m_bShowBottom) {
		evNewMesh(EV_TRIANGLE_STRIP);
		evNormal(0., -1., 0.);
		const int iSidePoint[] = {0, 4, 9, 5, -1};
		for(int i=0; iSidePoint[i] > -1; i++)
			evVertex(point[iSidePoint[i]].x, m_fYOffset + point[iSidePoint[i]].y, point[iSidePoint[i]].z);
	}

	// draw sides ...
	if (m_fBevel) {
		int i;
		evVertex3D* pointNext = m_pointT + ((iTooth+1)%(m_nCorners>>1)) * m_nToothPoints;
		// === bottom ===============================================
		evNewMesh(EV_TRIANGLE_STRIP);
		i = (iTooth<<3)+2;
		evNormal(m_normal[i].x, m_normal[i].y, m_normal[i].z);
		evVertex(point[9].x, m_fYOffset + point[9].y, point[9].z);
		evVertex(point[8].x, m_fYOffset + point[8].y, point[8].z);
		evVertex(pointNext[0].x, m_fYOffset + pointNext[0].y, pointNext[0].z);
		evVertex(pointNext[1].x, m_fYOffset + pointNext[1].y, pointNext[1].z);

		const int iIndexTop[][6] = {
			{11,    0, 1, 4, 2, -1},
			{ 4,    2, 3, 4,-1,  0},
			{ 5,    4, 3, 5, 6, -1},
			{10,    5, 6, 7,-1,  0},
			{12,    5, 7, 9, 8, -1},
			{-1,   -1,-1,-1,-1, -1}
		};

		for (i=0; iIndexTop[i][0] != -1; i++) {
			evNewMesh(EV_TRIANGLE_STRIP);
			evNormal(normal[iIndexTop[i][0]].x, normal[iIndexTop[i][0]].y, normal[iIndexTop[i][0]].z);
    		for (int index=1; iIndexTop[i][index] != -1; index++)
				evVertex(point[iIndexTop[i][index]].x, m_fYOffset + point[iIndexTop[i][index]].y, point[iIndexTop[i][index]].z);
		}

		// ==== top =========================================================
		i = (iTooth<<3)+3;
		evNewMesh(EV_TRIANGLE_STRIP);
		evNormal(m_normal[i].x, m_normal[i].y, m_normal[i].z);
		evVertex(point[8].x, m_fYOffset + m_fHeight - point[8].y, point[8].z);
		evVertex(point[9].x, m_fYOffset + m_fHeight - point[9].y, point[9].z);
		evVertex(pointNext[1].x, m_fYOffset + m_fHeight - pointNext[1].y, pointNext[1].z);
		evVertex(pointNext[0].x, m_fYOffset + m_fHeight - pointNext[0].y, pointNext[0].z);

		const int iIndexBot[][6] = {
			{17,    1, 0, 2, 4, -1}, 
			{13,    4, 3, 2,-1,  0}, 
			{14,    3, 4, 6, 5, -1}, 
			{15,    7, 6, 5,-1,  0}, 
			{16,    7, 5, 8, 9, -1}, 
			{-1,   -1,-1,-1,-1, -1}
		};

		for (i=0; iIndexBot[i][0] != -1; i++) {
			evNewMesh(EV_TRIANGLE_STRIP);
			evNormal(normal[iIndexBot[i][0]].x, normal[iIndexBot[i][0]].y, normal[iIndexBot[i][0]].z);
    		for (int index=1; iIndexBot[i][index] != -1; index++)
				evVertex(point[iIndexBot[i][index]].x, m_fYOffset + m_fHeight - point[iIndexBot[i][index]].y, point[iIndexBot[i][index]].z);
		}
	}
	const int iOutPoints[] = {1, 2, 3, 6, 7, 8, -1};
	for (int i = 0; iOutPoints[i] > -1; i ++) {
		evNewMesh(EV_TRIANGLE_STRIP);
		register int base = iTooth * m_nToothPoints;
		register int index1 = base + iOutPoints[i];
		register int index2 = iOutPoints[i+1]==-1 ? ((iTooth+1)%(m_nCorners>>1)) * m_nToothPoints + iOutPoints[0] : iOutPoints[i+1] + base;

		evNormal(normal[iOutPoints[i]].x, normal[iOutPoints[i]].y, normal[iOutPoints[i]].z);
		evVertex(m_pointT[index1].x, m_fYOffset + m_pointT[index1].y, m_pointT[index1].z);
		evVertex(m_pointT[index1].x, m_fHeight + m_fYOffset - m_pointT[index1].y, m_pointT[index1].z);
		evVertex(m_pointT[index2].x, m_fYOffset + m_pointT[index2].y, m_pointT[index2].z);
		evVertex(m_pointT[index2].x, m_fHeight + m_fYOffset - m_pointT[index2].y, m_pointT[index2].z);
	}
}
