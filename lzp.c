#include <stdlib.h>
#include <string.h>
#include "lzp.h"

#define LZP_ERR_NOMEM (-1)

typedef unsigned char  BYTE;
typedef unsigned int   UINT;

#if defined(_MSC_VER)
  #include <stdlib.h>
  #define ROR(x,n) _lrotr((unsigned long)(x),(n))
#else
  static unsigned ROR(unsigned w, int i) {
      i &= 31;
      return i ? ((w >> i) | (w << (32 - i))) : w;
  }
#endif

#define LZP_MATCH_FLAG 0xB5

static unsigned int  lzpGet(BYTE* p)          { unsigned int v; memcpy(&v, p-4, 4); return v; }
static void          lzpSet(BYTE* p, UINT v)  { memcpy(p-4, &v, 4); }
static UINT lzpH(UINT c, BYTE* p, int HashMask) {
    return (c + 5*ROR(c,17) + 3*lzpGet(p-1)) & HashMask;
}

/* --- shared prologue, expanded manually so both fns stay readable --- */
#define LZP_INIT(HashSize, Pattern)                                  \
    UINT i, k, n1 = 1, n = 1, HashMask = HashSize - 1;               \
    BYTE *p, *InEnd = In + Size, *OutStart = Out;                    \
    BYTE **HTable = (BYTE**) malloc((size_t)HashSize * sizeof(BYTE*));\
    if (HTable == NULL) return LZP_ERR_NOMEM;                        \
    for (i = 0; i < (UINT)HashSize; i++) HTable[i] = (Pattern) + 5;  \
    lzpSet(Out+4, lzpGet(In+4));                                     \
    lzpSet(Out+8, lzpGet(In+8));                                     \
    Out += 12; In += 12;                                             \
    i = lzpGet(In); lzpSet(Out, i);                                  \
    k = lzpH(i, Out, HashMask);

int LZPEncode(BYTE* In, UINT Size, BYTE* Out, int MinLen, int HashSize,
              int Barrier, int SmallestLen)
{
    BYTE* OutEnd = Out + Size;
    if (Size < 32) return 0;
    {
        LZP_INIT(HashSize, In)
        do {
            int ml;
            p = HTable[k];
            if (!--n) { HTable[k] = In; n = n1; }

            if (i != lzpGet(p)) {
                *Out++ = *In++;
            } else if ((ml = (In - p > Barrier ? SmallestLen : MinLen)),
                       (In + ml <= InEnd && lzpGet(p+ml) == lzpGet(In+ml))) {

                for (i = 4; In + i <= InEnd && lzpGet(p+i) == lzpGet(In+i); i += 4)
                    ;
                for (i -= 4; In + i < InEnd && In[i] == p[i]; i++)
                    ;
                if (i < (UINT)ml) goto MATCH_NOT_FOUND;

                HTable[k] = In;
                n1 += (In - p > (n1+1)*(long)HashSize && n1 < 7);
                *Out++ = LZP_MATCH_FLAG;
                k = i; In += i;
                for (i -= ml; i >= 254 && Out < OutEnd; i -= 254)
                    *--OutEnd = 0;
                *--OutEnd = (BYTE)(i + 1);
                while ((int)(k -= 2*n1 + 1) > 0)
                    HTable[lzpH(lzpGet(In-k), In-k, HashMask)] = In - k;
            } else {
MATCH_NOT_FOUND:
                if ((*Out++ = *In++) == LZP_MATCH_FLAG)
                    *--OutEnd = 255;
            }
            i = lzpGet(In);
            k = lzpH(i, In, HashMask);
        } while (In < InEnd && Out < OutEnd);

        free(HTable);
        if (Out >= OutEnd) return 0;
        memmove(Out, OutEnd, (size_t)(OutStart + Size - OutEnd));
        return (int)(Size - (UINT)(OutEnd - Out));
    }
}

int LZPDecode(BYTE* In, UINT Size, BYTE* Out, int MinLen, int HashSize,
              int Barrier, int SmallestLen)
{
    LZP_INIT(HashSize, Out)
    do {
        if (*In++ != LZP_MATCH_FLAG) {
            if (!--n) { HTable[k] = Out; n = n1; }
            *Out++ = In[-1];
        } else {
            p = HTable[k];
            if (!--n) { HTable[k] = Out; n = n1; }
            if (i != lzpGet(p) || *--InEnd == 255) {
                *Out++ = In[-1];
            } else {
                HTable[k] = Out;
                n1 += (Out - p > (n1+1)*(long)HashSize && n1 < 7);
                for (i = (UINT)((Out - p > Barrier ? SmallestLen : MinLen) - 1);
                     *InEnd == 0; InEnd--)
                    i += 254;
                i += *InEnd;
                k = 2*n1 + 2;
                do {
                    if (!--k) { k = 2*n1 + 1; HTable[lzpH(lzpGet(Out), Out, HashMask)] = Out; }
                    *Out++ = *p++;
                } while (--i);
            }
        }
        i = lzpGet(Out);
        k = lzpH(i, Out, HashMask);
    } while (In < InEnd);

    free(HTable);
    return (int)(Out - OutStart);
}