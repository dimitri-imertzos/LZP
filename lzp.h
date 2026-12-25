#ifndef LZP_H
#define LZP_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Returns number of bytes written to Out, or 0 if incompressible,
   or negative on error. Out must have room for Size bytes. */
int LZPEncode(unsigned char* In, unsigned int Size, unsigned char* Out,
              int MinLen, int HashSize, int Barrier, int SmallestLen);

/* Returns number of bytes written to Out. Out must be large enough
   to hold the original uncompressed data. */
int LZPDecode(unsigned char* In, unsigned int Size, unsigned char* Out,
              int MinLen, int HashSize, int Barrier, int SmallestLen);

#ifdef __cplusplus
}
#endif

#endif