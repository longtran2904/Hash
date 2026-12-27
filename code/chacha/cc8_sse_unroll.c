#include <immintrin.h>

#define  LOAD128(p) _mm_load_si128((const __m128i *)(p))
#define STORE128(p, v) _mm_store_si128((__m128i *)(p), (v))

b32 cc8_sse_unroll(void* data, u32 length, u8* key, u64 iv, u8* cipher)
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
    __m128i  j4 = _mm_set_epi64x(iv, 1);
    __m128i inc = _mm_set_epi64x( 0, 2);
    
    u8* src = data;
    u8* dst = cipher;
    for (u8* opl = src + length; src < opl; src += 128, dst += 128)
    {
        __m128i x0 = j0; __m128i x4 = j0;
        __m128i x1 = j1; __m128i x5 = j1;
        __m128i x2 = j2; __m128i x6 = j2;
        __m128i x3 = j3; __m128i x7 = j4;
        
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
            QUARTERROUND128(x4, x5, x6, x7);
            SWIZZLE128(x1, x2, x3);
            SWIZZLE128(x5, x6, x7);
            
            QUARTERROUND128(x0, x1, x2, x3);
            QUARTERROUND128(x4, x5, x6, x7);
            SWIZZLE128(x3, x2, x1);
            SWIZZLE128(x7, x6, x5);
        }
        
        x0 = ADD128(x0, j0); x4 = ADD128(x4, j0);
        x1 = ADD128(x1, j1); x5 = ADD128(x5, j1);
        x2 = ADD128(x2, j2); x6 = ADD128(x6, j2);
        x3 = ADD128(x3, j3); x7 = ADD128(x7, j4);
        
        __m128i v0 = XOR128(x0, LOAD128(src +  0));
        __m128i v1 = XOR128(x1, LOAD128(src + 16));
        __m128i v2 = XOR128(x2, LOAD128(src + 32));
        __m128i v3 = XOR128(x3, LOAD128(src + 48));
        __m128i v4 = XOR128(x4, LOAD128(src + 64));
        __m128i v5 = XOR128(x5, LOAD128(src + 80));
        __m128i v6 = XOR128(x6, LOAD128(src + 96));
        __m128i v7 = XOR128(x7, LOAD128(src +112));
        
        STORE128(dst +  0, v0);
        STORE128(dst + 16, v1);
        STORE128(dst + 32, v2);
        STORE128(dst + 48, v3);
        STORE128(dst + 64, v4);
        STORE128(dst + 80, v5);
        STORE128(dst + 96, v6);
        STORE128(dst +112, v7);
        
        j3 = ADD128(j3, inc);
        j4 = ADD128(j4, inc);
    }
    
    return 1;
}
