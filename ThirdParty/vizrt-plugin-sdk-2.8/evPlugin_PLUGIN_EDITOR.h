/*! @file evPlugin_PLUGIN_EDITOR.h
 * @brief this file is part of the plugin library.
 *
 */

/**=============================================================================**
 **                                                                             **
 ** Copyright 2006 PEAK software technologies GmbH                              **
 ** All Rights Reserved.                                                        **
 **                                                                             **
 ** This is PROPRIETARY SOURCE CODE of PEAK software technologies GmbH;         **
 ** the contents of this file may not be disclosed to third parties, copied or  **
 ** duplicated in any form, in whole or in part, without the prior written      **
 ** permission of PEAK software technologies GmbH                               **
 **                                                                             **
 **=============================================================================**/

/*  CAUTION: 
 *  --------
 *  This file contains no user-modifiable data
 *  Under no circumstances change anything in this file without an
 *  explicit order from an employee of PEAK software technologies GmbH
 *
 */

#if ! defined( EV_PLUGIN_PLUGIN_EDITOR_H )
#define EV_PLUGIN_PLUGIN_EDITOR_H

#ifdef _WIN32
#include <windows.h>
#endif

#include "evPlugin_BASE.h"

// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------



// ---------------------------------------------------------------------
//  
// ---------------------------------------------------------------------
class PLUGIN_EDITOR
{
public:
    static bool open_embedded_window(const char* title);
    static HWND get_embedded_window_handle();
    static bool close_embedded_window();
};


#endif // EV_PLUGIN_PLUGIN_EDITOR_H

