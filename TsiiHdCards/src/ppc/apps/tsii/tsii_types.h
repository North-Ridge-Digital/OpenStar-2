/*
 * tsii_types.h - Windows type names used by the shared host/card message headers
 * (src/common/messages/tsii_msg_structures.h, tsii_user_msg_structure.h), mapped for the
 * user-space tsii.x build.
 *
 * INFERRED: the card's user-space mapping header is not named anywhere in tsii.x (a file
 * holding only #defines leaves no trace in a stripped binary). The kernel side uses
 * src/ppc/twccommon/inc/tsii_linux_types.h (macros onto u8/u16/u32); this is the same
 * mapping onto <stdint.h> types. Include it before tsii_msg_structures.h.
 */
#ifndef TSII_TYPES_H
#define TSII_TYPES_H

#include <stdint.h>

#ifndef BYTE
#define BYTE          uint8_t
#define UCHAR         uint8_t
#define UINT16        uint16_t
#define UINT32        uint32_t
#define PUCHAR        uint8_t *
#define LARGE_INTEGER uint64_t
#endif

#endif /* TSII_TYPES_H */
