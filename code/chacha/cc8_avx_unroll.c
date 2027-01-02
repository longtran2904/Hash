#include <immintrin.h>

b32 cc8_avx_x2(void* data, u32 length, u8* key, u64 iv, u8* cipher)
{
    if (!length || (length % 256)) return 0;
    
    // Each block starts as a 4x4 grid of 32-bit words:
    //       |  Col 0   |  Col 1   |  Col 2   |  Col 3
    // Row 0 | constant | constant | constant | constant
    // Row 1 | key      | key      | key      | key
    // Row 2 | key      | key      | key      | key
    // Row 3 | counter  | counter  | IV       | IV
    
    // 16 bytes for the constant
    __m256i j0 = BCAST256(sigma);
    
    // 32 bytes for the key
    __m256i j1 = BCAST256(key +  0);
    __m256i j2 = BCAST256(key + 16);
    
    // 8 bytes for the counter + 8 bytes for the initialization vector
    __m256i  j3 = _mm256_set_epi64x(iv, 1, iv, 0);
    __m256i  j4 = _mm256_set_epi64x(iv, 3, iv, 2);
    __m256i inc = _mm256_set_epi64x( 0, 4,  0, 4);
    
    u8* src = data;
    u8* dst = cipher;
    for (u8* opl = src + length; src < opl; src += 256, dst += 256)
    {
        __m256i x0 = j0; __m256i x4 = j0;
        __m256i x1 = j1; __m256i x5 = j1;
        __m256i x2 = j2; __m256i x6 = j2;
        __m256i x3 = j3; __m256i x7 = j4;
        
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
            QUARTERROUND256(x4, x5, x6, x7);
            SWIZZLE256(x1, x2, x3);
            SWIZZLE256(x5, x6, x7);
            QUARTERROUND256(x0, x1, x2, x3);
            QUARTERROUND256(x4, x5, x6, x7);
            SWIZZLE256(x3, x2, x1);
            SWIZZLE256(x7, x6, x5);
        }
        
        x0 = ADD256(x0, j0); x4 = ADD256(x4, j0);
        x1 = ADD256(x1, j1); x5 = ADD256(x5, j1);
        x2 = ADD256(x2, j2); x6 = ADD256(x6, j2);
        x3 = ADD256(x3, j3); x7 = ADD256(x7, j4);
        
#define PERM256(a, b, i) _mm256_permute2x128_si256((a), (b), (i))
#define SWIZZLEBLOCK256(a, b, c, d) Stmnt(__m256i _a0 = PERM256(a, b, 0x20); \
                                          __m256i _a1 = PERM256(c, d, 0x20); \
                                          __m256i _b0 = PERM256(a, b, 0x31); \
                                          __m256i _b1 = PERM256(c, d, 0x31); \
                                          a = _a0; b = _a1; c = _b0; d = _b1)
        
        // Before: x0 = [ Row 0 Block A | Row 0 Block B ]
        //         x1 = [ Row 1 Block A | Row 1 Block B ]
        //         x2 = [ Row 2 Block A | Row 2 Block B ]
        //         x3 = [ Row 3 Block A | Row 4 Block B ]
        SWIZZLEBLOCK256(x0, x1, x2, x3);
        SWIZZLEBLOCK256(x4, x5, x6, x7);
        // After:  x0 = [ Row 0 Block A | Row 1 Block A ]
        //         x1 = [ Row 2 Block A | Row 3 Block A ]
        //         x2 = [ Row 0 Block B | Row 1 Block B ]
        //         x3 = [ Row 2 Block B | Row 3 Block B ]
        
        __m256i v0 = XOR256(x0, LOAD256(src +   0));
        __m256i v1 = XOR256(x1, LOAD256(src +  32));
        __m256i v2 = XOR256(x2, LOAD256(src +  64));
        __m256i v3 = XOR256(x3, LOAD256(src +  96));
        __m256i v4 = XOR256(x4, LOAD256(src + 128));
        __m256i v5 = XOR256(x5, LOAD256(src + 160));
        __m256i v6 = XOR256(x6, LOAD256(src + 192));
        __m256i v7 = XOR256(x7, LOAD256(src + 224));
        
        STORE256(dst +   0, v0);
        STORE256(dst +  32, v1);
        STORE256(dst +  64, v2);
        STORE256(dst +  96, v3);
        STORE256(dst + 128, v4);
        STORE256(dst + 160, v5);
        STORE256(dst + 192, v6);
        STORE256(dst + 224, v7);
        
        j3 = ADD256(j3, inc);
        j4 = ADD256(j4, inc);
    }
    
    return 1;
}

b32 cc8_avx_x4(void* data, u32 length, u8* key, u64 iv, u8* cipher)
{
    if (!length || (length % 512)) return 0;
    
    __m256i si = BCAST256(sigma);
    __m256i k0 = BCAST256(key +  0);
    __m256i k1 = BCAST256(key + 16);
    
    __m256i j0 = _mm256_set_epi64x(iv, 1, iv, 0);
    __m256i j1 = _mm256_set_epi64x(iv, 3, iv, 2);
    __m256i j2 = _mm256_set_epi64x(iv, 5, iv, 4);
    __m256i j3 = _mm256_set_epi64x(iv, 7, iv, 6);
    
    u8* src = data;
    u8* dst = cipher;
    __m256i step = _mm256_set_epi64x(0, 8, 0, 8);
    
    for (u8* opl = src + length; src < opl; src += 512, dst += 512)
    {
#define SET4x8(a, b, c, d, counter) \
    __m256i a = si; \
    __m256i b = k0; \
    __m256i c = k1; \
    __m256i d = counter;
        
        SET4x8(a0, a1, a2, a3, j0);
        SET4x8(b0, b1, b2, b3, j1);
        SET4x8(c0, c1, c2, c3, j2);
        SET4x8(d0, d1, d2, d3, j3);
        
        for (i32 round = 8; round > 0; round -= 2)
        {
            QUARTERROUND256(a0, a1, a2, a3);
            QUARTERROUND256(b0, b1, b2, b3);
            QUARTERROUND256(c0, c1, c2, c3);
            QUARTERROUND256(d0, d1, d2, d3);
            
            SWIZZLE256(a1, a2, a3);
            SWIZZLE256(b1, b2, b3);
            SWIZZLE256(c1, c2, c3);
            SWIZZLE256(d1, d2, d3);
            
            QUARTERROUND256(a0, a1, a2, a3);
            QUARTERROUND256(b0, b1, b2, b3);
            QUARTERROUND256(c0, c1, c2, c3);
            QUARTERROUND256(d0, d1, d2, d3);
            
            SWIZZLE256(a3, a2, a1);
            SWIZZLE256(b3, b2, b1);
            SWIZZLE256(c3, c2, c1);
            SWIZZLE256(d3, d2, d1);
        }
        
#define ADD4x8(a, b, c, d, counter) Stmnt(a = ADD256(a, si); \
                                          b = ADD256(b, k0); \
                                          c = ADD256(c, k1); \
                                          d = ADD256(d, counter))
        ADD4x8(a0, a1, a2, a3, j0);
        ADD4x8(b0, b1, b2, b3, j1);
        ADD4x8(c0, c1, c2, c3, j2);
        ADD4x8(d0, d1, d2, d3, j3);
        
        SWIZZLEBLOCK256(a0, a1, a2, a3);
        SWIZZLEBLOCK256(b0, b1, b2, b3);
        SWIZZLEBLOCK256(c0, c1, c2, c3);
        SWIZZLEBLOCK256(d0, d1, d2, d3);
        
#define ENC4x8(a, b, c, d, src, dst) Stmnt(STORE256((dst) +  0, XOR256(a, LOAD256((src) +  0))); \
                                           STORE256((dst) + 32, XOR256(b, LOAD256((src) + 32))); \
                                           STORE256((dst) + 64, XOR256(c, LOAD256((src) + 64))); \
                                           STORE256((dst) + 96, XOR256(d, LOAD256((src) + 96))))
        ENC4x8(a0, a1, a2, a3, src +   0, dst +   0);
        ENC4x8(b0, b1, b2, b3, src + 128, dst + 128);
        ENC4x8(c0, c1, c2, c3, src + 256, dst + 256);
        ENC4x8(d0, d1, d2, d3, src + 384, dst + 384);
        
        j0 = ADD256(j0, step);
        j1 = ADD256(j1, step);
        j2 = ADD256(j2, step);
        j3 = ADD256(j3, step);
    }
    
    return 1;
}

b32 cc8_avx_x8(void* data, u32 length, u8* key, u64 iv, u8* cipher)
{
    if (!length || (length % 1024)) return 0;
    
    __m256i si = BCAST256(sigma);
    __m256i k0 = BCAST256(key +  0);
    __m256i k1 = BCAST256(key + 16);
    
    __m256i j0 = _mm256_set_epi64x(iv,  1, iv,  0);
    __m256i j1 = _mm256_set_epi64x(iv,  3, iv,  2);
    __m256i j2 = _mm256_set_epi64x(iv,  5, iv,  4);
    __m256i j3 = _mm256_set_epi64x(iv,  7, iv,  6);
    __m256i j4 = _mm256_set_epi64x(iv,  9, iv,  8);
    __m256i j5 = _mm256_set_epi64x(iv, 11, iv, 10);
    __m256i j6 = _mm256_set_epi64x(iv, 13, iv, 12);
    __m256i j7 = _mm256_set_epi64x(iv, 15, iv, 14);
    
    u8* src = data;
    u8* dst = cipher;
    __m256i step = _mm256_set_epi64x(0, 16, 0, 16);
    
    for (u8* opl = src + length; src < opl; src += 1024, dst += 1024)
    {
        SET4x8(a0, a1, a2, a3, j0);
        SET4x8(b0, b1, b2, b3, j1);
        SET4x8(c0, c1, c2, c3, j2);
        SET4x8(d0, d1, d2, d3, j3);
        SET4x8(e0, e1, e2, e3, j4);
        SET4x8(f0, f1, f2, f3, j5);
        SET4x8(g0, g1, g2, g3, j6);
        SET4x8(h0, h1, h2, h3, j7);
        
        for (i32 round = 8; round > 0; round -= 2)
        {
            QUARTERROUND256(a0, a1, a2, a3);
            QUARTERROUND256(b0, b1, b2, b3);
            QUARTERROUND256(c0, c1, c2, c3);
            QUARTERROUND256(d0, d1, d2, d3);
            QUARTERROUND256(e0, e1, e2, e3);
            QUARTERROUND256(f0, f1, f2, f3);
            QUARTERROUND256(g0, g1, g2, g3);
            QUARTERROUND256(h0, h1, h2, h3);
            
            SWIZZLE256(a1, a2, a3);
            SWIZZLE256(b1, b2, b3);
            SWIZZLE256(c1, c2, c3);
            SWIZZLE256(d1, d2, d3);
            SWIZZLE256(e1, e2, e3);
            SWIZZLE256(f1, f2, f3);
            SWIZZLE256(g1, g2, g3);
            SWIZZLE256(h1, h2, h3);
            
            QUARTERROUND256(a0, a1, a2, a3);
            QUARTERROUND256(b0, b1, b2, b3);
            QUARTERROUND256(c0, c1, c2, c3);
            QUARTERROUND256(d0, d1, d2, d3);
            QUARTERROUND256(e0, e1, e2, e3);
            QUARTERROUND256(f0, f1, f2, f3);
            QUARTERROUND256(g0, g1, g2, g3);
            QUARTERROUND256(h0, h1, h2, h3);
            
            SWIZZLE256(a3, a2, a1);
            SWIZZLE256(b3, b2, b1);
            SWIZZLE256(c3, c2, c1);
            SWIZZLE256(d3, d2, d1);
            SWIZZLE256(e3, e2, e1);
            SWIZZLE256(f3, f2, f1);
            SWIZZLE256(g3, g2, g1);
            SWIZZLE256(h3, h2, h1);
        }
        
        ADD4x8(a0, a1, a2, a3, j0);
        ADD4x8(b0, b1, b2, b3, j1);
        ADD4x8(c0, c1, c2, c3, j2);
        ADD4x8(d0, d1, d2, d3, j3);
        ADD4x8(e0, e1, e2, e3, j4);
        ADD4x8(f0, f1, f2, f3, j5);
        ADD4x8(g0, g1, g2, g3, j6);
        ADD4x8(h0, h1, h2, h3, j7);
        
        SWIZZLEBLOCK256(a0, a1, a2, a3);
        SWIZZLEBLOCK256(b0, b1, b2, b3);
        SWIZZLEBLOCK256(c0, c1, c2, c3);
        SWIZZLEBLOCK256(d0, d1, d2, d3);
        SWIZZLEBLOCK256(e0, e1, e2, e3);
        SWIZZLEBLOCK256(f0, f1, f2, f3);
        SWIZZLEBLOCK256(g0, g1, g2, g3);
        SWIZZLEBLOCK256(h0, h1, h2, h3);
        
        ENC4x8(a0, a1, a2, a3, src +   0, dst +   0);
        ENC4x8(b0, b1, b2, b3, src + 128, dst + 128);
        ENC4x8(c0, c1, c2, c3, src + 256, dst + 256);
        ENC4x8(d0, d1, d2, d3, src + 384, dst + 384);
        ENC4x8(e0, e1, e2, e3, src + 512, dst + 512);
        ENC4x8(f0, f1, f2, f3, src + 640, dst + 640);
        ENC4x8(g0, g1, g2, g3, src + 768, dst + 768);
        ENC4x8(h0, h1, h2, h3, src + 896, dst + 896);
        
        j0 = ADD256(j0, step);
        j1 = ADD256(j1, step);
        j2 = ADD256(j2, step);
        j3 = ADD256(j3, step);
        j4 = ADD256(j4, step);
        j5 = ADD256(j5, step);
        j6 = ADD256(j6, step);
        j7 = ADD256(j7, step);
    }
    
    return 1;
}
