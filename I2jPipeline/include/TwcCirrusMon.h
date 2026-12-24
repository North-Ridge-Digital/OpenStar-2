#ifndef I2J_RECON_TWCCIRRUSMON_H
#include <glib.h>   /* gboolean etc. (F5) */
#define I2J_RECON_TWCCIRRUSMON_H

/* ===========================================================================
 * TwcCirrusMon.h -- reconstructed interface of ../I2jGstLib/TwcCirrusMon.c
 *
 * Cirrus output-card statistics monitor (driver ioctl -> XML -> stats struct).
 * Types reconstructed from .debug_info (original header
 * ../I2jGstLib/TwcCirrusMon.h not recovered; +off = DWARF member offset).
 * TwcCirrusMonParam is declared in the .c at line 50 and is included here for
 * want of a better home.
 * ===========================================================================*/

#include <windows.h>

/* Reconstruction scaffolding: DWARF type universe umbrella (gate stand-in for the not-recovered TWC headers above). */
#include "TwcDwarfTypes.h"

/* ---- forward declarations (DWARF type universe) ---- */

/* ---- types (from .debug_info; +off = member byte offset) ---- */

/* ---- prototypes (entry addresses in I2JPipeline.exe) ---- */
DWORD WINAPI TwcCirrusMonThread(LPVOID lpParam);  /* ../I2jGstLib/TwcCirrusMon.c:381 ea=0x439370 */
void TwcCirrusMon_Dump(TwcCirrusMon * self);  /* ../I2jGstLib/TwcCirrusMon.c:165 ea=0x439944 */
void TwcCirrusMon_Init(TwcCirrusMon * self, HANDLE driver_handle);  /* ../I2jGstLib/TwcCirrusMon.c:78 ea=0x439794 */
int TwcCirrusMon_Start(TwcCirrusMon * self);  /* ../I2jGstLib/TwcCirrusMon.c:87 ea=0x4397b0 */
int TwcCirrusMon_WaitReady(TwcCirrusMon * self);  /* ../I2jGstLib/TwcCirrusMon.c:109 ea=0x439814 */
void xmlParse(TwcCirrusMon * self, const char * xml_text, int xml_len);  /* ../I2jGstLib/TwcCirrusMon.c:352 */
void xml_end_element(GMarkupParseContext * context, const gchar * element_name, gpointer user_data, GError * * error);  /* ../I2jGstLib/TwcCirrusMon.c:238 ea=0x4395ec */
void xml_error(GMarkupParseContext * context, GError * error, gpointer user_data);  /* ../I2jGstLib/TwcCirrusMon.c:324 ea=0x4395ac */
void xml_passthrough(GMarkupParseContext * context, const gchar * passthrough_text, gsize text_len, gpointer user_data, GError * * error);  /* ../I2jGstLib/TwcCirrusMon.c:310 ea=0x43936c */
void xml_start_element(GMarkupParseContext * context, const gchar * element_name, const gchar * * attribute_names, const gchar * * attribute_values, gpointer user_data, GError * * error);  /* ../I2jGstLib/TwcCirrusMon.c:210 ea=0x439714 */
void xml_text(GMarkupParseContext * context, const gchar * text, gsize text_len, gpointer user_data, GError * * error);  /* ../I2jGstLib/TwcCirrusMon.c:283 ea=0x4396b8 */

#endif /* I2J_RECON_TWCCIRRUSMON_H */
