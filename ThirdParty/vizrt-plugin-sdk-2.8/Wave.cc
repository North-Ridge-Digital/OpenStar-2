/* 
	Everest Ripple Effect Plugin

	This plugin generates a ripple effect.

	(c) 1999 PEAK Software Technologies GmbH
	Author:  Michael Mittner   mm@peak.co.at
	Date:    21.10.1999            v1.0 beta
  ---------------------------------------------------------------------------------

  ATTENTION: If you're not working for PEAK Software Technologies or an allied company, and you read this source code,
  the following side-effects will occur to you:
    * shizophrenism
	* loss of sexual interest
	* you'll be drive-by-shooted by the Peak Guerillas

*/

// -=+=- definitions --------------------------------------------------------------------------------------------------------------------

#include <evCommon.h>
#include <evObjects.h>
#include <evGeom.h>
#include "Misc.h"
#include <stdio.h>
#include <string.h>
#include <malloc.h>

#define PI 3.14159265359 // defines pi
#define TABLEN 1024

static char *PLUGIN_NAME = "Wave";

struct PLUGIN_DATA // struct of data needed
  {
    // -- parameters -----
	int pdSizeX;		// size in X direction
	int pdSizeY;		// size in Y direction
	float pdTessel;		// tesselation
	int pdGeom;			// defines geometry (radial or linear?)
	float pdAmp;		// amplitude
	float pdLen;		// length of wave
	float pdOffs;		// offset
	float pdStretchX;	// stretch in x direction
	float pdStretchY;	// stretch in y direction
	int pdCentX;		// center point x coordinate (if mode==radial)
	int pdCentY;		// center point y coordinate (if mode==radial)
	float pdAng;		// angle (if mode==linear)
	int pdDamping;		// wether damping is off, linear or logarithmic
	int pdDampLen;		// damping length
	int pdInverse;		// to inverse wave form
	int pdEnableEg;		// enables eg mode
	int pdViewEg;		// to view eg
	char* eg1;			// upper eg
	char* eg2;			// lower eg
	char* result;		// result of eg calc (gui interaction)
	float pdTime;		// time

	// -- data for precalculation -----
	int acsize;			// actual size of 1-dim fields (normals angle/egs/waveform/precalc)
	int xysize;			// actual size of 2-dim fields (normals xy/reference matrix/texture coordinates)
	float time;			// the actual time
	float *wavep;		// pointer to waveform
	float *normp;		// pointer to normals (xy)
	float *anglp;		// pointer to angles (needed for normals)
	float *texcp;		// pointer to texture coordinates
	float *refmp;		// pointer to reference matrix
	float *sintp;		// pointer to sine table
	float *costp;		// pointer to cosine table
	float *hgtcalcp;	// pointer to structure for speeding up calculation of z values
	float *angcalcp;	// pointer to structure for speeding up calculation of angle values

	// -- control data ---
	bool pauseplugin;	// pauses the complete plugin (needed to transfer eg data and if error occured)
	int numx, numy;		// how many rectangles in x and y direction?
	bool resetmem;		// flags for precalc()
	bool calcwave;
	bool calctexc;
	bool calcmatr;
	bool calctab;
	bool calceg;
	float Tessel;		// tesselation
	float TessX;
	float TessY;
	float periodlen;	// length of one period (to enable loop when eg is disabled)

	// -- egs -----
	int eg_upnum;		// number of points (upper)
	int eg_lonum;		// number of points (lower)
	float *eg_upper;	// pointer to first point of upper eg
	float *eg_lower;	// pointer to first point of lower eg
	float *eg_updata;	// saves upper eg curve
	float *eg_lodata;	// saves lower eg curve
  };
  
struct PLUGIN_DATA* data;

// -=+=- definitions --------------------------------------------------------------------------------------------------------------------

void ripple_error(void *dataptr, char *msg);



// -=+=- vector calculation -------------------------------------------------------------------------------------------------------------

inline void normalize(float *f) // [normalizes a 2d vector]
  {
	float l = sqrt(f[0] * f[0] + f[1] * f[1]);
	if (l != 0)
	{
	  f[0] /= l;
	  f[1] /= l;
	}
  }



// -=+=- precalculation -----------------------------------------------------------------------------------------------------------------

int parse_eg_data(void *dataptr) // [parses eg strings] <returns: length of eg curves>
  {
	float df, d1;
	int upmaxx, lomaxx;

	data = (struct PLUGIN_DATA*)dataptr;

	if (!data->pdEnableEg) // eg disabled -> return damping length as size value
	  {
		if (data->eg_upper != NULL)
		  {
		    delete [] data->eg_upper;
			data->eg_upper = NULL;
		  }

		if (data->eg_lower != NULL)
		  {
		    delete [] data->eg_lower;
			data->eg_lower = NULL;
		  }

	    return 0;
	  }

	// upper eg
	// count number of blanks
	int idx = 0;
	int idx2 = 0;

	while (data->eg1[idx] != 0)
	  {
		if (data->eg1[idx] == 32) idx2++;
		idx++;
	  }

	// allocate memory for eg list
	if (data->eg_upper != NULL) delete [] data->eg_upper;
	data->eg_upper = new float [idx2 + 5];
	// insert point (0|0)
	data->eg_upper[0] = 0;
	data->eg_upper[1] = 0;
	idx = 2;

	// duplicate string and initiate token search

	if (data->eg1 == NULL) // no data
	  {
	    ripple_error(dataptr, "Plugin Ripple: Missing eg data (upper)");
		return 0;
	  }

	char *works = NULL;
	char *sp = NULL;
	works = strdup(data->eg1);
	sp = strtok(works, " ");

	// work through whole string
	while (sp != NULL)
	  {
	    df = atof(sp); // conv x to float
		sp = strtok(NULL, " "); // read y

		if ((df <= data->eg_upper[idx - 2]) || (sp == NULL)) // wrong x or missing y value
		  {
            free(works);
			ripple_error(dataptr, "Plugin Ripple: Corrupt eg data (upper)");
			return 0;
		  }

		d1 = atof(sp); // conv y to float
		data->eg_upper[idx++] = df; // store x
		data->eg_upper[idx++] = d1 / 100; // store y
		sp = strtok(NULL, " "); // read x
	  }

	// number of points
	data->eg_upnum = idx;

	// find length of ripple
	upmaxx = int(data->eg_upper[idx - 2]) + 1;

	// upper eg finished - clear temporary data
	free(works);
	works = NULL;

	// lower eg
	// count number of blanks
	idx = 0;
	idx2 = 0;
	while (data->eg2[idx] != 0)
	  {
	    if (data->eg2[idx] == 32) idx2++;
		idx++;
	  }

	// allocate memory for eg list
	if (data->eg_lower != NULL) delete [] data->eg_lower;
	data->eg_lower = new float [idx2 + 5];

	// insert point (0|0)
	data->eg_lower[0] = 0;
	data->eg_lower[1] = 0;
	idx = 2;

	// duplicate and initiate token search

	if (data->eg2 == NULL) // no data
	  {
		ripple_error(dataptr, "Plugin Ripple: Missing eg data (lower)");
		return 0;
	  }

	works = strdup(data->eg2);
	sp = strtok(works, " ");

	// work through whole string
	while (sp != NULL)
	  {
		df = atof(sp); // conv x to float
		sp = strtok(NULL, " "); // read y

		if ((df <= data->eg_lower[idx - 2]) || (sp == NULL)) // wrong x or missing y value
		  {
			free(works);
			ripple_error(dataptr, "Plugin Ripple: Corrupt eg data (lower)");
			return 0;
		  }

		d1 = atof(sp); // conv y to float
		data->eg_lower[idx++] = df; // store x
		data->eg_lower[idx++] = fabs(d1) / 100; // store y
		sp = strtok(NULL, " "); // read x
	  }

	// number of points
	data->eg_lonum = idx;

	// find length of ripple
	lomaxx = int(data->eg_lower[idx - 2]) + 1;

	// calc data->acsize and complete eg
	if (upmaxx > lomaxx) // upper eg is longer
	  {
	    data->eg_lower[data->eg_lonum++] = upmaxx - 1;
	    data->eg_lower[data->eg_lonum++] = 0;
	  }
	else
	if (lomaxx > upmaxx)
	  {
	    data->eg_upper[data->eg_upnum++] = lomaxx - 1;
	    data->eg_upper[data->eg_upnum++] = 0;
	  }

	// lower eg finished - clear temporary data
	free(works);

	if (upmaxx > lomaxx) return upmaxx; else return lomaxx;
  }

void precalc(void *dataptr) // [precalculates all tables and matrices]
  {
	register int i, k;
	int idx, idx2;
	register float df, d1;
	float l;
	float tsin, tcos;
	int eg_upidx, eg_loidx, eg_nxupx, eg_nxlox;
	float eg_upval, eg_loval, eg_upfac, eg_lofac;
	int inverse_fac;
 
	data = (struct PLUGIN_DATA*)dataptr;

	if (data->pauseplugin) return;

	// -- tables -----
	if (data->calctab)
	  {
	    for (i = 0; i < TABLEN; i++)
	      {
			data->sintp[i] = sin(float(i) * 2 * PI / TABLEN); // calc sine table
			data->costp[i] = cos(float(i) * 2 * PI / TABLEN); // calc cosine table
		  }

	    // finished -> clear flag
	    data->calctab = false;
	  }

	// -- texture coordinates -----
	if (data->calctexc)
	  {
		idx = 0;
	  
	    for (i = 0; i < data->numy + 1; i++)
		  for (k = 0; k < data->numx + 2; k++)
		    {
		      data->texcp[idx++] = float(k) / (data->numx + 1);
			  data->texcp[idx++] = float(i) / (data->numy + 1);
		    }

	    // clear flag
	    data->calctexc = false;
	  }

	// -- egs -----
	if (data->calceg)
	  {
		// get eg data
		if (data->pdEnableEg)
		  {
		    // get eg data
			parse_eg_data(dataptr);

			if (data->pauseplugin) return; // error

			// init eg vars
			eg_upidx = 0;
			eg_loidx = 0;
			eg_nxupx = data->eg_upper[2];
			eg_nxlox = data->eg_lower[2];
			eg_upval = data->eg_upper[1];
			eg_loval = data->eg_lower[1];
			eg_upfac = (data->eg_upper[3] - eg_upval) / eg_nxupx;
			eg_lofac = (data->eg_lower[3] - eg_loval) / eg_nxlox;

			// build eg data
			for (k = 0; k <= data->acsize; k++)
			  {
				if (k > eg_nxupx) // next point (upper)
				  {
					eg_upidx += 2;
					eg_nxupx = data->eg_upper[eg_upidx + 2];
					eg_upval = data->eg_upper[eg_upidx + 1];
					eg_upfac = (data->eg_upper[eg_upidx + 3] - eg_upval) / (eg_nxupx - k);
				  }

				if (k > eg_nxlox) // next point (lower)
				  {
					eg_loidx += 2;
					eg_nxlox = data->eg_lower[eg_loidx + 2];
					eg_loval = data->eg_lower[eg_loidx + 1];
					eg_lofac = (data->eg_lower[eg_loidx + 3] - eg_loval) / (eg_nxlox - k);
				  }

				data->eg_updata[k] = eg_upval; // store value
				data->eg_lodata[k] = eg_loval;
				eg_upval += eg_upfac; // calc next value
				eg_loval += eg_lofac;
			  }
		  }

		// finished -> clear/set flags
		data->calceg = false;
		data->calcwave = true; // new eg -> wave form has to be updated 
	  }

	// -- wave form/damping/angles for normal vectors/result output for gui -----
	if (data->calcwave)
	  {
		l = 1 / data->pdLen;

		for (k = 0; k <= data->acsize; k++)
		  {
			// indeces
			if (data->pdEnableEg)
			  {
				idx = int(((data->acsize - k) * l) * TABLEN / (2 * PI)); // eg
				d1 = k + int(data->pdTime) - data->acsize;
			  }
			else
			  {
				idx = int(((data->time + data->pdOffs / 10 + data->acsize - k) * l) * TABLEN / (2 * PI)); // no eg
				d1 = k;
			  }

			idx &= 0x3FF; // fit index into range

			// eg
			if (data->pdEnableEg)
			  {
				if (data->sintp[idx] > 0) df = data->eg_updata[data->acsize - k]; else df = data->eg_lodata[data->acsize - k];
			  }
			else df = 1;

			//damping
			if (data->pdDamping)
			  {
				if ((d1 >= 0) && (d1 <= data->pdDampLen)) switch (data->pdDamping) // inside range
				  {
					case 1: // linear damping
					  {
						df *= float(data->pdDampLen - d1) / data->pdDampLen;
						break;
					  }
					case 2: // logarithmic damping 1
					  {
						df *= 1 - log10((9 * d1 / data->pdDampLen) + 1);
						break;
					  }
					case 3: // logarithmic damping 2
					  {
						df *= log10((9 * float(data->pdDampLen - d1) / data->pdDampLen) + 1);
						break;
					  }
					default:
					  {
						break;
					  }
				  }
				else // outside range
				  {
				    df = 0;
				  }
			  }

			if (df < 0) df = 0;

			// store height into data->wavep[...]
			if (data->pdInverse) df = -df;
			d1 = df * data->pdAmp;
			data->wavep[k] = data->sintp[idx] * d1;

			d1 = atan(d1 / 20);

			if (idx <= (TABLEN / 2))
			  {
				idx = (idx >> 1) + (TABLEN / 8);
			  }
			else
			  {
				idx = ((TABLEN - idx) >> 1) + (TABLEN / 8);
			  }

			data->anglp[k] = (TABLEN / 4) + ((TABLEN / 4) - idx) * -d1;
	      }

		// create output string
		char tmpstr[5000];
		int sidx = 0;
		int tfidx; // used to scale 200 to data->acsize

		for (k = 0; k < 200; k++)
		  {
			tfidx = int (k * data->acsize / 200.);
			// indeces
			if (data->pdEnableEg)
			  {
				idx = int(((data->acsize - tfidx) * l) * TABLEN / (2 * PI)); // eg
//				d1 = k + int(data->pdTime) - data->acsize;
			  }
			else
			  {
				idx = int(((data->time + data->pdOffs / 10 + data->acsize - tfidx) * l) * TABLEN / (2 * PI)); // no eg
//				d1 = k;
			  }

			idx &= 0x3FF; // fit index into range

			// eg
			if (data->pdEnableEg)
			  {
				if (data->sintp[idx] > 0) df = data->eg_updata[data->acsize - tfidx]; else df = data->eg_lodata[data->acsize - tfidx];
			  }

			else df = 1;
			
			df *= data->pdAmp;

			sidx += sprintf(tmpstr + sidx, " %3.1f %3.1f", ((199 - k) * data->acsize / 200.0), data->sintp [idx] * df);
		  }

		strcpy(data->result, tmpstr); 
	
		// finished -> clear flag
		data->calcwave = false; 
	}

	// -- reference matrix/normal vectors (x/y component) -----
	if (data->calcmatr)
	  {
		int sx2 = data->pdSizeX / 2.0 + data->TessX;
		int sy2 = data->pdSizeY / 2.0;

		idx = 0;
		idx2 = 0;

		if (data->pdInverse) inverse_fac = -1; else inverse_fac = 1;

		if (!data->pdGeom) // radial waves
		  {
			for (i = 0; i <= data->numy; i++)
			  {
				d1 = (i * data->TessY - sy2 - data->pdCentY) * data->pdStretchY / 100;

				for (k = 0; k <= data->numx + 1; k++)
				  { 
					// distance (x,y)->reference point
					df = (k * data->TessX - sx2 - data->pdCentX) * data->pdStretchX / 100;
					l = sqrt(df * df + d1 * d1);

					data->refmp[idx++] = l;

					// normals
					data->normp[idx2++] = inverse_fac * df / l;
					data->normp[idx2++] = inverse_fac * d1 / l;
				  }
			  }
		  }
		else // linear waves
		  {
			tsin = sin(data->pdAng * 2 * PI / 360);
			tcos = cos(data->pdAng * 2 * PI / 360);

			for (i = 0; i <= data->numy; i++)
			  for (k = 0; k <= data->numx + 1; k++)
				{
				  // distance (x,y)->reference point
				  data->refmp[idx++] = fabs(tcos * (data->pdCentY + sy2 - i * data->TessY) -
				    tsin * (data->pdCentX + sx2 - k * data->TessX));

				  // normals
				  if (l > 0)
					{
					  data->normp[idx2++] = inverse_fac * tsin;
					  data->normp[idx2++] = inverse_fac * tcos;
					}
				  else
					{
					  if (l < 0)
						{
						  data->normp[idx2++] = inverse_fac * -tsin;
						  data->normp[idx2++] = inverse_fac * -tcos;
						}
					  else
						{ // l == 0
						  data->normp[idx2++] = 0;
						  data->normp[idx2++] = 0;
						}
					}
				}
		  }

		data->calcmatr = false;
	  }
    }



// -=+=- memory/initialization ----------------------------------------------------------------------------------------------------------

void clear_all(void *dataptr) // [clears whole memory]
  {
	data = (struct PLUGIN_DATA*)dataptr;

    // clear pointers
	if (data->wavep != NULL)     delete [] data->wavep;
	if (data->normp != NULL)     delete [] data->normp;
	if (data->anglp != NULL)     delete [] data->anglp;
	if (data->texcp != NULL)     delete [] data->texcp;
	if (data->refmp != NULL)     delete [] data->refmp;
	if (data->sintp != NULL)     delete [] data->sintp;
	if (data->costp != NULL)     delete [] data->costp;
	if (data->hgtcalcp != NULL)  delete [] data->hgtcalcp;
	if (data->angcalcp != NULL)  delete [] data->angcalcp;
	if (data->eg_upper != NULL)  delete [] data->eg_upper;
	if (data->eg_lower != NULL)  delete [] data->eg_lower;
	if (data->eg_updata != NULL) delete [] data->eg_updata;
	if (data->eg_lodata != NULL) delete [] data->eg_lodata;

	// nullem
	data->wavep     = NULL;
	data->normp     = NULL;
	data->anglp     = NULL;
	data->texcp     = NULL;
	data->refmp     = NULL;
	data->sintp     = NULL;
	data->costp     = NULL;
	data->hgtcalcp  = NULL;
	data->angcalcp  = NULL;
	data->eg_upper  = NULL;
	data->eg_lower  = NULL;
	data->eg_updata = NULL;
	data->eg_lodata = NULL;

	// reset size indicators
	data->acsize = 0;
	data->xysize = 0;
  }

int prepmem(void *dataptr) // [checks and if necessary prepares memory] <returns: 1 if failed, 0 if ok>
  {
    data = (struct PLUGIN_DATA*)dataptr;

	// -- init this function -----

	// tesselation and number of squares (x/y)
	data->Tessel = sqrt(data->pdSizeX * data->pdSizeX + data->pdSizeY * data->pdSizeY) / data->pdTessel;

	data->numx = int(data->pdSizeX / data->Tessel);
	data->numy = int(data->pdSizeY / data->Tessel);

	data->TessX = data->pdSizeX / float(data->numx);
	data->TessY = data->pdSizeY / float(data->numy);

	// length of period (if eg is disabled)
	data->periodlen = 4 * PI * data->pdLen;
	while (data->periodlen < data->pdDampLen) data->periodlen += data->periodlen;

	// the actual time (also needed if eg is disabled)
	data->time = data->pdTime;

	if (data->resetmem)
	  {
	    clear_all(dataptr);
	    data->resetmem = false;
	  }

	data->pauseplugin = false;

	int dim2size = (data->numx + 2) * (data->numy + 1) + 1; // gather sizes and lengths
	int dim1size = (!data->pdEnableEg) ? (data->periodlen + 3) : (parse_eg_data(dataptr));

	if (data->pauseplugin) return 1; // error in eg data

	// set up memory
	if (data->xysize != dim2size) // rebuild 2-dim fields
	  {
		if (data->normp != NULL)    delete [] data->normp;
		if (data->refmp != NULL)    delete [] data->refmp;
		if (data->texcp != NULL)    delete [] data->texcp;
		if (data->hgtcalcp != NULL) delete [] data->hgtcalcp;
		if (data->angcalcp != NULL) delete [] data->angcalcp;

		data->normp    = new float [dim2size << 1];
		data->refmp    = new float [dim2size];
		data->texcp    = new float [dim2size << 1];
		data->hgtcalcp = new float [dim2size];
		data->angcalcp = new float [dim2size];

		data->xysize = dim2size;
		data->calctexc = true;
		data->calcmatr = true;
	  }

	if (data->acsize != dim1size) // rebuild 1-dim fields
	  {
		if (data->anglp != NULL)     delete [] data->anglp;
		if (data->wavep != NULL)     delete [] data->wavep;
		if (data->eg_updata != NULL) delete [] data->eg_updata;
		if (data->eg_lodata != NULL) delete [] data->eg_lodata;

		data->anglp = new float [dim1size + 2];
		data->wavep = new float [dim1size + 2];

		if (data->pdEnableEg) // check eg
		  {
			data->eg_updata = new float [dim1size + 2];
			data->eg_lodata = new float [dim1size + 2];
			data->calceg = true;
		  }
		else
		  {
			data->eg_updata = NULL;
			data->eg_lodata = NULL;
		  }

		data->acsize = dim1size;
		data->calcwave = true;
	  }

	if (data->sintp == NULL)
	  {
		data->sintp = new float [TABLEN]; // tables
		data->calctab = true;
	  }

	if (data->costp == NULL)
	  {
		data->costp = new float [TABLEN];
		data->calctab = true;
	  }

	return 0;
  }

int init_me(void *dataptr) // [inits the plugin] <returns: 1 if failed, 0 if ok>
  {
	data = (struct PLUGIN_DATA*)dataptr;

	data->resetmem = true;

	// -- prepare memory -----
	if (prepmem(dataptr))
	  {
	    ripple_error(dataptr, "Plugin Ripple: Can't initialize");
	    return 1; // don't init if error has occured
	  }

	// -- set up all precalculated data -----
	data->pauseplugin = false;
	data->calctab = true;
	data->calctexc = true;
	data->calcwave = true;
	data->calcmatr = true;
    data->calceg = true;

	precalc(dataptr);

	data->resetmem = false;

	return 0;
  }

void ripple_error(void *dataptr, char *msg)
  {
	data = (struct PLUGIN_DATA*)dataptr;

    data->pauseplugin = true;
	clear_all(dataptr);
	GUI_COMMANDS::send_error_msg(msg);
  }



// -=+=- geometry builder ---------------------------------------------------------------------------------------------------------------

inline float gethgt(int dist, float fdist) // [interpolates correct value out of data->wavep[...]] <returns: heigth value>
  {
	register float f1 = data->wavep[dist];
	return f1 + (data->wavep[dist + 1] - f1) * (fdist - dist);
  }

inline float getang(int dist, float fdist) // [interpolates correct value out of data->anglp[...]] <returns: angle value>
  {
	register float f1 = data->anglp[dist];
	return f1 + (data->anglp[dist + 1] - f1) * (fdist - dist);
  }

void creategeom(void *dataptr) // [builds the geometry]
  {
    register int i, k, idx, idx1;
	register float f3;
	int helpi;
	float f4, f5;
	int sx2, sy2;
	float v[3];
	float df;

	data = (struct PLUGIN_DATA*)dataptr;

	// find correct time value
	data->time = data->pdTime;
	if (!data->pdEnableEg) while (data->time >= data->periodlen) data->time -= data->periodlen;	

	if ((data->pdDamping) || (!data->pdEnableEg)) // damping is on or eg off -> recalc wave form
	  {
		data->calcwave = true;
		precalc(dataptr);
	  }

	evNewGeom("Jack_The_Rippler", EV_TRIANGLE_MESH, true, true, false);

	 // -- show data curves -----
	if (data->pdViewEg)
	  {
	    int tfac = data->acsize / 200;

		if (data->pdEnableEg) // if eg is on: 3 curves (up/lo eg and wave) with position indicators
		  {
			// eg_updata
			evNewMesh(EV_TRIANGLE_STRIP);
			evNormal(0, 0, 1);
			for (k = 0; k <= data->acsize / tfac; k++)
			  {
				if (k == int((data->acsize - data->time + data->pdOffs / 10) / tfac))
				  {
					evVertex(int(data->acsize / (2 * tfac) - k), -10, data->eg_updata[data->acsize - k * tfac] * 10 + 100);
					evVertex(int(data->acsize / (2 * tfac) - k), -70, data->eg_updata[data->acsize - k * tfac] * 10 + 100);
				  }
				else
				  {
					evVertex(int(data->acsize / (2 * tfac) - k), -30, data->eg_updata[data->acsize - k * tfac] * 10 + 100);
					evVertex(int(data->acsize / (2 * tfac) - k), -50, data->eg_updata[data->acsize - k * tfac] * 10 + 100);
				  }
			  }

			//eg_lodata
			evNewMesh(EV_TRIANGLE_STRIP);
			evNormal(0, 0, 1);
			for (k = 0; k <= data->acsize / tfac; k++)
			  {
				if (k == int((data->acsize - data->time + data->pdOffs / 10) / tfac))
				  {
					evVertex(int(data->acsize / (2 * tfac) - k), -10, -data->eg_lodata[data->acsize - k * tfac] * 10 + 100);
					evVertex(int(data->acsize / (2 * tfac) - k), -70, -data->eg_lodata[data->acsize - k * tfac] * 10 + 100);
				  }
				else
				  {
					evVertex(int(data->acsize / (2 * tfac) - k), -30, -data->eg_lodata[data->acsize - k * tfac] * 10 + 100);
					evVertex(int(data->acsize / (2 * tfac) - k), -50, -data->eg_lodata[data->acsize - k * tfac] * 10 + 100);
				  }
			  }

			// wavep
			evNewMesh(EV_TRIANGLE_STRIP);
			evNormal(0, 0, 1);
			for (k = 0; k <= data->acsize / tfac; k++)
			  {
				if (k == int((data->acsize - data->time + data->pdOffs / 10) / tfac))
				  {
					evVertex(int(data->acsize / (2 * tfac) - k), 70, data->wavep[k * tfac] + 100);
					evVertex(int(data->acsize / (2 * tfac) - k), 10, data->wavep[k * tfac] + 100);
				  }
				else
				  {
					evVertex(int(data->acsize / (2 * tfac) - k), 50, data->wavep[k * tfac] + 100);
					evVertex(int(data->acsize / (2 * tfac) - k), 30, data->wavep[k * tfac] + 100);
				  }
			  }
		  }
		else // eg off: wave form without position indicators
		  {
			// wave
			evNewMesh(EV_TRIANGLE_STRIP);
			evNormal(0, 0, 1);
			for (k = 0; k <= data->acsize / tfac; k++)
			  {
				evVertex(int(-data->acsize / (2 * tfac) + k), 10, data->wavep[k * tfac] + 100);
				evVertex(int(-data->acsize / (2 * tfac) + k), -10, data->wavep[k * tfac] + 100);
			  }
		  }

	  }

	// needed to center geometry
	sx2 = (data->pdSizeX >> 1);
	sy2 = (data->pdSizeY >> 1);

	// -- first precalc all z and angle values ... -----

	idx = 0;
	for (i = 0; i <= data->numy; i++)
	  {
	    for (k = 0; k <= data->numx + 1; k++)
		  {
			if (data->pdEnableEg)
			  {
				f3 = (data->refmp[idx] + data->acsize - data->time + data->pdOffs / 10); // calc distance over time
			  }
			else
			  {
			    f3 = (data->refmp[idx]); // calc distance that fits into loop
				while (f3 >= data->periodlen) f3 -= data->periodlen;
			  }

			if ((f3 <= data->acsize) && (f3 >= 0)) // check if distance is outside range
			  {
				data->hgtcalcp[idx] = gethgt(int(f3), f3); // save point
				data->angcalcp[idx++] = getang(int(f3), f3);
			  }
			else
			  {
				data->hgtcalcp[idx] = 0; // create flat surface
				data->angcalcp[idx++] = TABLEN / 4;
			  }
		  }
	  }

	// -- ... and then build the geometry -----

	// init vars
	f4 = -sy2;

	idx = 0;
	idx1 = (data->numx << 1) + 4;

	for (i = 0; i < data->numy; i++)
	  {
	    f5 = f4;
	    f4 = (i + 1) * data->TessY - sy2;

	    evNewMesh(EV_TRIANGLE_STRIP);

	    for (k = 0; k <= data->numx; k++)
		  {
			f3 = k * data->TessX - sx2;

			evTexCoordP(&data->texcp[idx1]);

			helpi = int(data->angcalcp[(idx1 + 2) >> 1]);

			v[0] = data->normp[idx1++] * data->costp[helpi];
			v[1] = data->normp[idx1++] * data->costp[helpi];
			v[2] = data->sintp[helpi];

			evNormalP(&v[0]);

			evVertex(f3, f4, data->hgtcalcp[idx1 >> 1]);

			evTexCoordP(&data->texcp[idx]);

			helpi = int(data->angcalcp[(idx + 2) >> 1]);

			v[0] = data->normp[idx++] * data->costp[helpi];
			v[1] = data->normp[idx++] * data->costp[helpi];
			v[2] = data->sintp[helpi];

			evNormalP(&v[0]);

			evVertex(f3, f5, data->hgtcalcp[idx >> 1]);
		  }
	    idx += 2; // skip last x value
	    idx1 += 2;
	  }

	// done it ...
	evEndGeom();
  }



// -=+=- plugin interface functions -----------------------------------------------------------------------------------------------------

PLUGINFUNC void PLUGIN_INIT() // [initializes plugin at everest startup]
  {
	// register me
	evRegisterPlugin(PLUGIN_NAME);

	// register parameters
	const char *geomstr[] = {"     wave     ", "flag", NULL};
	const char *dampstr[] = {"off", " linear ", "log1", "log2", NULL};

	evRegisterParameterInt   ("sizex",  "size x",                     400, 1, 2048);											//00
	evRegisterParameterInt   ("sizey",  "size y",                     300, 1, 2048);											//01
	evRegisterParameterFloat ("tessel", "tesselation",                40, 1, 100);												//02
	evRegisterParameterRadio ("geom",   "geometry type",              0, geomstr);												//03
	evRegisterParameterFloat ("amp",    "amplitude",                  15, 0, 200);												//04
	evRegisterParameterFloat ("len",    "length",                     20, 1, 100);												//05
	evRegisterParameterFloat ("offs",   "offset",                     0, -20000, 20000);										//06
	evRegisterParameterFloat ("strx",   "strech x (wave mode)",		  100, 0.01, 1000);											//07
	evRegisterParameterFloat ("stry",   "strech y (wave mode)",		  100, 0.01, 1000);											//08
	evRegisterParameterInt   ("centx",  "reference point x",          0, -100000, 100000);										//09
	evRegisterParameterInt   ("centy",  "reference point y",          0, -100000, 100000);										//10
	evRegisterParameterFloat ("angle",  "angle (flag mode)",		  90, 0, 359.999);											//11
	evRegisterParameterRadio ("damp",   "damping mode",               0, dampstr);												//12
	evRegisterParameterInt   ("dampv",  "damping length",             1024, 1, 10000);											//13
	evRegisterParameterBool  ("inv",    "inverse wave form",          0);														//14
	evRegisterParameterBool  ("dis",    "envelope generator",         1);														//15
	evRegisterParameterBool  ("veg",    "view data",                  0);														//16
	evRegisterParameterString("eg1",    "eg1 (upper)",                "1 20 50 100 100 20 150 10", 20, 500, "-1234567890. ");	//17
	evRegisterParameterString("eg2",    "eg2 (lower)",                "1 -20 50 -100 100 -20 150 10", 20, 500, "-1234567890. ");	//18
	evRegisterParameterString("res",    "result",                     "10 -10 20 -20", 20, 5000, " ");							//19
	evRegisterParameterFloat ("time",   "time",                       0, 0, 10000000);											//20

	// register data
	evRegisterUserData(sizeof(int));	// 3 ints
	evRegisterUserData(sizeof(int));
	evRegisterUserData(sizeof(int));
	evRegisterUserData(sizeof(float));	// 1 float
	evRegisterUserData(sizeof(float*)); // 9 float*s
	evRegisterUserData(sizeof(float*));
	evRegisterUserData(sizeof(float*));
	evRegisterUserData(sizeof(float*));
	evRegisterUserData(sizeof(float*));
	evRegisterUserData(sizeof(float*));
	evRegisterUserData(sizeof(float*));
	evRegisterUserData(sizeof(float*));
	evRegisterUserData(sizeof(float*));
	evRegisterUserData(sizeof(int));	// 8 ints
	evRegisterUserData(sizeof(int));
	evRegisterUserData(sizeof(int));
	evRegisterUserData(sizeof(int));
	evRegisterUserData(sizeof(int));
	evRegisterUserData(sizeof(int));
	evRegisterUserData(sizeof(int));
	evRegisterUserData(sizeof(int));
	evRegisterUserData(sizeof(float));	// 4 floats
	evRegisterUserData(sizeof(float));
	evRegisterUserData(sizeof(float));
	evRegisterUserData(sizeof(float));
	evRegisterUserData(sizeof(int));	// 2 ints
	evRegisterUserData(sizeof(int));
	evRegisterUserData(sizeof(float*));	// 4 float*s
	evRegisterUserData(sizeof(float*));
	evRegisterUserData(sizeof(float*));
	evRegisterUserData(sizeof(float*));

	// register bttons
	evRegisterPushButton("init", "reinitialize", 1);
	evRegisterPushButton("debug", "debug error message", 2);
    
    // we do not want to use level of detail
    evRegisterUseLOD(false);
  }

PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *dataptr) // [initializes plugin functions]
  {
	data = (struct PLUGIN_DATA*)dataptr;

	data->wavep     = NULL;
	data->normp     = NULL;
	data->anglp     = NULL;
	data->texcp     = NULL;
	data->refmp     = NULL;
	data->sintp     = NULL;
	data->costp     = NULL;
	data->hgtcalcp  = NULL;
	data->angcalcp  = NULL;
	data->eg_upper  = NULL;
	data->eg_lower  = NULL;
	data->eg_updata = NULL;
	data->eg_lodata = NULL;

	// reset size indicators
	data->acsize = 0;
	data->xysize = 0;

	// init mem
	init_me(dataptr);
  }

PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *dataptr) // [uses hd space in a senseless way]
  {
  }

PLUGINFUNC void PLUGIN_NEW_GEOM(void *dataptr, int LOD) // [builds a new geometry]
  {
//    if (LOD) return; // avoid 6x calculation (level of detail is ignored anyway)

	data = (struct PLUGIN_DATA*)dataptr;

	if (data->pauseplugin) // build empty geometry
	  {
		evNewGeom("Jack_The_Rippler", EV_TRIANGLE_STRIP, false, false, false);
		evEndGeom();
		return;
	  }

	creategeom(dataptr);
  }

PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *dataptr, int par_number) // [reacts to changes of parameters]
  {
	data = (struct PLUGIN_DATA*)dataptr;

    if (data->pauseplugin && ((par_number !=17) || (par_number !=18))) return;

	switch (par_number)
	  {
	    case 2: case 5: case 15: // complete update
	      {
			data->resetmem = true;
			data->calcwave = true;
			data->calctexc = true;
			data->calcmatr = true;
			data->calceg   = true;
			break;
		  }
		case 0: case 1: // size changed -> matrix and texture coordinates update
	      {
			data->calctexc = true;
			data->calcmatr = true;
			break;
		  }
		case 3: case 7: case 8: case 9: case 10: case 11: // matrix update
	      {
			data->calcmatr = true;
			break;
		  }
		case 4: case 6: // waveform update
	      {
			data->calcwave = true;
			break;
		  }
		case 14: // inverse waveform
		  {
		  	data->calcwave = true;
			data->calcmatr = true;
			break;
		  }
		case 12: // damping mode
		  {
		    data->calcwave = true;
			break;
		  }
		case 17: case 18:
	      {
		    data->pauseplugin = false;
			data->calcwave = true;
			data->calceg = true;
			break;
		  }
		case 13: // damping length
	      {
			if (data->pdEnableEg) // eg is enabled
		      {
				data->calcwave = true;
		      }
			else // else update anything except egs (length of ripple might have changed)
		      {
			    data->resetmem = true;
				data->calcwave = true;
				data->calctexc = true;
				data->calcmatr = true;
		      }
			break;
		  }
		default: // time/offset: precalc (if necessary) done in creategeom()
	      {
			break;
		  }
	  }

	if (prepmem(dataptr))
	  {
	    ripple_error(dataptr, "Plugin Ripple: Can't setup changed parameters");
		return;
	  }

	precalc(dataptr);
  }

PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *dataptr) // [clears memory]
  {
	clear_all(dataptr);
  }

PLUGINFUNC void PLUGIN_EXEC_ACTION(void *dataptr, int handle) // [reacts to push buttons]
  {
    switch(handle)
	{
	  case 1: // init
	    {
		  if (!init_me(dataptr)) SCENE::redraw();
		  break;
		}
	  case 2: // debug message
	    {
		  char tmpstr[120];
		  char tmpst2[20];
		  GUI_COMMANDS::send_error_msg("*** ripple debug info: ***");
		  sprintf(tmpstr, "- acsize = %i", data->acsize);
		  GUI_COMMANDS::send_error_msg(tmpstr);
		  sprintf(tmpstr, "- xysize = %i", data->xysize);
		  GUI_COMMANDS::send_error_msg(tmpstr);
		  sprintf(tmpstr, "- numx = %i", data->numx);
		  GUI_COMMANDS::send_error_msg(tmpstr);
		  sprintf(tmpstr, "- numy = %i", data->numy);
		  GUI_COMMANDS::send_error_msg(tmpstr);
		  sprintf(tmpstr, "- tessel = %f", data->Tessel);
		  GUI_COMMANDS::send_error_msg(tmpstr);
		  sprintf(tmpstr, "- tessx = %f", data->TessX);
		  GUI_COMMANDS::send_error_msg(tmpstr);
		  sprintf(tmpstr, "- tessy = %f", data->TessY);
		  GUI_COMMANDS::send_error_msg(tmpstr);
		  sprintf(tmpstr, "- periodlen = %f", data->periodlen);
		  GUI_COMMANDS::send_error_msg(tmpstr);
		  GUI_COMMANDS::send_error_msg("- 1dim");
		  strcpy(tmpstr, (data->eg_updata == NULL) ? "- eg_updata is null" : "- eg_updata is set");
		  GUI_COMMANDS::send_error_msg(tmpstr);
		  strcpy(tmpstr, (data->eg_lodata == NULL) ? "- eg_lodata is null" : "- eg_lodata is set");
		  GUI_COMMANDS::send_error_msg(tmpstr);
		  strcpy(tmpstr, (data->wavep == NULL) ? "- wavep is null" : "- wavep is set");
		  GUI_COMMANDS::send_error_msg(tmpstr);
		  strcpy(tmpstr, (data->anglp == NULL) ? "- anglp is null" : "- anglp is set");
		  GUI_COMMANDS::send_error_msg(tmpstr);
		  GUI_COMMANDS::send_error_msg("- 2dim");
		  strcpy(tmpstr, (data->normp == NULL) ? "- normp is null" : "- normp is set");
		  GUI_COMMANDS::send_error_msg(tmpstr);
		  strcpy(tmpstr, (data->texcp == NULL) ? "- texcp is null" : "- texcp is set");
		  GUI_COMMANDS::send_error_msg(tmpstr);
		  strcpy(tmpstr, (data->refmp == NULL) ? "- refmp is null" : "- refmp is set");
		  GUI_COMMANDS::send_error_msg("done by mmi (c) peak software");
		  break;
		}
	}
  }

/* that's all folks! */
