/*=========================================================================

	This Plugin constructs a line.

=========================================================================*/


#include <evCommon.h>
#include <evGeom.h>
#include <stdio.h>
#include <math.h>
#include "Misc.h"
#include <evMath.h>

#define SUPPORT_3D


static char* PLUGIN_NAME = "Graph";

#ifdef _DEBUG
#include <stdarg.h>
void Trace(const char * fmt, ...)
{
	static FILE *hStdOut = NULL;
	if (!hStdOut)
		hStdOut = freopen ("CONOUT$", "w", stdout);
	va_list args;
	va_start(args, fmt);
	vprintf (fmt, args);
	va_end(args);
}
#endif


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
#define MAX_LINEevVertex2DS		50
#define NOT_SET				0.0F

// =============================================================================

typedef struct PLUGIN_DATA
{
	float fWidth;			// graph box width
	float fHeight;			// graph box height
	float fLineStart;		// starting value of the graph line
	float fLineEnd;			// ending value of the graph line
	float fLineWidth;		// graph line width
	int iInterpolateStartEnd;// interpolate first & last segment begin/end
#ifdef SUPPORT_3D
	int iIs3D;				// true: 3D graphs
	float fDepth;			// depth of threedee graphs; unused if not 3D
	int iBackside;			// add backside; unused if not 3D
#endif
	int iUseVertexColor;	// true: use vertex colors; false: do not use vertex colors
	unsigned long clrLine;	// vertex color value
	evVertex2D evVertex2Ds [MAX_LINEevVertex2DS];
							// the line evVertex2Ds (x,y)
} PLUGIN_DATA;


// =============================================================================
// class CGraph
// This class handles the construction of the graph object.

class CGraph
{
protected:
	PLUGIN_DATA m_data;		// the plugin data (comes from within everest)
	int m_iIndexFirst;		// line starting-index
	int m_iIndexLast;		// line ending-index
	evVertex2D *m_pptAux[2];
	float m_fFirstSegLenFactor;
	float m_fLastSegLenFactor;

public:
	CGraph(PLUGIN_DATA *pData);
	~CGraph();

	static void Init(); // initialization stuff

	int PlugInNewGeom(int LOD);

protected:
	bool InitDraw ();	// init. before drawing (start-/end indexes)
	void Start();       // start new geom drawing
	void End();         // end new geom drawing
	bool BuildLine();	// construct the graph line
#ifdef SUPPORT_3D
	void DrawSegment (const evVertex2D evVertex2Ds[4], bool first, bool last);	// draw one line segment
#else
	void DrawSegment (const evVertex2D evVertex2Ds[4]);	// draw one line segment
#endif
	bool CalcSegment (evVertex2D *prev, evVertex2D *cur, evVertex2D *next, evVertex2D ptSegment[4]); // calculate one line segment
	void CalcSegmentStart (evVertex2D *evVertex2Ds, evVertex2D ptSegment[4]);	// initialize line segment calculation
	bool CorrectSegment(evVertex2D evVertex2Ds[4], bool bFirstSegment);

private:
	bool Intersect(const evVertex2D &n1, const evVertex2D &n2, const evVertex2D &m1, const evVertex2D &m2, evVertex2D *pISect);
	inline bool IsEQ(const evVertex2D& p1, const evVertex2D& p2) const
		{ return p1.x-p2.x < .010F && p1.x-p2.x > -.010F && p1.y-p2.y < .010F && p1.y-p2.y > -.010F; }
};


// =============================================================================
// Construction & destruction of the graph object ...

CGraph::CGraph(PLUGIN_DATA *pData)
{
	m_data = *pData;
}

CGraph::~CGraph()
{
}

// =============================================================================
// Initialization of the plugin-parameters to evereset.
// This needs to be done once in the lifetime of the plugin from
// within the 'PLUGIN_INIT' call.

void CGraph::Init()
{
	evRegisterPlugin (PLUGIN_NAME);
	evRegisterParameterFloat("width", "Width", 200., 0., 1000.);
	evRegisterParameterFloat("height", "Height", 100., 0., 1000.);
	evRegisterParameterFloat("startX", "Start", 0., 0., 1000.);
	evRegisterParameterFloat("endX", "End", 100., 0., 1000.);
	evRegisterParameterFloat("lineWidth", "Line width", 3., 1., 100.);
	evRegisterParameterBool ("StartEndInterpol", "1st/last segment interpolation", true);
#ifdef SUPPORT_3D
	evRegisterParameterBool ("3d", "3D", false);
	evRegisterParameterFloat("depth", "Extrusion Depth", 1., 0., 99999);
	evRegisterParameterBool ("backside", "Add Backside", true);
#endif
	evRegisterParameterBool ("use_vertexcolor", "Use Vertexcolor", false);
	evRegisterParameterColor("color", "Line Color", 0xFFFFFFFF);
	for (int i=0; i<MAX_LINEevVertex2DS; i++) {
		char szX[16], szY[16];
		sprintf (szX, "X%d", i);
		sprintf (szY, "Y%d", i);
		char szXTxt[64], szYTxt[64];
		sprintf (szXTxt, "X%d .................................", i);
		sprintf (szYTxt, "Y%d .................................", i);
		evRegisterParameterFloat(szX, szXTxt, NOT_SET,     0.0, 9999.);
		evRegisterParameterFloat(szY, szYTxt, NOT_SET, -9999.0, 9999.);
	}
}

// =============================================================================
// Plugin initialization callback. This interface function will be
// called from within everest ...

PLUGINFUNC void PLUGIN_INIT()
{
    CGraph::Init();
}


#ifdef SUPPORT_3D

// =============================================================================
// Disable 'depth' and 'backside' controls if we have only a 2D graph

PLUGINFUNC void PLUGIN_GUI_STATUS(void *dataptr)
{
	PLUGIN_DATA* mydata = (PLUGIN_DATA*)dataptr;

	if (mydata == NULL)
		return;
	evSendGuiStatus("depth", mydata->iIs3D ? ENABLED:DISABLED);
	evSendGuiStatus("backside", mydata->iIs3D ? ENABLED:DISABLED);
}

#endif


/*=========================================================================

  PLUGIN_NEW_GEOM

  this function is called if the user wants to create a new object
  of this type.

=========================================================================*/

PLUGINFUNC void PLUGIN_NEW_GEOM (void *dataptr, int LOD)
{
    CGraph graph ((PLUGIN_DATA*)dataptr);
    graph.PlugInNewGeom (LOD);
}

// =============================================================================

int CGraph::PlugInNewGeom (int LOD)
{
	// check for valid object and LOD parameter ...
	if (this == NULL)
		return -1;

	// start new geom
	Start();

	// draw the x-y-line ...
	BuildLine ();

	End();  // finalize ...

	return true;
}

// =============================================================================
// BuildLine handles the building of the graph line.
bool CGraph::BuildLine()
{
	// pre-drawing initialization ...
	if (!InitDraw())
		return false;

	evVertex2D ptSegment[4]; // 4 evVertex2Ds per line segment
	evVertex2D prevFirst = evVertex3D(m_data.evVertex2Ds[m_iIndexFirst]) - evVertex3D(m_data.evVertex2Ds[m_iIndexFirst+1]);
	evVertex2D *prev = NULL;
	evVertex2D *cur = (m_pptAux[0] && m_data.iInterpolateStartEnd) ? m_pptAux[0] : &prevFirst;
	evVertex2D *next = m_data.evVertex2Ds + m_iIndexFirst;

	// first time initialization of 'ptSegment' ...
	CalcSegmentStart ((m_pptAux[0] && m_data.iInterpolateStartEnd) ? m_pptAux[0] : (m_data.evVertex2Ds + m_iIndexFirst), ptSegment);

	// walk throu all evVertex2Ds and construct the graph line ...
	for (int i=m_iIndexFirst; i<=m_iIndexLast; i++) {
		prev = cur;
		cur = next;
		next = i<m_iIndexLast ? m_data.evVertex2Ds + i + 1 : m_pptAux[1];

		if (CalcSegment (prev, cur, next, ptSegment)) {

			if (i==m_iIndexFirst && m_pptAux[0])
				continue;

			// do we need a correction?
			if (i==m_iIndexFirst+1) CorrectSegment(ptSegment, true);
			if (i==m_iIndexLast)  CorrectSegment(ptSegment, false);

		#ifdef SUPPORT_3D
			DrawSegment (ptSegment, i==m_iIndexFirst+1, i==m_iIndexLast);
		#else
			DrawSegment (ptSegment);
		#endif
		}
	}
	return true;
}

// =============================================================================
// CalcSegmentStart initializes the starting values of 'ptSegment'.
// This function is called before the line-drawing loop is started.
void CGraph::CalcSegmentStart (evVertex2D *evVertex2Ds, evVertex2D ptSegment[4])
{
	evVertex3D v (evVertex2Ds[1].x - evVertex2Ds[0].x, evVertex2Ds[1].y - evVertex2Ds[0].y);
	v.normalize();
	v.rotR90('Z');
	v *= (m_data.fLineWidth / float(2));
	evVertex3D prev (evVertex2Ds[0]);
	ptSegment[1] = prev + v;
	ptSegment[3] = prev - v;
}

// =============================================================================
// CalcSegment calculates the evVertex2Ds of the specified line segment.
// The segment between the evVertex2Ds 'prev' and 'cur' will be generated.
// 'next' will be used to find the intersection plane to the following
// line segment. If 'next' is NULL it is assumed, that the current segment
// is the last in the line.
//
// Returnvalue:
//	true ... calculated the segment successfully; segment may be drawn.
//	false... could not generate the line segment; skip drawing!

bool CGraph::CalcSegment (evVertex2D *prev, evVertex2D *cur, evVertex2D *next, evVertex2D ptSegment[4])
{
	if (!cur || !prev) // can not work without current or previous reference evVertex2D ...
		return false;

	if (!next) {
		// special handling for the last line segment ...
		evVertex3D v (cur->x - prev->x, cur->y - prev->y);
		v.normalize();
		v.rotR90('Z');
		v *= (m_data.fLineWidth / float(2));
		evVertex3D ptNextTop (*cur);
		ptNextTop += v;
		evVertex3D ptNextBot (*cur);
		ptNextBot -= v;
		ptSegment[0] = ptSegment[1];
		ptSegment[2] = ptSegment[3];
		ptSegment[1] = ptNextTop;
		ptSegment[3] = ptNextBot;
		return true;
	}

	// ---- current & next evVertex2D ------
	evVertex3D v (next->x - cur->x, next->y - cur->y);	// *  *--*
	v.normalize();
	v.rotR90('Z');
	v *= (m_data.fLineWidth / float(2));

	// TOP *  *--*
	evVertex3D ptCurTop (cur->x, cur->y);		ptCurTop += v;
	evVertex3D ptNextTop(next->x, next->y);	ptNextTop += v;

	// BOTTOM *  *--*
	evVertex3D ptCurBot (cur->x, cur->y);		ptCurBot -= v;
	evVertex3D ptNextBot(next->x, next->y);	ptNextBot -= v;

	// ----- prev. evVertex2D---------
	v = evVertex3D (cur->x - prev->x, cur->y - prev->y);
	v.normalize();
	v.rotR90('Z');
	v *= (m_data.fLineWidth / float(2));

	// TOP *--*  *
	evVertex3D ptPrevTop (cur->x, cur->y);
	ptPrevTop += v;

	// BOTTOM *--*  *
	evVertex3D ptPrevBot (cur->x, cur->y);
	ptPrevBot -= v;

	// move old current to previous!
	ptSegment[0] = ptSegment[1];
	ptSegment[2] = ptSegment[3];
/*
	// TODO: may be implemented later;
	//		'simple' style line segment joining...

	if (m_data.iJoinStyle == simple) {
		ptSegment[1] = ptCurTop;
		ptSegment[3] = ptCurBot;
	} else {
*/
	// find the intersection evVertex2Ds of the current and the next line segment ...
	if (IsEQ(ptPrevTop, ptSegment[1]) || IsEQ(ptCurTop, ptNextTop) ||
		!Intersect(ptSegment[1], ptPrevTop, ptCurTop, ptNextTop, ptSegment + 1)) {
		ptSegment[1] = ptPrevTop;
	}
	if (IsEQ(ptPrevBot, ptSegment[3]) || IsEQ(ptCurBot, ptNextBot) ||
		!Intersect(ptSegment[3], ptPrevBot, ptCurBot, ptNextBot, ptSegment + 3)) {
		ptSegment[3] = ptPrevBot;
	}
/*
	}
*/
	return true;
}


// need first/last segment correction? (beginning/ending)

bool CGraph::CorrectSegment(evVertex2D evVertex2Ds[4], bool bFirstSegment)
{
	if (!m_data.iInterpolateStartEnd)
		return false;

	#define ptTop1	evVertex3D(evVertex2Ds[0])
	#define ptTop2	evVertex3D(evVertex2Ds[1])
	#define ptBot1	evVertex3D(evVertex2Ds[2])
	#define ptBot2	evVertex3D(evVertex2Ds[3])

	if (bFirstSegment && m_fFirstSegLenFactor < 1.0) {
		evVertex3D top = (ptTop2 - ptTop1);
		evVertex3D bottom = (ptBot2 - ptBot1);
		top *= m_fFirstSegLenFactor;
		bottom *= m_fFirstSegLenFactor;
		evVertex2Ds[0] = ptTop1 + top;
		evVertex2Ds[2] = ptBot1 + bottom;
		return true;

	} else if (!bFirstSegment && m_fLastSegLenFactor < 1.0) {
		evVertex3D top = (ptTop2 - ptTop1);
		evVertex3D bottom = (ptBot2 - ptBot1);
		top *= m_fLastSegLenFactor;
		bottom *= m_fLastSegLenFactor;
		evVertex2Ds[1] = ptTop2 - top;
		evVertex2Ds[3] = ptBot2 - bottom;
		return true;

	}

	#undef ptTop1
	#undef ptTop2
	#undef ptBot1
	#undef ptBot2
	return false;
}

// =============================================================================
// DrawSegment draws the line segment, specified by the 4 evVertex2Ds
// supplied by 'evVertex2Ds'.

#ifdef SUPPORT_3D
void CGraph::DrawSegment (const evVertex2D evVertex2Ds[4], bool first, bool last)
#else
void CGraph::DrawSegment (const evVertex2D evVertex2Ds[4])
#endif
{
	evNewMesh (EV_TRIANGLE_STRIP);

#ifdef SUPPORT_3D
	evNormal (0., 0., 1.);
#endif

	if (m_data.iUseVertexColor)
		evColor (m_data.clrLine);

	evTexCoord(1., 0.);
	evVertex(evVertex2Ds[1].x, evVertex2Ds[1].y, 0.0);

	evTexCoord(0., 0.);
	evVertex(evVertex2Ds[0].x, evVertex2Ds[0].y, 0.0);

	evTexCoord(1., 1.);
	evVertex(evVertex2Ds[3].x, evVertex2Ds[3].y, 0.0);

	evTexCoord(0., 1.);
	evVertex(evVertex2Ds[2].x, evVertex2Ds[2].y, 0.0);

#ifdef SUPPORT_3D
	// frontside normal is set in CGraph::Start()
	
	if (m_data.iIs3D)
		{
		// RIGHT: only the last segment has the right side
		if (last)
			{
			evNewMesh (EV_TRIANGLE_STRIP);
			// calculate normal for right closeing...
			evVertex3D nv (evVertex2Ds[3].x - evVertex2Ds[1].x, evVertex2Ds[3].y - evVertex2Ds[1].y);
			nv.normalize();
			nv.rotR90('Z');
			evNormal (nv.x, nv.y, 0.);
			evVertex(evVertex2Ds[1].x, evVertex2Ds[1].y, 0.0);
			evVertex(evVertex2Ds[3].x, evVertex2Ds[3].y, 0.0);
			evVertex(evVertex2Ds[1].x, evVertex2Ds[1].y, -m_data.fDepth);
			evVertex(evVertex2Ds[3].x, evVertex2Ds[3].y, -m_data.fDepth);
			}

		// LEFT: only the first segment has the left side
		if (first)
			{
			evNewMesh (EV_TRIANGLE_STRIP);
			evVertex3D nv (evVertex2Ds[0].x - evVertex2Ds[2].x, evVertex2Ds[0].y - evVertex2Ds[2].y);
			nv.normalize();
			nv.rotR90('Z');
			evNormal (nv.x, nv.y, 0.);
			evVertex(evVertex2Ds[2].x, evVertex2Ds[2].y, 0.0);
			evVertex(evVertex2Ds[0].x, evVertex2Ds[0].y, 0.0);
			evVertex(evVertex2Ds[2].x, evVertex2Ds[2].y, -m_data.fDepth);
			evVertex(evVertex2Ds[0].x, evVertex2Ds[0].y, -m_data.fDepth);
			}

		// normal vector for segment...
		evVertex3D nv (evVertex2Ds[0].x-evVertex2Ds[1].x, evVertex2Ds[0].y-evVertex2Ds[1].y);
		nv.rotR90('Z');
		nv.normalize();

		// BOTTOM
		evNewMesh (EV_TRIANGLE_STRIP);
		evNormal (nv.x, nv.y, 0.);
		evVertex(evVertex2Ds[3].x, evVertex2Ds[3].y, 0.0);
		evVertex(evVertex2Ds[2].x, evVertex2Ds[2].y, 0.0);
		evVertex(evVertex2Ds[3].x, evVertex2Ds[3].y, -m_data.fDepth);
		evVertex(evVertex2Ds[2].x, evVertex2Ds[2].y, -m_data.fDepth);

		// TOP
		evNewMesh (EV_TRIANGLE_STRIP);
		evNormal (-nv.x, -nv.y, 0.);
		evVertex(evVertex2Ds[0].x, evVertex2Ds[0].y, 0.0);
		evVertex(evVertex2Ds[1].x, evVertex2Ds[1].y, 0.0);
		evVertex(evVertex2Ds[0].x, evVertex2Ds[0].y, -m_data.fDepth);
		evVertex(evVertex2Ds[1].x, evVertex2Ds[1].y, -m_data.fDepth);

		if (m_data.iBackside)
			{
			evNewMesh (EV_TRIANGLE_STRIP);
			evNormal(0., 0., -1.);
			evVertex(evVertex2Ds[0].x, evVertex2Ds[0].y, -m_data.fDepth);
			evVertex(evVertex2Ds[1].x, evVertex2Ds[1].y, -m_data.fDepth);
			evVertex(evVertex2Ds[2].x, evVertex2Ds[2].y, -m_data.fDepth);
			evVertex(evVertex2Ds[3].x, evVertex2Ds[3].y, -m_data.fDepth);
			}
		} // is 3D
#endif // changed
}

// =============================================================================
// Find the evVertex2D of intersection of two lines.
// The two lines are specified by n1-n2 (=line 1) and m1-m2 (=line 2).
// 
// If the two lines do have an intersection evVertex2D, pISect will be set
// to this value, otherwise pISect is uninitialized by Intersect().
//
// Returnvalue:
//	true ... the intersection evVertex2D was computed successfully.
//	false... the lines don't intersect.

bool CGraph::Intersect(const evVertex2D &n1, const evVertex2D &n2, const evVertex2D &m1, const evVertex2D &m2, evVertex2D *pISect)
{
	// Coefficients of line eqns.

	// Compute a1, b1, c1, where line joining evVertex2Ds 1 and 2
	// is "a1 x + b1 y + c1 = 0".

	double a1 = double(n2.y) - double(n1.y);
	double b1 = double(n1.x) - double(n2.x);
	double c1 = double(n2.x) * double(n1.y) - double(n1.x) * double(n2.y);

	double sgn1, sgn2;	// 'Sign' values

	sgn1 = a1 * double(m1.x) + b1 * double(m1.y) + c1;
	sgn2 = a1 * double(m2.x) + b1 * double(m2.y) + c1;

	if (sgn1 == 0. && sgn2 == 0.) {
		// does not intersect!
		return false;
	}

	// Coefficients of line eqns.
	double a2 = double(m2.y) - double(m1.y);
	double b2 = double(m1.x) - double(m2.x);
	double c2 = double(m2.x) * double(m1.y) - double(m1.x) * double(m2.y);

	sgn1 = a2 * n1.x + b2 * n1.y + c2;
	sgn2 = a2 * n2.x + b2 * n2.y + c2;


	if (sgn1 == 0. && sgn2 == 0.) {
		// does not intersect
		return false;
	}

	// Line segments intersect: compute intersection evVertex2D.

	double denom = a1 * b2 - a2 * b1;

	if (denom == 0.) {
		// is collinear
		return false;
	}

/*
	// *** changed by jms, 20.09.1999 ***

	double offset = denom < 0. ? - denom / 2. : denom / 2.;

	double num = b1 * c2 - b2 * c1;
	pISect->x = (num < 0. ? num - offset : num + offset) / denom;

	num = a2 * c1 - a1 * c2;
	pISect->y = (num < 0. ? num - offset : num + offset) / denom;
*/
	pISect->x = (b1 * c2 - b2 * c1) / denom;
	pISect->y = (a2 * c1 - a1 * c2) / denom;

	return true;
}

// =============================================================================
// InitDraw
//
// Returnvalue:
//	true ... successfully initialized the index parameters
//	false... there are no segments to be drawn.

bool CGraph::InitDraw()
{
#ifdef SHOW_SIZE_0
	if (m_data.fLineStart >= m_data.fLineEnd)
		m_data.fLineEnd = m_data.fLineStart + 0.001;
#else
	if (m_data.fLineStart >= m_data.fLineEnd)
		return false;
#endif
	m_pptAux[0] = m_pptAux[1] = NULL;
	m_fFirstSegLenFactor = m_fLastSegLenFactor = 1.0;
	m_iIndexFirst = 0;

	int i = 0;
	for ( ; i<MAX_LINEevVertex2DS; i++) {
		// interrupt if two evVertex2Ds are *not set*
		if (m_data.evVertex2Ds[i].x == NOT_SET && m_data.evVertex2Ds[i].y == NOT_SET)
			if (i<MAX_LINEevVertex2DS-1 && m_data.evVertex2Ds[i+1].x == NOT_SET && m_data.evVertex2Ds[i+1].y == NOT_SET)
				break;

		// find *starting index*
		if (m_data.evVertex2Ds[i].x < m_data.fLineStart)
			m_iIndexFirst ++;

		// find *ending index*
		if (m_data.evVertex2Ds[i].x > m_data.fLineEnd)
			break;
	}
	m_iIndexLast = i - 1;

	// -------------------------------------------------------------------------------------------
	// if starting index / ending index is different from 'm_data.fLineStart' / 'm_data.fLineEnd',
	// we need to interpolate, to meet the requested starting/ending value ...

	if (m_iIndexFirst &&
		m_data.evVertex2Ds[m_iIndexFirst].x != m_data.fLineStart &&
		m_data.evVertex2Ds[m_iIndexFirst].x > m_data.evVertex2Ds[m_iIndexFirst-1].x) {

		// interpolate
		m_iIndexFirst --;
		evVertex2D p1 = m_data.evVertex2Ds[m_iIndexFirst];
		evVertex2D p2 = m_data.evVertex2Ds[m_iIndexFirst + 1];

		m_fFirstSegLenFactor = (m_data.fLineStart-p1.x) / (p2.x-p1.x);
		if (m_data.iInterpolateStartEnd) {
			if (m_iIndexFirst > 0)
				m_pptAux[0] = m_data.evVertex2Ds + m_iIndexFirst - 1;
		} else {
			m_data.evVertex2Ds[m_iIndexFirst].y = p2.y - ((p2.x - m_data.fLineStart) / (p2.x - p1.x)) * (p2.y - p1.y);
			m_data.evVertex2Ds[m_iIndexFirst].x = m_data.fLineStart;
		}
	} else {
		if (m_data.iInterpolateStartEnd && m_iIndexFirst > 0)
			m_pptAux[0] = m_data.evVertex2Ds + m_iIndexFirst - 1;
	}

	if (m_iIndexLast < MAX_LINEevVertex2DS-1 &&
		m_data.evVertex2Ds[m_iIndexLast].x != m_data.fLineEnd &&
		m_data.evVertex2Ds[m_iIndexLast].x < m_data.evVertex2Ds[m_iIndexLast+1].x) {
		// interpolate
		m_iIndexLast ++;
		evVertex2D p1 = m_data.evVertex2Ds[m_iIndexLast - 1];
		evVertex2D p2 = m_data.evVertex2Ds[m_iIndexLast];

		if (m_data.iInterpolateStartEnd) {
			m_fLastSegLenFactor = (p2.x-m_data.fLineEnd) / (p2.x-p1.x);
			if (m_iIndexLast + 1 < MAX_LINEevVertex2DS && (m_data.evVertex2Ds[m_iIndexLast + 1].x != NOT_SET || m_data.evVertex2Ds[m_iIndexLast + 1].y != NOT_SET))
				m_pptAux[1] = m_data.evVertex2Ds + m_iIndexLast + 1;

			if (m_iIndexFirst+1 == m_iIndexLast && m_fFirstSegLenFactor < 1.0) {

				evVertex3D ptTmp(evVertex3D(p1)-evVertex3D(p2));
				ptTmp *= (1.0-m_fFirstSegLenFactor);
				ptTmp += evVertex3D(p2);
				m_fLastSegLenFactor = (p2.x-m_data.fLineEnd) / (p2.x-ptTmp.x);
			}

		} else {
			m_data.evVertex2Ds[m_iIndexLast].y = p2.y - ((p2.x - m_data.fLineEnd) / (p2.x - p1.x)) * (p2.y - p1.y);
			m_data.evVertex2Ds[m_iIndexLast].x = m_data.fLineEnd;
		}
	} else {
		if (m_data.iInterpolateStartEnd && m_iIndexLast + 1 < MAX_LINEevVertex2DS &&
			(m_data.evVertex2Ds[m_iIndexLast + 1].x != NOT_SET || m_data.evVertex2Ds[m_iIndexLast + 1].y != NOT_SET))
			m_pptAux[1] = m_data.evVertex2Ds + m_iIndexLast + 1;
	}

	// return true if segments are to draw, otherwise false!
	return m_iIndexLast - m_iIndexFirst > 0;
}

// =============================================================================
// Start marcs the begin of a new geometry object ...
// (must be called befor any other geometry building functions)

void CGraph::Start()
{
#ifdef SUPPORT_3D
	evNewGeom ("GRAPH", EV_TRIANGLE_MESH, true, true, m_data.iUseVertexColor != 0);
#else
	evNewGeom ("GRAPH", EV_TRIANGLE_MESH, false, true, m_data.iUseVertexColor != 0);
	evNormal (0., 0., 1.);
#endif
}

// =============================================================================
// End finalizes a geometry object ...
// (must be drawn, after the geometry was build)

void CGraph::End()
{
	evEndGeom();
}
