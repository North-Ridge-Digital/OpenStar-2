/*
 * tsii_precomp.h - common include for tsii_ndis.sys 1.0.9, the NDIS 5.1 miniport (on KMDF) that
 * The 3D Crew wrote for the IntelliStar 2 HD. It presents the IP datagrams the TSTORM2 card
 * forwards up the PCIe link (PACKET/UPSTR_IP_PKT, the "twcdata" stream) to Windows as an
 * Ethernet adapter; see ../../docs/DEVICE_STACK.md.
 *
 * Reconstruction of c:\twc\he\thunderstorm\v1.1.0\src\driver\tsii_ndis_driver_project\
 * tsii_ndis_driver_project\sys\tsii_precomp.h (name from the PDB; text reconstructed).
 * The driver is built on the WDK 7600 KMDF "ndisedge" sample (NDIS-WDM miniport with
 * WdfDeviceMiniportCreate): MP_ADAPTER, RCB/TCB, NICxxx/MPxxx names and the debug strings
 * follow it (INFERRED from names and layouts; the sample is not in this repository).
 */
#ifndef _TSII_PRECOMP_H_
#define _TSII_PRECOMP_H_

#include <ndis.h>
#include <wdf.h>
#include <wdfminiport.h>
#include <ntstrsafe.h>

#include "tsii_types.h"
#include "tsii_guids.h"
#include "tsii_bus_to_ndis_interface.h"
#include "nuiouser.h"

/*
 * Checked-build assertion forms of WDK 7600, with the original's source paths and line numbers.
 * The strings are evidence (they are in the image); the rebuilt files have a different layout,
 * so the line is given explicitly instead of __LINE__.
 */
#define TSII_SRC_DIR "c:\\twc\\he\\thunderstorm\\v1.1.0\\src\\driver\\tsii_ndis_driver_project\\tsii_ndis_driver_project\\sys\\"

#define TSII_ASSERT(exp, line) \
    ((!(exp)) ? (RtlAssert((PVOID)#exp, (PVOID)TSII_THIS_FILE, (line), NULL), FALSE) : TRUE)

#define TSII_ASSERTMSG(msg, exp, line) \
    ((!(exp)) ? (RtlAssert((PVOID)#exp, (PVOID)TSII_THIS_FILE, (line), (PCHAR)(msg)), FALSE) : TRUE)

/* WDK 7600 PAGED_CODE() under DBG: KdPrint, then PAGED_ASSERT(FALSE), whose text is "0" */
#define TSII_PAGED_CODE(line)                                                       \
    {                                                                               \
        if (KeGetCurrentIrql() > APC_LEVEL) {                                       \
            DbgPrint("EX: Pageable code called at IRQL %d\n", KeGetCurrentIrql());  \
            TSII_ASSERT(0, line);                                                   \
        }                                                                           \
    }

#include "tsii_ndis.h"
#include "tsii_receive.h"

#endif /* _TSII_PRECOMP_H_ */
