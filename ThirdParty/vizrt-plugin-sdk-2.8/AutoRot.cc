/*
=========================================================================

    This Plugin enables to rotate an object.
	
=========================================================================
*/


#include <evCommon.h>
#include <evObjects.h>
#include <stdio.h>
#include <math.h>

// ----- Consts ---------------------------------------------------------

static char* PLUGIN_NAME = "AutoRotate";
static char* PLUGIN_FOLDER = "Tools";

const int arC_START = 1; // button commands
const int arC_STOP = 2; 
const int arC_RUN = 3;
const int arC_HALT = 4;
//const int arC_TOANGLE = 5;
const int arC_mSTOPPED = 1; // state of rotating object
const int arC_mSPEEDUP = 2;
const int arC_mRUNNING = 3;
const int arC_mSPEEDDN = 4;
//const int arC_mTOANGLE = 5;
//const int arC_mSPEEDDNANG = 6;

// ----- Vars ------------------------------------------------------------

struct PLUGIN_DATA
{
	int arAxis; // wether x,y or z axis manipulated
	int arMode; // mode: 1=right 2=left
	float arRotSpeed; // speed of rotation
	int arAttack; // time for acceleration from 0 to rotspeed
	int arRelease; // time for slowing down to 0 (if pressed <stop>)
	float arStartAngle; // angle to set if button <start> is pressed
//	float arStopAngle; // angle to set if button <stop at angle> is pressed
	int arPingPong; // ping pong mode?
	float arPPAng1; // angle1 for ping pong mode
	float arPPAng2; // angle2 -+-
    
    double arTmpAngle;
    float arCorrFact;

	int state; // if running, speeding up/dn or stopped
	unsigned long timer; // timer (attack/release)
	bool ppdirect; // for ping pong mode: value either 1 or -1
	bool setangles; // flag to set angles if button <start> is pressed

	CONTAINER arContainer; // container object (everest)
	ROTATION arRotation; // rotation object
};

/*
// declaration of list for containers
class carList;
typedef carList *pcarList;
class carList
	{ public:
		void *pData;
		pcarList next;
	};
carList arList; */

// SCENE arScene; // scene object

//=========================================================================
//
//  PLUGIN_INIT

//  initializing function for the plugin called during everest 
//  system startup. It must register the PLUGIN to everest
//  (name, parameters, etc.)

//  Use it also for global 
//  initializations to be done only once (e.g. vertex calculation
//  for a circle with a fixed number of vertices etc.)

//=========================================================================

PLUGINFUNC void PLUGIN_INIT()
{
	// register plugin name (CAUTION: no special chars or whitespaces)
	evRegisterPlugin(PLUGIN_NAME);
	evRegisterPluginFolder(PLUGIN_FOLDER);
	evRegisterPluginType(EV_FUNCTION);

    // register plugin parameter in same order 
	// as defined in our PLUGIN_DATA structure
	const char *arRadStr[] = {"Right", "Left", NULL};
	const char *arAxisStr[] = {"  X  ","  Y  ","  Z  ",NULL};
//	const char *arPPStr[] = {"Off","Hard"," Smooth ",NULL};
	const char *arPPStr[] = {"Off", "On", NULL};

	evRegisterParameterRadio("rotaxis", "Axis", 0, arAxisStr);
	evRegisterParameterRadio("rotmode", "Direction", 0, arRadStr);
	evRegisterParameterFloat("rotspeed", "Velocity", 0.0, 0.0, 100.0);
	evRegisterParameterInt("rotattack", "Ease In (frames)", 0, 0, 10000);
	evRegisterParameterInt("rotrelease", "Ease Out (frames)", 0, 0, 10000);
	evRegisterParameterFloat("startangle", "Starting Angle", 0.0, 0.0, 360.0);
//	evRegisterParameterFloat("stopangle", "Stop Angle", 0.0, 0.0, 360.0);
	evRegisterParameterRadio("pingpong", "Ping Pong Mode", 0, arPPStr);
	evRegisterParameterFloat("ppang1", "Ping Pong Angle 1", 0.0, 0.0, 360.0);
	evRegisterParameterFloat("ppang2", "Ping Pong Angle 2", 0.0, 0.0, 360.0);

	// register buttons
	evRegisterPushButton("rotstart", "Ease in ", arC_START);
	evRegisterPushButton("rotstop" , "Ease out", arC_STOP);
	evRegisterPushButton("rotrun"  , "Continue", arC_RUN);
	evRegisterPushButton("rothalt" , "Halt", arC_HALT);
//    evRegisterPushButton("rotangle", "Stop at angle", arC_TOANGLE);
    
    // register infotext
    evRegisterInfoText("info", "AutoRotate v1.1\n\nSimulates smooth rotation and ping pong rotation.\n\n(c) 1999-2002 vizrt\n\nwww.vizrt.com");

	// register data
	evRegisterUserData(sizeof(double));
	evRegisterUserData(sizeof(float));
	evRegisterUserData(sizeof(int));
	evRegisterUserData(sizeof(unsigned long));
	evRegisterUserData(2 * sizeof(bool));
	evRegisterUserData(sizeof(CONTAINER));
	evRegisterUserData(sizeof(ROTATION));
}


/*=========================================================================

  PLUGIN_INIT_FUNCTION

=========================================================================*/

PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *dataptr)
{
	// get data
	struct PLUGIN_DATA *data = (struct PLUGIN_DATA *)dataptr;
	
	// get container
	data->arContainer.local();

	// get rotation
	data->arContainer.get_rotation(data->arRotation);

	// create list entry
	// initialize
	data->ppdirect = false;
	data->state = arC_mSTOPPED;
	data->setangles = false;
}

PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *dataptr, int par_number)
{
}

bool Between(float ang1, float ang2, float angc) // true if ang1 < angc < ang2 or ang1 > angc > ang2
{
    if ((ang1 >= 360.) || (ang2 >= 360.)) angc += 360.;
    return (((ang1 < angc) && (ang2 > angc)) || ((ang1 > angc) && (ang2 < angc)) || (ang1 == angc));
} 

PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *dataptr)
{
    struct PLUGIN_DATA *data = (struct PLUGIN_DATA *)dataptr;
    
    float x, y, z, tx, nx;
    double Speed; // current rotation speed
    bool redraw; // redraw flag
    float the_err;

    redraw = false;

    // get current rotation
    data->arRotation.get(&x, &y, &z);

    // axis
    switch (data->arAxis)
    {
        case 0: //x
            tx = x;
            break;

        case 1: //y 
            tx = y;
            break;

        case 2: //z
            tx = z;
            break;

        default:
            break;
    }

    // set angles?
    if ((data->state == arC_mSPEEDUP) && data->setangles)
    { 
        tx = data->arStartAngle;
        data->setangles = false;
    }

    // calculate speed
    bool correct = false;
    switch (data->state)
    {
        case arC_mSPEEDUP:
            if ((data->timer / 2) >= data->arAttack) // speed reached -> running mode
            {
                Speed = data->arRotSpeed;
                data->state = arC_mRUNNING;
            }
            else
            {
                Speed = data->arRotSpeed * float(float(data->timer / 2.) / float(data->arAttack)); // calculate speed
                data->timer++; // new timer
            }

            redraw = true;
            break;

/*        case arC_mSPEEDDNANG:
            correct = true; */

            // fall through
        case arC_mSPEEDDN:
            if ((data->timer / 2) >= data->arRelease) // slowed down -> stop
            {
                Speed = 0;
                data->state = arC_mSTOPPED;
            }
            else
            {
//                    printf("speed: %f\n", data->arRotSpeed * (1 - double(double(p->timer / 2.)/double(data->arRelease))));
                if (correct)
                    Speed = data->arCorrFact + data->arRotSpeed * (1 - double(double(data->timer / 2.)/double(data->arRelease))); // calculate speed
                else
                    Speed = data->arRotSpeed * (1 - double(double(data->timer / 2.)/double(data->arRelease))); // calculate speed
//                    printf("speed: %f\n", Speed);
/*                    if (p->state == arC_SPEEDDNANG)
                {

                } */
                redraw = true;
                data->timer++; // new timer
            } // if
            break;

//        case arC_mTOANGLE:

            // fall through
        case arC_mRUNNING:
            Speed = data->arRotSpeed;
            redraw = true;
            break;

        case arC_mSTOPPED:
            Speed = 0;
            break;

        default:
            break;
    } // switch

    // rotation
    if (((data->arMode == 0) && !data->ppdirect) || ((data->arMode == 1) && data->ppdirect)) nx = tx + (Speed / 2);
    else nx = tx - (Speed / 2);

    // ping pong mode
    if (data->arPingPong == 1) // ping pong mode simple
    {
        if (Between(nx, tx, data->arPPAng1)) data->ppdirect = true;
        if (Between(nx, tx, data->arPPAng2)) data->ppdirect = false;
    }

    if (data->arPingPong == 2) // ping pong mode smooth
    {

    }

    // stop at angle
/*    if (data->state == arC_mTOANGLE && Between(nx, tx, data->arTmpAngle))
    {
        // calc error value
        the_err = 0;
        for (int tmp_i = 0; tmp_i < (data->arRelease * 2); tmp_i++) the_err += (data->arRotSpeed * (1 - double(double(tmp_i / 2.) / double(data->arRelease))));
        the_err += 2 * nx;
        the_err /= 2.;
        while (the_err >= 360.) the_err -= 360.;
        while (the_err < 0.) the_err += 360.;*/
/*            if (the_err > 180)
            data->arCorrFact = (360. + data->arStopAngle - the_err) / (data->arRelease);
        else */
//            data->arCorrFact = (data->arStopAngle - the_err) / (data->arRelease);
/*        printf("err: %f, fabsntx: %f, nx: %f, tx: %f\n", the_err, fabs(nx - tx), nx, tx);
        data->timer = 0;
        data->state = arC_mSPEEDDNANG;
    }*/

    tx = nx;
    if (tx > 360) tx = tx - 360;
    if (tx < 0) tx = tx + 360;

    // axis
    switch (data->arAxis)
    {
        case 0: //x
            x = tx;
            break;

        case 1: //y 
            y = tx;
            break;

        case 2: //z
            z = tx;
            break;

        default:
            break;
    } //switch

    // set rotation
    data->arRotation.set(x, y, z);

    if (redraw) SCENE::redraw();
}

PLUGINFUNC void PLUGIN_EXEC_ACTION(void *dataptr, int handle)
{
    struct PLUGIN_DATA *data = (struct PLUGIN_DATA *)dataptr;
    switch (handle)
    {
        case arC_START: // start rotation
            printf("starting\n");
            data->state = arC_mSPEEDUP;
            data->timer = 0;
            data->setangles = true;
            SCENE::redraw();
            break;

        case arC_STOP: // stop rotation
            data->state = arC_mSPEEDDN;
            data->timer = 0;
            SCENE::redraw();
            break;

        case arC_RUN: // run rotation
            data->state = arC_mRUNNING;
            SCENE::redraw();
            break;

        case arC_HALT: // halt rotation
            data->state = arC_mSTOPPED;
            SCENE::redraw();
            break;

/*        case arC_TOANGLE:
            if (data->arRotSpeed <= FLT_MIN) break;

            // first calc number of frames for release
            float tmp_ang = (data->arRelease * data->arRotSpeed) / 2. + data->arRotSpeed / 2.;
            printf("tmp_ang: %f\n", tmp_ang);

//            if (data->arMode == 0) data->arTmpAngle = data->arStopAngle - tmp_ang; else data->arTmpAngle = data->arStopAngle + tmp_ang;
            while (data->arTmpAngle <= FLT_MIN) data->arTmpAngle += 360.;
            while (data->arTmpAngle >= 360.) data->arTmpAngle -= 360.;

            printf("arTmpAngle: %f\n", data->arTmpAngle);

            data->state = arC_mTOANGLE;

            break; */

        default:
            break;
    } // switch
} // void
