/*! @file
    @brief this file is part of the viz pluginlib.
 */

/* ============================================================================= *
 *                                                                               *
 *  Copyright 2006 PEAK software technologies GmbH                               *
 *  All Rights Reserved.                                                         *
 *                                                                               *
 *  This is PROPRIETARY SOURCE CODE of PEAK software technologies GmbH;          *
 *  the contents of this file may not be disclosed to third parties, copied or   *
 *  duplicated in any form, in whole or in part, without the prior written       *
 *  permission of PEAK software technologies GmbH                                *
 *                                                                               *
 * ============================================================================= */

/*  CAUTION: 
 *  --------
 *  This file contains no user-modifiable data
 *  Under no circumstances change anything in this file without an
 *  explicit order from an employee of PEAK software technologies GmbH
 *
 */

#if ! defined( EV_PLUGIN_PLUGINEXTERN_H )
#define EV_PLUGIN_PLUGINEXTERN_H

// #include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------

#define EV_GEOMETRY                 1
#define EV_FUNCTION                 2
#define EV_FUNCTION_CONTAINER       2
#define EV_FUNCTION_SCENE           4
#define EV_FUNCTION_CAMERA          5
#define EV_FUNCTION_LIGHT           6
#define EV_COMMAND                  7
#define EV_SHADER                   8

#ifdef _WINNT
    #define PLUGIN_EXTERN   extern "C" __declspec(dllimport)
#else
    #define PLUGIN_EXTERN   extern
#endif



// ---------------------------------------------------------------------
//  
// ---------------------------------------------------------------------
#ifdef __cplusplus
extern "C" {
#endif

    /*=========================================================================
  evRegisterPlugin

  Register the plugin to the everest system

  name      The name of the plugin. This name is presented to the
            everest user through the graphical user interface



=========================================================================*/
PLUGIN_EXTERN void evRegisterPlugin(const char* name);

/*=========================================================================
  evRegisterPluginFolder

  Register the folder of the plugin to the everest system

  folder    The name of the folder. This name is presented to the
            everest user through the graphical user interface. The
            plugin will be in this folder.

=========================================================================*/
PLUGIN_EXTERN void evRegisterPluginFolder(const char* folder);


/*=========================================================================
  evRegisterPluginType

  Sets the plugin type

  type  EV_GEOMETRY         ... this is a geometry plugin (default)
        EV_FUNCTION         ... this is a function plugin for container
        EV_FUNCTION_CONTAINER   ... this is a function plugin for container
        EV_FUNCTION_SCENE       ... this is a function plugin for scene
        EV_FUNCTION_CAMERA      ... this is a function plugin for camera
        EV_FUNCTION_LIGHT       ... this is a function plugin for light

=========================================================================*/
PLUGIN_EXTERN void evRegisterPluginType(int type);



/*=========================================================================
  evRegisterUseLOD

  If you want to create a geometry plugin (type is EV_GEOMETRY) and not use
  Level of Detail for your plugin. Call this function in 
  the PLUGIN_INIT_FUNCTION of your plugin.


=========================================================================*/
PLUGIN_EXTERN void evRegisterUseLOD(bool value);


/*=========================================================================
  evRegisterUseEvents


=========================================================================*/
PLUGIN_EXTERN void evRegisterUseEvents(bool value);

/*=========================================================================
  evRegisterEvent


=========================================================================*/
PLUGIN_EXTERN int evRegisterEvent(char *name, unsigned int type);

PLUGIN_EXTERN void evEventStart(int index);
PLUGIN_EXTERN void evEventEnd(int index);





/*=========================================================================
  evRegisterParameterFloat
  evRegisterParameterInt
  evRegisterParameterBool
  evRegisterParameterColor
  evRegisterParameterRadio
  evRegisterParameterString
  evRegisterParameterFileSelector
  evRegisterParameterText
  evRegisterInfoText
  evRegisterParameterList
  evRegisterParameterImage
  evRegisterParameterHList
  evRegisterParameterFont
  evRegisterParameterResourcesList 
  
  Register a plugin parameter to the everest system

  name          the name of the plugin parameter (must not contain whitespaces 
                          or other special chars).
  label         label to show in the editor (whitespaces allowed)
  def           default value
  min           minimum value allowed
  max           maximum value allowed
  valuelabels   labels for each value of a radio button editor
  widgetlen     lenght of text field in GUI
  maxlen        maximum length of string
  check         allowed characters for input (e.g. "A-Za-z0-9")
  pathdef       default path
  filedef       default file
  filterdef     default filter (e.g. "*.cc")
  width         width of widget
  height        height of widget
  listvalues    array of listvalues for list and hlist
  separator     separator for hlist values
=========================================================================*/
PLUGIN_EXTERN void evRegisterParameterFloat     (const char *name, const char *label, float def, float min, float max);
PLUGIN_EXTERN void evRegisterParameterInt       (const char *name, const char *label, int def, int min, int max);
PLUGIN_EXTERN void evRegisterParameterBool      (const char *name, const char *label, bool def);
PLUGIN_EXTERN void evRegisterParameterColor     (const char *name, const char *label, unsigned long def);
PLUGIN_EXTERN void evRegisterParameterRadio     (const char *name, const char *label, int def, const char **valuelabels);
PLUGIN_EXTERN void evRegisterParameterString    (const char *name, const char *label, const char *def, int widgetlen, int maxlen, const char *check);
PLUGIN_EXTERN void evRegisterParameterFileSelector (const char *name, const char *label, const char *pathdef, const char *filedef, const char *filterdef);
PLUGIN_EXTERN void evRegisterParameterDirSelector  (const char *name, const char *label, const char *pathdef);
PLUGIN_EXTERN void evRegisterParameterText      (const char *name, const char *def, int width, int height);
PLUGIN_EXTERN void evRegisterInfoText           (const char *name, const char *text);
PLUGIN_EXTERN void evRegisterParameterList      (const char *name, const char *header, int def, const char **listvalues, int width, int height);
PLUGIN_EXTERN void evRegisterParameterImage     (const char *name, const char *label, const char* def);
PLUGIN_EXTERN void evRegisterParameterFont      (const char *name, const char *label, const char* def);
PLUGIN_EXTERN void evRegisterParameterHList     (const char *name, const char *header, int def, const char **listvalues, char separator, int width, int height);
PLUGIN_EXTERN void evRegisterParameterContainer (const char *name, const char *label, char* def);
PLUGIN_EXTERN void evRegisterParameterData      (char *name);
PLUGIN_EXTERN void evRegisterParameterResourcesList    (char *name);

PLUGIN_EXTERN void evShaderParameter1Float      (char *name);
PLUGIN_EXTERN void evShaderParameter2Float      (char *name);
PLUGIN_EXTERN void evShaderParameter3Float      (char *name);
PLUGIN_EXTERN void evShaderParameter4Float      (char *name);

PLUGIN_EXTERN void evShaderParameter1Int        (char *name);
PLUGIN_EXTERN void evShaderParameter2Int        (char *name);
PLUGIN_EXTERN void evShaderParameter3Int        (char *name);
PLUGIN_EXTERN void evShaderParameter4Int        (char *name);
PLUGIN_EXTERN void evShaderParameterTexture     (char *name);



PLUGIN_EXTERN void evResourceRemoveAll(void ** PList);
PLUGIN_EXTERN int  evResourceAdd(void ** PList, const char* item);
PLUGIN_EXTERN int  evResourceRemove(void ** PList, const char* item);
PLUGIN_EXTERN int  evResourceReplace(void ** PList, const char* itemOut,const char* itemIn);
PLUGIN_EXTERN bool evResourcePrintList(void **pData  );





/*=========================================================================
  evHideParameter

  Hides the last registered parameter in the GUI
=========================================================================*/
PLUGIN_EXTERN void evHideParameter();


/*=========================================================================
evSetAnimateParameter
evSetDefaultAnimateParameter
Disable or enable animation on the last registered parameter 
Default mode can be set using evSetDefaultAnimateParameter
Current default is on 

=========================================================================*/
PLUGIN_EXTERN void evSetDefaultAnimateParameter(bool bValue);
PLUGIN_EXTERN void evSetAnimateParameter(bool bValue);

/*=========================================================================
evSetNotifyParameter
evSetDefaultNotifyParameter
Disable or enable Notify during animation
or while another plugin is using PLUGIN_PARAMETER to control a value in the plugin
Default mode can be set using evSetDefaultNotifyParameter
Current default is on off
Geom. plugin have no on change function so there is no point of setting the flag for them

=========================================================================*/

PLUGIN_EXTERN void evSetDefaultNotifyParameter(bool bValue);
PLUGIN_EXTERN void evSetNotifyParameter(bool bValue);

/*=========================================================================
  evRegisterUserData (int iSize)
  evRegisterTotalSize (int iTotalSize)

  Register plugin user data to the viz system.

  For convenience, you can use "evRegisterTotalSize" with "sizeof(PLUGIN_DATA)" after registering
  all your plugin's data instead of "evRegisterUserData" with the required
  additional data.

  uSize ........ number of requested "additional" bytes.
  uTotalSize ... total size of your plugin's data-structure; if your plugin requests
                 more size than viz reserved for it, the internal storage place will
                 be increased, to be able to give you the requested amount of memory.
=========================================================================*/
PLUGIN_EXTERN void evRegisterUserData(int iSize);
PLUGIN_EXTERN void evRegisterTotalSize(int iTotalSize);


/*=========================================================================
  evRegisterPushButton

  Register a push button to the everest system

  name      the name of the push button (must not contain whitespaces 
            or other special chars).

  label     label to show in the editor (whitespaces allowed)

  handle    handle which will be returned to the plugin when the
            button is pressed in the editor
=========================================================================*/
PLUGIN_EXTERN void evRegisterPushButton(const char *name, const char *label, int handle);

/*=========================================================================
  evSendGuiStatus

  name      the name of the plugin parameter
  
  state     state, which the widget should get -> see the defines

=========================================================================*/

#define     DISABLED    0
#define     ENABLED     1

PLUGIN_EXTERN void evSendGuiStatus(char* name, int state);


/*=========================================================================
  evSendGuiParameterShow

  name      the name of the plugin parameter
  
  state     should the parameter be visible or not

=========================================================================*/

PLUGIN_EXTERN void evSendGuiParameterShow(char* name, int state);


/*=========================================================================
  evGeomGetCurrentContainer

  Subgeometries in Everest are created with each evNewGeom call. These
  are handled with containers inside Everest. Use this call to get the 
  container which corresponds to the current evGeom (created with evNewGeom).
  CONTAINER container;
  container = evGeomGetCurrentContainer;
  
  You can do a lot of things with that container now. 
  e.g. create textures for multiple textures within one geometry.
  
=========================================================================*/
PLUGIN_EXTERN int evGeomGetCurrentContainer(void);


enum 
{
    RegisterStyleNone = 0,
    RegisterStyleAll ,
    RegisterStyleName
};

PLUGIN_EXTERN bool evCreateFragmentProgramFromFile(const char *chFile);
PLUGIN_EXTERN bool  evCreateFragmentProgram(const char *chData);
PLUGIN_EXTERN bool  evCreateVertexProgramFromFile(const char *chFile);
PLUGIN_EXTERN bool  evCreateVertexProgram(const char *chData);
PLUGIN_EXTERN bool  evSetShaderRegisterStyle(int iStyle);
PLUGIN_EXTERN bool evRegisterShaderParameter(const char *name);
PLUGIN_EXTERN bool evSetShaderDebug(int iVal);
PLUGIN_EXTERN bool evSetUpdateUniforms();
PLUGIN_EXTERN bool evAddShaderFragmentModule(const char *chFile);
PLUGIN_EXTERN bool evAddShaderVertexModule(const char *chFile);
PLUGIN_EXTERN bool evAddShaderInstance(const char *chDefine);
PLUGIN_EXTERN bool evSetAddVizModule(bool bVal);
PLUGIN_EXTERN bool evSetAddVizInclude(bool bVal);
PLUGIN_EXTERN bool evSetActiveShaderInstance(int iVal);
PLUGIN_EXTERN bool evSendUniformsNow(unsigned char *chData);




PLUGIN_EXTERN bool  CreateVertexProgramFromFile(const char *chFile);
PLUGIN_EXTERN bool  CreateFragmentProgramFromFile(const char *chFile);
PLUGIN_EXTERN bool  LinkShaderProgram();


#ifdef __cplusplus
}
#endif

#endif // EV_PLUGIN_PLUGINEXTERN_H
