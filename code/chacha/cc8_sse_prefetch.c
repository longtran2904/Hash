#include <immintrin.h>

#define  LOAD128(p) _mm_load_si128((const __m128i *)(p))
#define STORE128(p, v) _mm_store_si128((__m128i *)(p), (v))

b32 cc8_sse_prefetch(void* data, u32 length, u8* key, u64 iv, u8* cipher)
{
    if (!length || (length % 64)) return 0;
    
    // Each block starts as a 4x4 grid of 32-bit words:
    //       |  Col 0   |  Col 1   |  Col 2   |  Col 3
    // Row 0 | constant | constant | constant | constant
    // Row 1 | key      | key      | key      | key
    // Row 2 | key      | key      | key      | key
    // Row 3 | counter  | counter  | IV       | IV
    
    // 16 bytes for the constant
    __m128i j0 = LOAD128(sigma);
    
    // 32 bytes for the key
    __m128i j1 = LOAD128(key +  0);
    __m128i j2 = LOAD128(key + 16);
    
    // 8 bytes for the counter + 8 bytes for the initialization vector
    __m128i  j3 = _mm_set_epi64x(iv, 0);
    __m128i inc = _mm_set_epi64x( 0, 1);
    
    u8* src = data;
    u8* dst = cipher;
    
    __m128i next0 = LOAD128(src +  0);
    __m128i next1 = LOAD128(src + 16);
    __m128i next2 = LOAD128(src + 32);
    __m128i next3 = LOAD128(src + 48);
    
    for (u8* opl = src + length; src < opl; src += 64, dst += 64)
    {
        _mm_prefetch(src + 512, _MM_HINT_T0);
        __m128i s0 = next0;
        __m128i s1 = next1;
        __m128i s2 = next2;
        __m128i s3 = next3;
        
        if (src + 64 < opl)
        {
            next0 = LOAD128(src + 64);
            next1 = LOAD128(src + 80);
            next2 = LOAD128(src + 96);
            next3 = LOAD128(src +112);
        }
        
        __m128i x0 = j0;
        __m128i x1 = j1;
        __m128i x2 = j2;
        __m128i x3 = j3;
        
#define ADD128(a, b) _mm_add_epi32(a, b)
#define ROT128(x, n) _mm_or_si128(_mm_slli_epi32(x, n), _mm_srli_epi32(x, (32 - (n)) & 31));
#define XOR128(a, b) _mm_xor_si128(a, b)
        
#define QUARTERROUND128(a, b, c, d) Stmnt(a = ADD128(a, b); d = ROT128(XOR128(d, a), 16); \
                                          c = ADD128(c, d); b = ROT128(XOR128(b, c), 12); \
                                          a = ADD128(a, b); d = ROT128(XOR128(d, a),  8); \
                                          c = ADD128(c, d); b = ROT128(XOR128(b, c),  7))
        
#define LEFT1 _MM_SHUFFLE(0, 3, 2, 1)
#define LEFT2 _MM_SHUFFLE(1, 0, 3, 2)
#define LEFT3 _MM_SHUFFLE(2, 1, 0, 3)
#define SHUF128(x, l) _mm_shuffle_epi32(x, l)
#define SWIZZLE128(a, b, c) Stmnt(a = SHUF128(a, LEFT1); \
                                  b = SHUF128(b, LEFT2); \
                                  c = SHUF128(c, LEFT3))
        
        for (i32 round = 8; round > 0; round -= 2)
        {
            QUARTERROUND128(x0, x1, x2, x3);
            SWIZZLE128(x1, x2, x3);
            QUARTERROUND128(x0, x1, x2, x3);
            SWIZZLE128(x3, x2, x1);
        }
        
        x0 = ADD128(x0, j0);
        x1 = ADD128(x1, j1);
        x2 = ADD128(x2, j2);
        x3 = ADD128(x3, j3);
        
        STORE128(dst +  0, XOR128(x0, s0));
        STORE128(dst + 16, XOR128(x1, s1));
        STORE128(dst + 32, XOR128(x2, s2));
        STORE128(dst + 48, XOR128(x3, s3));
        
        j3 = ADD128(j3, inc);
    }
    
    return 1;
}
