#include <immintrin.h>

#define TWICE128(x) _mm256_set_m128i((x), (x))
#define  LOAD256(p) _mm256_loadu_si256((const __m256i *)(p))
#define STORE256(p, v) _mm256_storeu_si256((__m256i *)(p), (v))

b32 cc8_avx(void* data, u32 length, u8* key, u64 iv, u8* cipher)
{
    if (!length || (length % 128)) return 0;
    
    // Each block starts as a 4x4 grid of 32-bit words:
    //       |  Col 0   |  Col 1   |  Col 2   |  Col 3
    // Row 0 | constant | constant | constant | constant
    // Row 1 | key      | key      | key      | key
    // Row 2 | key      | key      | key      | key
    // Row 3 | counter  | counter  | IV       | IV
    
    // 16 bytes for the constant
    __m128i j0_ = LOAD128(sigma);
    __m256i j0 = TWICE128(j0_);
    
    // 32 bytes for the key
    __m128i j1_ = LOAD128(key +  0);
    __m128i j2_ = LOAD128(key + 16);
    __m256i j1 = TWICE128(j1_);
    __m256i j2 = TWICE128(j2_);
    
    // 8 bytes for the counter + 8 bytes for the initialization vector
    __m256i  j3 = _mm256_set_epi64x(iv, 1, iv, 0);
    __m256i inc = _mm256_set_epi64x( 0, 2,  0, 2);
    
    u8* src = data;
    u8* dst = cipher;
    for (u8* opl = src + length; src < opl; src += 128, dst += 128)
    {
        __m256i x0 = j0;
        __m256i x1 = j1;
        __m256i x2 = j2;
        __m256i x3 = j3;
        
#define ADD256(a, b) _mm256_add_epi32(a, b)
#define ROT256(x, n)  _mm256_or_si256(_mm256_slli_epi32(x, n), _mm256_srli_epi32(x, (32 - (n)) & 31));
#define XOR256(a, b) _mm256_xor_si256(a, b)
        
#define QUARTERROUND256(a, b, c, d) Stmnt(a = ADD256(a, b); d = ROT256(XOR256(d, a), 16); \
                                          c = ADD256(c, d); b = ROT256(XOR256(b, c), 12); \
                                          a = ADD256(a, b); d = ROT256(XOR256(d, a),  8); \
                                          c = ADD256(c, d); b = ROT256(XOR256(b, c),  7))
        
#define LEFT1 _MM_SHUFFLE(0, 3, 2, 1)
#define LEFT2 _MM_SHUFFLE(1, 0, 3, 2)
#define LEFT3 _MM_SHUFFLE(2, 1, 0, 3)
#define SHUF256(x, l) _mm256_shuffle_epi32(x, l)
        
#define SWIZZLE256(a, b, c) Stmnt(a = SHUF256(a, LEFT1); \
                                  b = SHUF256(b, LEFT2); \
                                  c = SHUF256(c, LEFT3))
        
        for (i32 round = 8; round > 0; round -= 2)
        {
            QUARTERROUND256(x0, x1, x2, x3);
            SWIZZLE256(x1, x2, x3);
            QUARTERROUND256(x0, x1, x2, x3);
            SWIZZLE256(x3, x2, x1);
        }
        
        x0 = ADD256(x0, j0);
        x1 = ADD256(x1, j1);
        x2 = ADD256(x2, j2);
        x3 = ADD256(x3, j3);
        
        __m256i a0 = _mm256_permute2x128_si256(x0, x1, 0x20); // block A, row 0-1
        __m256i a1 = _mm256_permute2x128_si256(x2, x3, 0x20); // block A, row 2-3
        __m256i b0 = _mm256_permute2x128_si256(x0, x1, 0x31); // block B, row 0-1
        __m256i b1 = _mm256_permute2x128_si256(x2, x3, 0x31); // block B, row 2-3
        
        __m256i v0 = XOR256(a0, LOAD256(src +  0));
        __m256i v1 = XOR256(a1, LOAD256(src + 32));
        __m256i v2 = XOR256(b0, LOAD256(src + 64));
        __m256i v3 = XOR256(b1, LOAD256(src + 96));
        
        STORE256(dst +  0, v0);
        STORE256(dst + 32, v1);
        STORE256(dst + 64, v2);
        STORE256(dst + 96, v3);
        
        j3 = ADD256(j3, inc);
    }
    
    return 1;
}
