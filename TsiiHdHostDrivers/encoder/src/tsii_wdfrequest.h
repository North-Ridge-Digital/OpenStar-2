/*
 * tsii_wdfrequest.h - manual-queue search helper (tsii_encoder.sys 1.0.9).
 *
 * Authors: The 3D Crew. Reconstruction.
 */
#ifndef _TSII_WDFREQUEST_H_
#define _TSII_WDFREQUEST_H_

extern "C" {

NTSTATUS TsiiGetPendingIoctlRequest(WDFQUEUE Queue, ULONG FunctionCode, WDFREQUEST *Request);

}

#endif /* _TSII_WDFREQUEST_H_ */
