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

#if ! defined( EV_PLUGIN_SENSOR_CHANNEL_H )
#define EV_PLUGIN_SENSOR_CHANNEL_H

// #include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------

// ---------------------------------------------------------------------
//  
// ---------------------------------------------------------------------
//=========================================================================
// SENSOR_CHANNEL OBJECT
//=========================================================================
class SENSOR_CHANNEL
{
public:
    SENSOR_CHANNEL()
        : object_id( -1 )
    {}
    

    // get the id of a channel using the name of the sensor and the channel
    // the SENSOR_CHANNEL object points to that channel if the call was successful
    // a sensor channel has a sensor name and a sensor channel
    // the sensor name is used to group channels to one device.
    // e.g. a sensor "Joystick" can have several channels "Horizontal", "Vertical", "Button1"...
    int get_sensor(const char *sensor_name, const char* channel_name); 

    // get the id of a a free channel (active flag==false)
    // the SENSOR_CHANNEL object points to that channel if the call was successful
    int get_free_sensor(void); 

    // get a free sensor and set the type, sensor_name and channel_name.
    int register_new_sensor(const char* sensor_name, const char* channel_name, int type);


    // change the sensor active flag. Is this channel in use, or is it free
    int set_active(bool active);
    int get_active(bool* active);
    
    // the type describes the dataformat of the channel
    enum SensorDataType {
        UNDEFINED, BOOL, INT, FLOAT, DOUBLE
    };
    int set_type(int type);
    int get_type(int* type);
    
    
    // change sensor name and channel name
    int set_sensor_name(const char* name);
    int get_sensor_name(const char** name);

    int set_channel_name(const char* name);
    int get_channel_name(const char** name);


    // put data into a channel and get data out of it
    int set_data_bool(bool data);
    int get_data_bool(bool* data);
    int set_data_int(int data);
    int get_data_int(int* data);
    int set_data_float(float data);
    int get_data_float(float* data);
    int set_data_double(double data);
    int get_data_double(double* data);
    
    int valid(); // check with valid, if the object in plugin is valid (connection to viz)
    
private:
    int object_id;
};


#endif // EV_PLUGIN_SENSOR_CHANNEL_H
