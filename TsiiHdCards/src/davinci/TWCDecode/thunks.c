/* TWCDecode: IDA thunk j_Global_exit @ 0x148f0 (a single branch to Global_exit, Codec Engine runtime,
 * third party, statically linked). Kept as a thunk so the body that calls it compiles. */
#include "hexrays_compat.h"
#include "gen/twc_gen.h"
int j_Global_exit(int a1) { Global_exit(a1); return 0; }  /* 0x148f0, 4 bytes; INFERRED signature */
