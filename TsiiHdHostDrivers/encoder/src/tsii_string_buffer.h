/*
 * tsii_string_buffer.h - fixed-size text buffer used to build the health XML (tsii_encoder.sys 1.0.9).
 *
 * Authors: The 3D Crew. Reconstruction; layout from the PDB (struct StringBuffer, 24 bytes),
 * method signatures from the decorated names (?Init@StringBuffer@@QAE_NHH@Z, ...).
 */
#ifndef _TSII_STRING_BUFFER_H_
#define _TSII_STRING_BUFFER_H_

class StringBuffer
{
public:
    bool Init(int size, int threshold);     /* 0x14CC0 */
    void Uninit(void);                      /* 0x14D80 */
    int  Write(char *buff, int len);        /* 0x14DB0 */
    void NullTerminate(void);               /* 0x14E80 */
    void Flush(void);                       /* 0x14EB0 */
    int  Read(char *buff, int len);         /* 0x14EE0 */
    int  Size(void);                        /* 0x14F40 */

private:
    void *_buff;            /* +0  pool tag 'stbf' */
    void *_tmpBuff;         /* +4  pool tag 'tmpb', allocated, never used or freed */
    char *_tail;            /* +8  next write position */
    int   _currSize;        /* +12 */
    int   _maxSize;         /* +16 */
    int   _threshold;       /* +20 flush when a write would pass this offset */
};
C_ASSERT(sizeof(StringBuffer) == 24);

#endif /* _TSII_STRING_BUFFER_H_ */
