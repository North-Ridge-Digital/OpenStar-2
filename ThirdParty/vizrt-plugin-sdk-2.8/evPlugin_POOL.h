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

#if ! defined( EV_PLUGIN_POOL_H )
#define EV_PLUGIN_POOL_H

#include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class SCENE;
class IMAGE;
class GEOMETRY;


// ---------------------------------------------------------------------
//  
// ---------------------------------------------------------------------
class POOL : public BASE
{
    public:
        // standard constructor
        POOL();
        
        // constructor that gets a pool
        POOL(const char *name);
        
        // copy constructor
        POOL(POOL &oldpool);
        
        // destructor
        ~POOL();
    
        // pool handling
        int GetPool(const char *name);
        int PoolExist(const char *name);
    
        // item handling
        int CreateItem(const char *name);  // creates a new item with <name>
        int SetName(const char *oldn, const char *newn);        // saves item under <name> in database
        int ItemExist(const char *name);   // checks if the item <name> exists
        int Save(const char *name);
        int SaveAs(const char *source, const char *target);  // saves <source> under <target>
        int Delete(const char *name);      // delete the item <name>
        int GetItem(const char *name, SCENE *item);           // get item out of db for scenes
        int GetItem(const char *name, IMAGE *item);           // get item out of db for images
        int GetItem(const char *name, GEOMETRY *item);           // get item out of db for GEOMETRY
        int DoneItem(GEOMETRY *item);

    private:
        int m_iPoolId;
};

#endif // EV_PLUGIN_POOL_H
