/*
 * tsii_string_buffer.h - StringBuffer, the bounded append buffer tsii_bus.sys 1.0.9 (The 3D Crew)
 * builds the health XML in (HealthInfo.infoBuffer). Over the threshold it starts again from the
 * beginning, keeping the most recent information.
 */
#ifndef _TSII_STRING_BUFFER_H_
#define _TSII_STRING_BUFFER_H_

#define STRING_BUFFER_POOL_TAG      'fbts'      /* 0x66627473, "stbf" in memory */
#define STRING_BUFFER_TMP_POOL_TAG  'bpmt'      /* 0x62706D74, "tmpb" */

/* PDB: struct StringBuffer, 24 bytes */
class StringBuffer
{
public:
    bool    Init(int size, int threshold);
    VOID    Uninit(VOID);
    int     Write(char *buff, int len);
    VOID    NullTerminate(VOID);
    VOID    Flush(VOID);
    int     Read(char *buff, int len);
    int     Size(VOID);

private:
    PVOID   _buff;
    PVOID   _tmpBuff;
    char *  _tail;
    int     _currSize;
    int     _maxSize;
    int     _threshold;
};

#endif /* _TSII_STRING_BUFFER_H_ */
