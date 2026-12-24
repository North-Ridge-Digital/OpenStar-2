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

#if ! defined( EV_PLUGIN_GUI_COMMANDS_H )
#define EV_PLUGIN_GUI_COMMANDS_H

// #include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class CONTAINER;

// ---------------------------------------------------------------------
//  
// ---------------------------------------------------------------------
// these calls update/modify the GUI. e.g. If you assign a material (or change it) of a container
// and you want the GUI to be updated, use "container_editor_update(container)". This will force the
// Container Editor in the GUI to be redrawn. If you add/delete containers from the scenetree use
// "tree_editor_update()" to have the tree editor redrawn.

class GUI_COMMANDS {
public:

    static int tree_editor_update();
    
    static int container_editor_update(CONTAINER&);
    
    static int container_editor_recompute(CONTAINER&);
    
    // close or open the tree underneeth container
    static int container_set_open(CONTAINER&, bool);
    static int container_get_open(CONTAINER&, bool*);
        
    // send error to log
    static int send_error_msg(char*);
    
    // send command
    static int send_command(char *);
    
    // IMPORTANT: if you use show_working_dialog: DON'T FORGET TO CLOSE THE WORKING DIALOG
    // AGAIN - if you don't close the working dialog, the GUI is locked until timeout (about 60 sec) !!!!!!
    // show working dialog("") => only busy-clock is shown
    // If your action is long you should consider to call show_working_dialog("Text") every few seconds
    // you dont have to do a close_working_dialog() before you send the next show_working_dialog("Text"), if 
    // a working dialog is active, a show_working_dialog("Text") will update it
    static int show_working_dialog(char* msg);
    static int close_working_dialog();
};


#endif // EV_PLUGIN_GUI_COMMANDS_H
