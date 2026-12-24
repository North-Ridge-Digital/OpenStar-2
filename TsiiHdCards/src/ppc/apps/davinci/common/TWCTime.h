/*
 * TWCTime.h - time helpers of the TWC common library.
 */
#ifndef TWCTIME_H
#define TWCTIME_H

#ifdef __cplusplus
extern "C" {
#endif

void TWCTimeInit(void);
void TWCSleep(unsigned long long ns);
unsigned long long TWCTicks(void);

#ifdef __cplusplus
}
#endif
#endif
