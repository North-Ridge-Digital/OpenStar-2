/*! @file
    @brief this file is part of the viz engine.
 */

/* ============================================================================= *
 *                                                                               *
 *  Copyright 2007 PEAK software technologies GmbH                               *
 *  All Rights Reserved.                                                         *
 *                                                                               *
 *  This is PROPRIETARY SOURCE CODE of PEAK software technologies GmbH;          *
 *  the contents of this file may not be disclosed to third parties, copied or   *
 *  duplicated in any form, in whole or in part, without the prior written       *
 *  permission of PEAK software technologies GmbH                                *
 *                                                                               *
 * ============================================================================= */

#ifndef __evdevice_h__
#define __evdevice_h__

#define EVD_TYPE_REQUEST                    1
#define EVD_STOP                                2
#define EVD_PLAY                                3
#define EVD_PLAY_REV                        4
#define EVD_RECORD                              5
#define EVD_EJECT                               6
#define EVD_FAST_FORWARD                    7
#define EVD_JOG_FORWARD                     8
#define EVD_FAST_REWIND                     9
#define EVD_JOG_REWIND                      10
#define EVD_PREROLL                             11
#define EVD_CUE                                 12
#define EVD_IN_ENTRY                        13
#define EVD_OUT_ENTRY                       14
#define EVD_INC_FRAME                       15
#define EVD_DEC_FRAME                       16
#define EVD_TIMECODE_SENSE                  17
#define EVD_STOP_NODELAY                    18
#define EVD_PLAY_NODELAY                    19
#define EVD_CUE_NODELAY                     20
#define EVD_SET_CURRENT_CLIP            21
#define EVD_GET_CURRENT_CLIP            22
#define EVD_GET_FIRST_GROUP                 23
#define EVD_GET_NEXT_GROUP                  24
#define EVD_GET_FIRST_CLIP                  25
#define EVD_GET_NEXT_CLIP                   26
#define EVD_CAPABILITIES_REQUEST        27
#define EVD_CLIP_CREATE                         28
#define EVD_CLIP_DELETE                         29
#define EVD_CLIP_CLEAR                          30
#define EVD_CLIP_EXISTS                         31
#define EVD_RECORD_FIELD                        32
#define EVD_RECORD_DONE                         33
#define EVD_GET_NUMBER_OF_COMPONENS 34
#define EVD_CHECK_IMAGE_SIZE            35
#define EVD_GET_NUMBER_OF_CHANNELS  36
#define EVD_GET_IMAGE_DATA                      37
#define EVD_GET_CLIPINFO                        38
#define EVD_GET_PRE_ROLL                        39
#define EVD_RECORD_NODELAY              40
#define EVD_EDIT_ON                                     41
#define EVD_EDIT_ON_NODELAY                     42
#define EVD_EDIT_OFF                            43
#define EVD_EDIT_OFF_NODELAY            44
#define EVD_EDIT_PRESET                         45
#define EVD_GET_EDIT_ON_DELAY           46
#define EVD_GET_ANIMATION_PREROLL       47
#define EVD_GET_POST_PLAY_DELAY         48
#define EVD_GET_PRE_ANIMATION_DELAY     49
#define EVD_GET_EDIT_OFF_DELAY          50

#define EVD_PLAY_PRESET                         60
#define EVD_PLAY_PRESET_BACK            61
#define EVD_PLAY_PRESET_LOOP            62
#define EVD_PLAY_PRESET_SWING           63
#define EVD_STOP_PRESET_ONCE            64
#define EVD_STOP_PRESET_LOOP            65
#define EVD_SOUND_CLIP_CHANGE	        66
#define EVD_SOUND_VOLUME_CHANGE	        67





#define EVD_CAP_CLIP                    0x01            // can handle clips
#define EVD_CAP_CLIPLIST                0x02            // can browse cliplists
#define EVD_CAP_DELETE                  0x04            // can delete clips
#define EVD_CAP_PLAY                    0x08            // has a play mode
#define EVD_CAP_FIELD_RECORD            0x10            // able to record fields
#define EVD_CAP_REALTIME_PLAYBACK       0x20            // able to get realtime texture data
#define EVD_CAP_TEXTURE_PLAYBACK        0x40            // able to get texture data for clips
#define EVD_CAP_REALTIME_RECORD         0x80            // able to record
#define EVD_CAP_SOUND_CONTROL	        0x0100          // able to control sound

// the device specific plugin types
#define EV_PLUGINTYPE_DEVICE_CONTROL            10
#define EV_PLUGINTYPE_DEVICE_RENDER             11


#define FIELD_1_DOMINANT                1
#define FIELD_2_DOMINANT                2

struct ClipSoundData
	{
		enum
		{
			eClipStop,
			eClipStart

		};
		int		iClipAction;
		float	fClipLength ;
		const char *chClipName ;
	};

struct EVD_clipinfo
{
        const char* clipname;
        int                     no_frames;
        int                     width;
        int                     height;
        int                     texture_width;
        int                     texture_height;
        int                     components;
        int                     field_dom;
        bool            restart;
#ifdef _WINNT
        bool operator== (const EVD_clipinfo &ci) const
                { return no_frames == ci.no_frames && width == ci.width && height == ci.height && texture_width == ci.texture_width &&
                  texture_height == ci.texture_height && components == ci.components && field_dom == ci.field_dom &&
                  ((clipname && ci.clipname && !strcmp (clipname, ci.clipname)) || clipname == ci.clipname) ||
                        restart == ci.restart; }
        bool operator!= (const EVD_clipinfo &ci) const
                { return !operator==(ci); }
#endif
};

struct EVD_fieldinfo
{
        int             fieldno;
        char*   data;
};


#endif
