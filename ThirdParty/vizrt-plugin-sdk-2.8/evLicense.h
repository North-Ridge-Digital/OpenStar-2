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

#ifndef _EV_LICENSE_H_
#define _EV_LICENSE_H_

enum EV_FEATURES 
{
    EV_FEATURE_GUI,             // 0 
    EV_FEATURE_VIRTUAL_SET,
    EV_FEATURE_DEVICE_CONTROL,
    EV_FEATURE_DEVICE_RENDER,
    EV_FEATURE_MULTIPIPE_1,

    EV_FEATURE_MULTIPIPE_2,         //5 
    EV_FEATURE_MULTIPIPE_3,
    EV_FEATURE_MULTIPIPE_4,
    EV_FEATURE_CLIPSTATION,
    EV_FEATURE_TEXTFX,

    EV_FEATURE_REALFX,              // 10
    EV_FEATURE_PREVIEW_VERSION,
    EV_FEATURE_IMAGEFX,
    EV_FEATURE_SPLINEFX,
    EV_FEATURE_TERRAIN,
    
    EV_FEATURE_TARGA3200,           // 15
    EV_FEATURE_TARGA3200_CODEC1,
    EV_FEATURE_TARGA3200_CODEC2,
    EV_FEATURE_WEATHER,
    EV_FEATURE_DEMO,

    EV_FEATURE_AUDIO,               //20
    EV_FEATURE_CLIP_PLAYBACK_CGP,
    EV_FEATURE_SAVE_INTERNET,
    EV_FEATURE_WEATHER_PLUGINS,
    EV_FEATURE_SHADER, 

    EV_FEATURE_GRAFFITI,                // 25 
    EV_FEATURE_GIZMOZ,

    EV_FEATURE_WEATHER_PLAYOUT,
    EV_FEATURE_GEOFX
};

#endif /* _EV_LICENSE_H_ */
