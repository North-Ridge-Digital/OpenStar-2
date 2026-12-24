/*
	This plugin calculates an icosahedron.
*/

#include <evCommon.h>
#include <evGeom.h>
#include <stdio.h>
#include <math.h>

static char* PLUGIN_NAME = "Icosahedron";

struct PLUGIN_DATA
{
    int smooth; // defines style of icosahedron (wether smooth or hard edges)
	int depth; // depth of subdivision of triangles
	int tessel; // tesselation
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

const int size=70; // multiply each vector by size
bool tosmo; // if image should be smooth
int trisize; // triangle size

float calcu(float z,float x) // calculate the textcoords for u
{
	float a;

	if (x==0) {
	  if (z<0) a=.75; else a=.25;
	} else {
	  a=atan(z/x)*.159154943;
	  if (x<0) {
	    if (z<0) a=1-a; else { if (z>0) a=-a; else a=0; }
	  } else {
	    if (z<0) a=.5-a; else { if (z>0) a=.5-a; else a=.5; }
	  }  
	}
	return(a);
}

float calcv(float y,float x) // calculate the textcoords for v
{
	float a;

	if (x==0) {
	  if (y<0) return(0); else return(1);
	}
	a=atan(y/x)*.318309886;
	if (x<0) a=-a;
	return(a+.5);

}

PLUGINFUNC void PLUGIN_INIT()
{
	evRegisterPlugin(PLUGIN_NAME);
	evRegisterParameterBool("smooth","Smooth",true);
	evRegisterParameterInt("depth","Depth",0,0,4);

	const char *testr[4]={"High","Middle","Low",NULL};
	evRegisterParameterRadio("tessel","Tesselation",2,testr);
}

/*=========================================================================

  PLUGIN_NEW_GEOM

  this function is called if the user wants to create a new object
  of this type.

=========================================================================*/

void normalize(float *v)
{
	float d=sqrt(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);
	if (d!=0) {
	  v[0]/=d;
	  v[1]/=d;
	  v[2]/=d;
	}
}

void sumvect(float *v1, float *v2, float *v3, float *out)
{
	int i;
	for (i=0;i<3;i++) {
	  out[i]=v1[i]+v2[i]+v3[i];
	}
	normalize(out);
}

bool shortlen(float *v1, float *v2, float *v3) // checks if triangle is smaller than trisize
{
	float vl[3][3];
	float f;
	int i;

	for (i=0;i<3;i++) { // outline vectors
	  vl[0][i]=v1[i]-v2[i];
	  vl[1][i]=v2[i]-v3[i];
	  vl[2][i]=v3[i]-v1[i];
	}
	f=0;
	for (i=0;i<3;i++) {
	  f+=sqrt(vl[i][0]*vl[i][0]+vl[i][1]*vl[i][1]+vl[i][2]*vl[i][2]);
	}
	return((f*size)<trisize);
}

void sendvertex(float f1,float f2,float f3, bool start)
{
	float f,ff;

	f=calcu(f3,f1);
	if (f==0) {
	  if (start) f=1; else f=0;
	}
	ff=calcv(f2,sqrt(f1*f1+f3*f3));
    evTexCoord(f,ff);
	evVertex(f1,f2,f3);
}

void buildtriangle(float *v1, float *v2, float *v3, float *norm, bool checkst)
{
	float v12[3],v23[3],v31[3];
	int i;
	bool startflag;

	if (!shortlen(v1,v2,v3)) { // triangle not small enough? -> cut it into pieces *g*
	  for (i=0;i<3;i++) {
	    v12[i]=(v2[i]+v1[i])/2;
	    v23[i]=(v3[i]+v2[i])/2;
	    v31[i]=(v1[i]+v3[i])/2;
	  }
	  buildtriangle(v1,v12,v31,norm,true);
	  buildtriangle(v2,v23,v12,norm,true);
	  buildtriangle(v3,v31,v23,norm,true);
	  buildtriangle(v12,v23,v31,norm,true);
	  return;
	}

	if (checkst) {
	  // check if triangle is at start (u=0) or end (u=1) of texture
	  // count nr of vertices on start line
	  i=0;
	  if ((v1[2]==0)&&(v1[0]<=0)) i++;
	  if ((v2[2]==0)&&(v2[0]<=0)) i++;
	  if ((v3[2]==0)&&(v3[0]<=0)) i++;
	  if (i==1) { // one vertex? -> cut triangle
	    if ((v1[2]==0)&&(v1[0]<=0)) {
	      for (i=0;i<3;i++) v23[i]=(v2[i]+v3[i])/2;
		  buildtriangle(v2,v23,v1,norm,false);
		  buildtriangle(v23,v3,v1,norm,false);
	      return;
		}
	    if ((v2[2]==0)&&(v2[0]<=0)) {
	      for (i=0;i<3;i++) v31[i]=(v3[i]+v1[i])/2;
		  buildtriangle(v3,v31,v2,norm,false);
		  buildtriangle(v31,v1,v2,norm,false);
	      return;
		} 
	    if ((v3[2]==0)&&(v3[0]<=0)) {
	      for (i=0;i<3;i++) v12[i]=(v1[i]+v2[i])/2;
		  buildtriangle(v1,v12,v3,norm,false);
		  buildtriangle(v12,v2,v3,norm,false);
	      return;
		}
	  } 
	} 
	startflag=(v1[2]+v2[2]+v3[2]<0); // else set the flag to indicate wether triangle is at start or end of texture

	// build the triangle
    evNewMesh(EV_TRIANGLE_MESH);
	if (!tosmo) {
	  evNormalP(v1);
	  sendvertex(v1[0]*size,v1[1]*size,v1[2]*size,startflag);
	  evNormalP(v2);
	  sendvertex(v2[0]*size,v2[1]*size,v2[2]*size,startflag);
	  evNormalP(v3);
	  sendvertex(v3[0]*size,v3[1]*size,v3[2]*size,startflag);
	} else {
	  evNormalP(norm);
	  sendvertex(v1[0]*size,v1[1]*size,v1[2]*size,startflag);
	  sendvertex(v2[0]*size,v2[1]*size,v2[2]*size,startflag);
	  sendvertex(v3[0]*size,v3[1]*size,v3[2]*size,startflag);
	}
}

void drawtriangle(float *v1, float *v2, float *v3)
{
	float norm[3];

	if (tosmo) { // smooth 
  	  sumvect(v1,v2,v3,norm);
	  buildtriangle(v1,v2,v3,norm,true);
	} else buildtriangle(v1,v2,v3,NULL,true);
}

void subdivide(float *v1, float *v2, float *v3, long depth)
{
	float v12[3],v23[3],v31[3];
	int i;
	float fact;

	if (depth==0) {
	  drawtriangle(v1,v2,v3);
	  return;
	}
	for (i=0;i<3;i++) {
	  v12[i]=v1[i]+v2[i];
	  v23[i]=v2[i]+v3[i];
	  v31[i]=v3[i]+v1[i];
	}
    normalize(v12);
	normalize(v23);
	normalize(v31);
	subdivide(v1,v12,v31,depth-1);
	subdivide(v2,v23,v12,depth-1);
	subdivide(v3,v31,v23,depth-1);
	subdivide(v12,v23,v31,depth-1);
}

PLUGINFUNC void PLUGIN_NEW_GEOM(void *dataptr, int LOD)
{
	// build an icosahedron (see OpenGL Programming Guide, p.56-62, modified)

	struct PLUGIN_DATA* data = (struct PLUGIN_DATA*)dataptr;

	int i;
	// constants needed to build the icosahedron
	const float X=.525731112119133606;
	const float Z=.850650808352039932;
	// vertices of the icosahedron
	static float IcoVert[12][3]={
	  {-X,0., Z},{ X,0., Z},{-X,0.,-Z},{ X,0.,-Z},
	  {0., Z, X},{0., Z,-X},{0.,-Z, X},{0.,-Z,-X},
	  { Z, X,0.},{-Z, X,0.},{ Z,-X,0.},{-Z,-X,0.}
	};
	// indices defining how to link the vertices
	static int IcoIndx[20][3]={
	  { 1, 4, 0},{ 4, 9, 0},{ 4, 5, 9},{ 8, 5, 4},{ 1, 8, 4}, 
	  { 1,10, 8},{10, 3, 8},{ 8, 3, 5},{ 3, 2, 5},{ 3, 7, 2},
	  { 3,10, 7},{10, 6, 7},{ 6,11, 7},{ 6, 0,11},{ 6, 1, 0},
	  {10, 1, 6},{11, 0, 9},{ 2,11, 9},{ 5, 2, 9},{11, 2, 7} 
	};
	static int trisizes[8]={7,14,27,53,106,211,412,412};
	static int tesslevel[3]={2,4,8};

	// new geometry
	evNewGeom("ICOSAHEDRON",EV_TRIANGLE_MESH,true,true,false);
	tosmo=(data->smooth==0);
	trisize=trisizes[LOD]*tesslevel[data->tessel];

	// build
	for (i=0;i<20;i++) {
	  subdivide(&IcoVert[IcoIndx[i][0]][0],&IcoVert[IcoIndx[i][1]][0],&IcoVert[IcoIndx[i][2]][0],data->depth);
	}
	evEndGeom();
}
