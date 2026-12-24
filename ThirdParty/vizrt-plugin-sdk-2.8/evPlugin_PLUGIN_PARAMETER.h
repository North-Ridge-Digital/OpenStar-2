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

#if ! defined( EV_PLUGIN_PLUGIN_PARAMETER_H )
#define EV_PLUGIN_PLUGIN_PARAMETER_H

// #include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class TEXT_CHARACTER_PROPERTY;

// ---------------------------------------------------------------------
//  
// ---------------------------------------------------------------------
//=========================================================================
// PLUGIN_PARAMETER OBJECT
//=========================================================================

/*
This class is used to get connection to the geometry and the function plugins - so you can
manipulate them within your plugin!
*/
class PLUGIN_PARAMETER
{
private:
    int     data_type;                              // type of parameter (float, int ...)
    char*   plugin_name;                            // name of geom plugin
    char*   field_name;                             // name of field in plugin
    int     byte_offset;                            // byte offset in data of plugin 
    int     m_iIndex ;                          // the index of the field in the  plugin 
    bool    m_bNotify ;         // should I Notify the pluign on change 
    int min_value;                                      // min value of parameter (when string -> length)
    int max_value;                                      // max value of parameter (when string -> length)
    int okay;                                       // flag if everything went okay
    union
    {
        float           f_data;                     // float_data
        int             i_data;                     // int_data
        bool            b_data;                     // bool_data
        unsigned long   l_data;                     // long_data
        char*           cp_data;                    // charpointer_data
        unsigned char*          ucp_data;           // ucharpointer_data
    } data;
    
   
public:
    PLUGIN_PARAMETER(char* plugin_name = 0, char* field_name = 0);
    PLUGIN_PARAMETER(PLUGIN_PARAMETER& old);

    
    ~PLUGIN_PARAMETER();
    int GetPluginParameterFieldsCount(char* plugin_name, int* nFields);
    int GetPluginParameterFields(char* plugin_name, char* pNames[], int nLimit, int* nItems);   //pNames Cannot be Changed !

    int Init(char* plugin_name, char* field_name);  // initialize a Plugin Parameter to a Plugin/Field
                                                    // does the same as the constructor
    void Cleanup();                                  // frees memory the Plugin Parameter has allocated.

    int setNotify();                        //enable Notify the target pluign when you change is value 
                                            // can be called only after Init 

    
    // is parameter valid 
    int     valid() const;

    // = operator 
    void operator=(const int);
    void operator=(const float);
    void operator=(const bool);
    void operator=(const char*);
    void operator=(const double);
    void operator=(const unsigned long);
    void operator=(const unsigned int);
    void operator=(TEXT_CHARACTER_PROPERTY&);
    void operator=(unsigned char*);
    
    // cast-operator 
    operator int()              const;
    operator float()            const;
    operator char*()            const;
    operator bool()             const;
    operator unsigned long()    const;
    operator double()           const;
    operator unsigned int()     const;
    operator unsigned char*()   const;

    // + operator
    float   operator+(const float)  const;
    int     operator+(const int)    const;
    double  operator+(const double) const;
    
    // - operator
    float   operator-(const float)  const;
    int     operator-(const int)    const;
    double  operator-(const double) const;

    bool    operator !=(PLUGIN_PARAMETER &) const;          //check if plugins have same type & same name & same value
    PLUGIN_PARAMETER & operator =(PLUGIN_PARAMETER &);      //assigment, set plugin data same as given

    void    print() const;                          // print the values of this class

    static int print_info();                        // print all parameters of all geom plugins

    static int print_info(char* plugin_name);       // print all parameters of the geom plugin 'plugin_name'

	enum type       
	{
		EV_FLOAT=1,
		EV_INT=2, 
		EV_BOOL=3, 
		EV_COLOR=4, 
		EV_RADIO=5,
		EV_PUSHBUTTON=6, 
		EV_FILE_SEL=7, 
		EV_STRING=8,
		EV_CHARACTER_PROPERTY=9,
		EV_TEXT = 11 ,
		EV_IMAGE =13,
		EV_FONT  =14,
		EV_CONT  = 16,
		EV_DATA=17
	};

    /********* only for internal use !!!! ******************/
    int     get_data_type()     { return data_type; }    /**/
    char*   get_plugin_name()   { return plugin_name; }  /**/
    int     get_byte_offset()   { return byte_offset; }  /**/
    void*   get_data()          { return &data; }        /**/
    float   get_data_float()    { return data.f_data; }  /**/
    int     get_data_int()      { return data.i_data; }  /**/
    bool    get_data_bool()     { return data.b_data; }  /**/
    unsigned long get_data_ulong() { return data.l_data;}/**/
    char*   get_data_charp()    { return data.cp_data;}  /**/
    unsigned char* get_data_ucharp()   { return data.ucp_data;} /**/
    int     get_max()           { return max_value; }            /**/
    int     get_min()           { return min_value; }            /**/
    int     get_index()         { return m_iIndex; }             /**/
    bool    get_notify()            { return m_bNotify; }            /**/
    void    init_data();                                 /**/
    void    initClean( void );  
    /********* only for internal use !!!! ******************/


    
};

#endif // EV_PLUGIN_PLUGIN_PARAMETER_H
