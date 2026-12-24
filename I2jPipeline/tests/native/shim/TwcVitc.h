/* tests/native shim: prototypes of include/TwcVitc.h without the
 * TwcDwarfTypes.h (GStreamer) type universe. */
#include <glib.h>
#include <windows.h>
#include <stdio.h>
unsigned int VitcFromTod(void);
unsigned int serialTcToVitc(unsigned int stc, int drop);
unsigned int vitcToNextValidSerialTc(unsigned int vitc, int drop);
unsigned int vitcToSerialTc(unsigned int vitc, int drop);
