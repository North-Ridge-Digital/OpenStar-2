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

#ifndef __EVIODEF_H__
#define __EVIODEF_H__

#ifdef _WINNT
    #include <windows.h>

    #ifndef MK_XBUTTON1 // this is usually defined, if you've installed the platform-sdk!
        #define MK_XBUTTON1       0x0020
        #define MK_XBUTTON2       0x0040
        #define VK_XBUTTON1       0x05
        #define VK_XBUTTON2       0x06
    #endif
#else
    #include <X11/keysym.h>
    #include <X11/keysymdef.h>
#endif

// common to both platforms

enum KEY_Codes  {
#ifdef _WINNT
    KEY_A = 0x41,
#else
    KEY_A = 0x61,
#endif
    KEY_B, KEY_C, KEY_D, KEY_E, KEY_F, KEY_G, KEY_H, KEY_I, KEY_J, KEY_K, KEY_L,
    KEY_M, KEY_N, KEY_O, KEY_P, KEY_Q, KEY_R, KEY_S, KEY_T, KEY_U, KEY_V, KEY_W, KEY_X, KEY_Y, KEY_Z,
    KEY_0 = 0x30, KEY_1, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, KEY_7, KEY_8, KEY_9
};


#ifdef _WINNT   // windows NT only =============>>

//---> o.k.
    #define KEY_HOME        VK_HOME
    #define KEY_END         VK_END
    #define KEY_PAGEUP      VK_PRIOR
    #define KEY_PAGEDN      VK_NEXT
    #define KEY_UP          VK_UP
    #define KEY_DOWN        VK_DOWN
    #define KEY_LEFT        VK_LEFT
    #define KEY_RIGHT       VK_RIGHT
    #define KEY_INSERT      VK_INSERT
    #define KEY_DELETE      VK_DELETE
    #define KEY_NUM_DELETE  VK_NUM_DELETE
    #define KEY_BEGIN       VK_CLEAR    // Num. 5
    #define KEY_MULTIPLY    VK_MULTIPLY
    #define KEY_DIVIDE      VK_DIVIDE

    #define KEY_ESCAPE      VK_ESCAPE
    #define KEY_RETURN      VK_RETURN
    #define KEY_ENTER       VK_RETURN
    #define KEY_SEPARATOR   VK_SEPARATOR
    #define KEY_SPACE       VK_SPACE
    #define KEY_BACKSPACE   VK_BACK

    #define KEY_CONTROL     VK_CONTROL
    #define KEY_MENU        VK_MENU
    #define KEY_ALT         KEY_MENU
    #define KEY_SHIFT       VK_SHIFT
    
    #define KEY_F1          VK_F1
    #define KEY_F2          VK_F2
    #define KEY_F3          VK_F3
    #define KEY_F4          VK_F4
    #define KEY_F5          VK_F5
    #define KEY_F6          VK_F6
    #define KEY_F7          VK_F7
    #define KEY_F8          VK_F8
    #define KEY_F9          VK_F9
    #define KEY_F10         VK_F10
    #define KEY_F11         VK_F11
    #define KEY_F12         VK_F12
    
//    #define KEY_PRINT_SCREEN
    #define KEY_SCROLL_LOCK     VK_SCROLL
    #define KEY_PAUSE           VK_PAUSE

    #define NUMPAD_INSERT   VK_NUMPAD0
    #define NUMPAD_END      VK_NUMPAD1
    #define NUMPAD_DOWN     VK_NUMPAD2
    #define NUMPAD_PGDN     VK_NUMPAD3
    #define NUMPAD_LEFT     VK_NUMPAD4
    #define NUMPAD_BEGIN    VK_NUMPAD5
    #define NUMPAD_RIGHT    VK_NUMPAD6
    #define NUMPAD_HOME     VK_NUMPAD7
    #define NUMPAD_UP       VK_NUMPAD8
    #define NUMPAD_PGUP     VK_NUMPAD9
    

#else       // unix/X-windows only =============>>

//---> o.k.
    #define KEY_HOME        XK_Home
    #define KEY_END         XK_End
    #define KEY_PAGEUP      XK_Prior
    #define KEY_PAGEDN      XK_Next
    #define KEY_UP          XK_Up
    #define KEY_DOWN        XK_Down
    #define KEY_LEFT        XK_Left
    #define KEY_RIGHT       XK_Right
    #define KEY_INSERT      XK_Insert
    #define KEY_DELETE      XK_Delete
    #define KEY_NUM_DELETE  XK_KP_Delete
    #define KEY_BEGIN       XK_Begin
    #define KEY_MULTIPLY    XK_KP_Multiply
    #define KEY_DIVIDE      XK_KP_Divide

    #define KEY_ESCAPE      XK_Escape
    #define KEY_RETURN      XK_Return
    #define KEY_ENTER       XK_KP_Enter
    #define KEY_SEPARATOR   XK_KP_Separator
    #define KEY_SPACE       XK_space
    #define KEY_BACKSPACE   XK_BackSpace

    #define KEY_CONTROL     XK_Control_L
    #define KEY_MENU        XK_Alt_L
    #define KEY_ALT         KEY_MENU
    #define KEY_SHIFT       XK_Shift_L

    #define KEY_F1          XK_F1
    #define KEY_F2          XK_F2
    #define KEY_F3          XK_F3
    #define KEY_F4          XK_F4
    #define KEY_F5          XK_F5
    #define KEY_F6          XK_F6
    #define KEY_F7          XK_F7
    #define KEY_F8          XK_F8
    #define KEY_F9          XK_F9
    #define KEY_F10         XK_F10
    #define KEY_F11         XK_F11
    #define KEY_F12         XK_F12
    
//    #define KEY_PRINT_SCREEN    XK_Sys_Req
    #define KEY_SCROLL_LOCK     XK_Scroll_Lock
    #define KEY_PAUSE           XK_Pause

    #define NUMPAD_INSERT   XK_KP_Insert
    #define NUMPAD_END      XK_KP_End
    #define NUMPAD_DOWN     XK_KP_Down
    #define NUMPAD_PGDN     XK_KP_Next
    #define NUMPAD_LEFT     XK_KP_Left
    #define NUMPAD_BEGIN    XK_KP_Begin
    #define NUMPAD_RIGHT    XK_KP_Right
    #define NUMPAD_HOME     XK_KP_Home
    #define NUMPAD_UP       XK_KP_Up
    #define NUMPAD_PGUP     XK_KP_Prior


    #define MK_LBUTTON      0x0001  // left mouse button
    #define MK_RBUTTON      0x0002  // right - " -
    #define MK_SHIFT        0x0004  // shift modifier
    #define MK_CONTROL      0x0008  // control modifier
    #define MK_MBUTTON      0x0010  // middle mouse button
    #define MK_XBUTTON1     0x0020  // x mouse button 1
    #define MK_XBUTTON2     0x0040  // x mouse button 2
    typedef struct tagPOINT {int x, y;} POINT;
    typedef struct tagPOINTS{short int x, y;} POINTS;

#endif

#endif
