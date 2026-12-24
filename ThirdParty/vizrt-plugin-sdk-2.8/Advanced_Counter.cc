#include <evObjects.h>
#include <evCommon.h>
#include <stdio.h>
#include <math.h>
#include <string.h>

static char *PLUGIN_NAME = "Advanced_Counter";
static char *PLUGIN_FOLDER = "Tools";

struct PLUGIN_DATA
{
	float fnumber;
	int handleblank; // cut or replace leading blanks?
	int forcepx; // enable to force a leading + if value is positive
	int delcomma; // delete unneccessary commas
    int decpoint; // decimal point: . or ,
	char *mask;
	PLUGIN_PARAMETER text_param;
	GEOMETRY geometry;
	char tmp[512], tmp2[512], wm1[512], wm2[512], wn1[512], wn2[512];
    float last_value;
};


static void initialize(PLUGIN_DATA *data);

/*=========================================================================

  PLUGIN_INIT

  initializing function for the plugin called during everest 
  system startup. It must register the PLUGIN to everest
  (name, parameters, etc.)

  Use it also for global initializations to be done only once

=========================================================================*/

PLUGINFUNC void PLUGIN_INIT()
{
    evRegisterPlugin(PLUGIN_NAME);
	evRegisterPluginFolder(PLUGIN_FOLDER);
    evRegisterPluginType(EV_FUNCTION);

	evRegisterParameterFloat("fnumber", "Value (Dec.)", 0.0, -9999999999999.9, +99999999999999.9);
	
	const char *hrstr[] = {"Cut","  Blank  ","*","#",".",NULL};
    const char *digstr[3] = {" Point ", " Comma ", NULL};
	evRegisterParameterRadio("handlb", "Leading blanks", 0, hrstr);
	evRegisterParameterBool("fprefix", "Force prefix", false);
	evRegisterParameterBool("delcom", "Delete unneccessary commas", true);
    evRegisterParameterRadio("decsep", "Decimal separator", 0, digstr);
	evRegisterParameterString ("inpmask", "Format mask", "###########.###", 32, 31, "A-Za-z0-9 .,;$()%äöüÄÖÜß\\\\//*\\-\\?#");
    
    evRegisterInfoText("info", "Advanced Counter v1.02\n\na plugin for formatting floating point numbers\n\n(c) 2000-2004 vizrt");

    evRegisterPushButton("initialize", "Initialize", 1);
	evRegisterUserData(sizeof(PLUGIN_DATA));
//	evRegisterUserData(sizeof(GEOMETRY));
}

/*=========================================================================

  PLUGIN_INIT_FUNCTION
  
  this function is called every time the user assigns this plugin
  to a new container or the scene

=========================================================================*/

PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *dataptr)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA *data = (struct PLUGIN_DATA *)dataptr;
	
 	// build an interface (parameter object) to the text object
	data->text_param.Init("Text", "text");
	
	// initialize the data structure (find the right container, geom in everest)
	initialize(data);
}

PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *dataptr)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA *data = (struct PLUGIN_DATA *)dataptr;
	
    if (data->last_value == data->fnumber) return;
    data->last_value = data->fnumber;

	// build the string
//	char tmp[512],tmp2[512],wm1[512],wm2[512],wn1[512],wn2[512];
	int i,k;
	char tc;
	bool theflag;

	strcpy(data->tmp, data->mask); // copy mask

    // find out how many digits we have after the ','
    int number_of_digits = 0;
    i = 0;
//	while (i < strlen(data->tmp))
	while (data->tmp[i])
    {
	    if ((data->decpoint == 0) && (data->tmp[i] == '.') || (data->decpoint == 1) && (data->tmp[i] == ','))
        {
            i++;
//            while (i < strlen(data->tmp))
            while (data->tmp[i])
            {
                if (data->tmp[i] == '#')
                    number_of_digits++;
                else
                    break;
                i++;
            }
    		break;
        }
        i++;
    }
    
	// generate number
	if (data->forcepx == 1)
        sprintf(data->tmp2, "%+.*f", number_of_digits, data->fnumber);
    else
        sprintf(data->tmp2, "%.*f", number_of_digits, data->fnumber);
        
    if (data->decpoint)
    {
        i = 0;
        while (data->tmp2[i])
        {
            if (data->tmp2[i] == '.') data->tmp2[i] = ',';
            i++;
        }
    }
    
	// split mask (tmp -> wm1,wm2)
	theflag = false;
	i = 0;
    data->wm1[0] = 0;
    data->wm2[0] = 0;
    int wm1c = 0;
    int wm2c = 0;

//	while (i < strlen(data->tmp))
	while (data->tmp[i])
    {
	    if ((data->decpoint == 0) && (data->tmp[i] == '.') || (data->decpoint == 1) && (data->tmp[i] == ',')) // . -> split
        {
    	    theflag = true;
    		i++;
    		continue;
	    }

    	if (theflag)
        {
//    	    strcat(data->wm2, " "); // cat to second half (after .)
    		data->wm2[wm2c++] = data->tmp[i];
	    }
        else
        {
//    	    strcat(data->wm1, " "); // to first half (before .)
    		data->wm1[wm1c++] = data->tmp[i];
	    }
	    i++;
	}
    data->wm1[wm1c] = 0;
    data->wm2[wm2c] = 0;

	// split number (tmp2 to wn1,wn2)
	theflag = false;
	i = 0;
    data->wn1[0] = 0;
    data->wn2[0] = 0;
    int wn1c = 0;
    int wn2c = 0;

//	while (i < strlen(data->tmp2))
	while (data->tmp2[i])
    {
	    if ((data->decpoint == 0) && (data->tmp2[i] == '.') || (data->decpoint == 1) && (data->tmp2[i] == ',')) // . -> split
        {
    	    theflag = true;
    		i++;
    		continue;
	    }

	    if (theflag)
        {
//    	    strcat(data->wn2, " "); // cat to second half (after .)
    		data->wn2[wn2c++] = data->tmp2[i];
	    }
        else
        {
//    	    strcat(data->wn1, " "); // to first half (before .)
    		data->wn1[wn1c++] = data->tmp2[i];
	    }
	    i++;
	}
    data->wn1[wn1c] = 0;
    data->wn2[wn2c] = 0;

	i = strlen(data->wm1); // len mask
	k = strlen(data->wn1); // len number

	while (i > 0) // replace #s in wm1 (first half of mask) by digits in wn1 (first half of number)
    {
	    i--;
	    if (data->wm1[i] == '#')
        {
 	        k--;
 		    if (k < 0) break;
		    data->wm1[i] = data->wn1[k];
	    }
	    if (k < 0) break; // no more digits -> break
	}

	i = 0;
	k = 0;
	
//	while (i < strlen(data->wm2)) // replace #s in wm2 (sec. half of mask) by digits in wn2 (sec. half of number)
	while (data->wm2[i]) // replace #s in wm2 (sec. half of mask) by digits in wn2 (sec. half of number)
    {
	    if (data->wm2[i] == '#')
        {
    		if ((k > strlen(data->wn2) - 1) || data->wn2[0] == 0)
                data->wm2[i] = '0';
            else
                data->wm2[i] = data->wn2[k];
	        k++;
	    }
	    i++;
	}

	// combine
	strcpy(data->tmp, data->wm1);

//	if (strcmp(data->wm2, "") != 0)
    if (data->wm2[0] != 0)
    {
        strcat(data->tmp, data->decpoint ? "," : ".");
	    strcat(data->tmp, data->wm2);
	}

	// delete unneccessary commas
	if (data->delcomma == 1)
    {
	    i = 0;
//	    while (i < strlen(data->tmp))
	    while (data->tmp[i])
        {
    	    if ((data->decpoint == 0) && (data->tmp[i] == ',') || (data->decpoint == 1) && (data->tmp[i] == '.'))
            {
    		    if ((i > 0) & !((int(data->tmp[i - 1]) >= 48) && (int(data->tmp[i - 1]) <= 58))) // tmp[i] is a number
                {
		            data->tmp[i] = '#';
    		    }
            }
	        i++;
        }
	}

	// handle leading #s
	if (data->handleblank == 0) // cut leading blanks
    {
	    i = 0;
	    k = 0;
//	    strcpy(data->tmp2, "");
	    data->tmp2[0] = 0;
//        while (i < strlen(data->tmp))
        while (data->tmp[i])
        {
    	    if (data->tmp[i] != '#')
            {
//                strcat(data->tmp2, " "); // copy all chars except #
                data->tmp2[k] = data->tmp[i];
                data->tmp2[k + 1] = 0;
                k++;
            }
    	    i++;
        }
        strcpy(data->tmp, data->tmp2);
	}
    else // replace all #'s
    {
	    if (data->handleblank != 3)
        {
    	    switch (data->handleblank) // handleblank == 3? -> no modifiation
            {
    	        case 1:
		  		    tc = ' ';
		  		    break;

                case 2:
				    tc = '*';		// get the char to replace #s by
				    break;

                case 4:
				    tc = data->decpoint ? ',' : '.';
				    break;
            }

    	    i = 0;
//    		while (i < strlen(data->tmp))
    		while (data->tmp[i])
            {
                if (data->tmp[i] == '#') data->tmp[i] = tc;  // replace
                i++;
       		}
        }
	}

	// set the text into the parameter object
	data->text_param = (const char *)data->tmp;
	
	// change the text of the geometry
	data->geometry.set(data->text_param);
	
	// force a redraw
	SCENE::redraw();
}

PLUGINFUNC void PLUGIN_EXEC_ACTION(void *dataptr, int handle)
{
    // cast dataptr to our parameter structure
    struct PLUGIN_DATA* data = (struct PLUGIN_DATA *)dataptr;
	
	if (handle == 1)
		initialize(data);
}

// initialize the data structure (find the right container, geom in everest)
void initialize(PLUGIN_DATA *data)
{
	// start at my container
    CONTAINER root;
    root.local();
	
	// get the geometry
	data->geometry = root;

	// i want to know if the geometry is a text object, there is no function call available,
	// so i try to access the geometry with a text parameter, and if it does not work, bring up
	// an error mesage in the log
	if (data->geometry.get(data->text_param) == 0)
	{
		// generate error messages
		char tmp[256];
		char *container_name;
		int ret = root.get_name(&container_name);
		
		// this can not happen, but you never know :-)
		if (container_name == NULL)
		{
			sprintf(tmp, "Plugin <%s>: No valid Container found", PLUGIN_NAME);
	    	GUI_COMMANDS::send_error_msg(tmp);
			return;
		}
		
		// the container does not have a text geometry on it
		sprintf(tmp, "Plugin <%s>: Target Container <%s> is not a Text Object", PLUGIN_NAME, container_name);
    	GUI_COMMANDS::send_error_msg(tmp);
		return;
	}
    data->last_value = -12934.23434;
}

