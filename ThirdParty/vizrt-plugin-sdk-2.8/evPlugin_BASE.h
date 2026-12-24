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

#if ! defined( EV_PLUGIN_BASE_H )
#define EV_PLUGIN_BASE_H

// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class CONTAINER;
class CAMERA;
class LIGHT;


//=========================================================================
// BASE CLASS: all objects inherit this base class
//=========================================================================
class BASE
{
    
public:
    int& id();
    int object_id;
    
    BASE();
    int valid();                // check with valid, if the object in plugin is valid (connection to viz)
    int set_changed(); 
	int GetLocation(const char **chLocation);  
	int LoadFromLocation(const char *chLocation);

    
    friend class CONTAINER;
    friend class CAMERA;
    friend class LIGHT;
};

#endif
