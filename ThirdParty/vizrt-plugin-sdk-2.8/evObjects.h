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

#ifndef __EV_OBJECTS_H__
#define __EV_OBJECTS_H__

// If we compile with MFC, we cannot declare POSITION, because that name is
// also used by the MFC. Use VIZ_POSITION instead.
#ifdef _AFXDLL
#define DONT_DECLARE_POSITION_TYPEDEF
#endif

#include <Misc.h>
// #include <evMath.h>
#include <evIODef.h>




#include "evPlugin_Types.h"



#include "evPlugin_3DTF2.h"
#include "evPlugin_ALPHA.h"
#include "evPlugin_ANIMATION.h"
// #include "evPlugin_BASE.h"
#include "evPlugin_CAMERA.h"
#include "evPlugin_CENTER.h"
#include "evPlugin_CHANNEL.h"
#include "evPlugin_CLIPPER.h"
#include "evPlugin_CLIPPER_TARGET.h"
#include "evPlugin_CLOCK.h"
#include "evPlugin_CONTAINER.h"
#include "evPlugin_CONTAINER_FX.h"
#include "evPlugin_DIRECTOR.h"
#include "evPlugin_DYNAMIC_IMAGE.h"
#include "evPlugin_EVEREST.h"
#include "evPlugin_EXPERT.h"
#include "evPlugin_FONT.h"
#include "evPlugin_FUNCTION.h"
#include "evPlugin_GEOMETRY.h"
#include "evPlugin_GEOMETRY_MODIFIER.h"
#include "evPlugin_GEOREF.h"
#include "evPlugin_GUI_COMMANDS.h"
#include "evPlugin_IMAGE.h"
#include "evPlugin_KEY.h"
#include "evPlugin_KEYFRAME_BASE.h"
#include "evPlugin_KEYFRAME_BOOL.h"
#include "evPlugin_KEYFRAME_COLOR.h"
#include "evPlugin_KEYFRAME_EVENT.h"
#include "evPlugin_KEYFRAME_FLOAT.h"
#include "evPlugin_KEYFRAME_HANDLE.h"
#include "evPlugin_KEYFRAME_INT.h"
#include "evPlugin_KEYFRAME_XYZ.h"
#include "evPlugin_LIGHT.h"
#include "evPlugin_MASK.h"
#include "evPlugin_MASK_TARGET.h"
#include "evPlugin_MATERIAL.h"
#include "evPlugin_MATH.h"
#include "evPlugin_PLUGIN_PARAMETER.h"
//#include "evPlugin_PLUGINEXTERN.h"
//#include "evPlugin_PLUGINFUNC.h"
#include "evPlugin_POOL.h"
#include "evPlugin_POSITION.h"
#include "evPlugin_PROJECTION_TARGET.h"
#include "evPlugin_PROJECTOR.h"
#include "evPlugin_RGBAColor.h"
#include "evPlugin_ROTATION.h"
#include "evPlugin_SCALING.h"
#include "evPlugin_SCENE.h"
#include "evPlugin_SENSOR_CHANNEL.h"
#include "evPlugin_SHADER.h"
#include "evPlugin_STAGE.h"
#include "evPlugin_TEXT_CHARACTER_PROPERTY.h"
#include "evPlugin_TEXTURE.h"
#include "evPlugin_VIEWPORT.h"
#include "evPlugin_WINDOW_MASK.h"
#include "evPlugin_PLUGIN_EDITOR.h"





#include "evMatrix.h"
#include "evVertex2D.h"
#include "evVertex3D.h"
#include "evSpline.h"
#include "evQuaternion.h"



// #include "evPlugin_.h"
// #include "evPlugin_.h"
//




#endif // __EV_OBJECTS_H__
