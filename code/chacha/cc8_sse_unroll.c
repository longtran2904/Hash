#include <immintrin.h>

#define  LOAD128(p) _mm_load_si128((const __m128i*)(p))
#define STORE128(p, v) _mm_store_si128((__m128i*)(p), (v))

b32 cc8_sse_x2(void* data, u32 length, u8* key, u64 iv, u8* cipher)
{
    if (!length || (length % 128)) return 0;
    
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

b32 cc8_sse_x4(void* data, u32 length, u8* key, u64 iv, u8* cipher)
{
    if (!length || (length % 256)) return 0;
    
    __m128i si = LOAD128(sigma);
    __m128i k0 = LOAD128(key +  0);
    __m128i k1 = LOAD128(key + 16);
    
    __m128i c0 = _mm_set_epi64x(iv, 0);
    __m128i c1 = _mm_set_epi64x(iv, 1);
    __m128i c2 = _mm_set_epi64x(iv, 2);
    __m128i c3 = _mm_set_epi64x(iv, 3);
    
    u8* src = data;
    u8* dst = cipher;
    __m128i step = _mm_set_epi64x(0, 4);
    
    for (u8* opl = src + length; src < opl; src += 256, dst += 256)
    {
#define SET4x4(a, b, c, d, counter) \
    __m128i a = si; \
    __m128i b = k0; \
    __m128i c = k1; \
    __m128i d = counter;
        
        SET4x4(x0, x1, x2, x3, c0);
        SET4x4(y0, y1, y2, y3, c1);
        SET4x4(z0, z1, z2, z3, c2);
        SET4x4(w0, w1, w2, w3, c3);
        
        for (i32 round = 8; round > 0; round -= 2)
        {
            QUARTERROUND128(x0, x1, x2, x3);
            QUARTERROUND128(y0, y1, y2, y3);
            QUARTERROUND128(z0, z1, z2, z3);
            QUARTERROUND128(w0, w1, w2, w3);
            
            SWIZZLE128(x1, x2, x3);
            SWIZZLE128(y1, y2, y3);
            SWIZZLE128(z1, z2, z3);
            SWIZZLE128(w1, w2, w3);
            
            QUARTERROUND128(x0, x1, x2, x3);
            QUARTERROUND128(y0, y1, y2, y3);
            QUARTERROUND128(z0, z1, z2, z3);
            QUARTERROUND128(w0, w1, w2, w3);
            
            SWIZZLE128(x3, x2, x1);
            SWIZZLE128(y3, y2, y1);
            SWIZZLE128(z3, z2, z1);
            SWIZZLE128(w3, w2, w1);
        }
        
#define ADD4x4(a, b, c, d, counter) Stmnt(a = ADD128(a, si); \
                                          b = ADD128(b, k0); \
                                          c = ADD128(c, k1); \
                                          d = ADD128(d, counter))
        ADD4x4(x0, x1, x2, x3, c0);
        ADD4x4(y0, y1, y2, y3, c1);
        ADD4x4(z0, z1, z2, z3, c2);
        ADD4x4(w0, w1, w2, w3, c3);
        
#define ENC4x4(a, b, c, d, src, dst) Stmnt(STORE128((dst) +  0, XOR128(a, LOAD128((src) +  0))); \
                                           STORE128((dst) + 16, XOR128(b, LOAD128((src) + 16))); \
                                           STORE128((dst) + 32, XOR128(c, LOAD128((src) + 32))); \
                                           STORE128((dst) + 48, XOR128(d, LOAD128((src) + 48))))
        ENC4x4(x0, x1, x2, x3, src +   0, dst +   0);
        ENC4x4(y0, y1, y2, y3, src +  64, dst +  64);
        ENC4x4(z0, z1, z2, z3, src + 128, dst + 128);
        ENC4x4(w0, w1, w2, w3, src + 192, dst + 192);
        
        c0 = ADD128(c0, step);
        c1 = ADD128(c1, step);
        c2 = ADD128(c2, step);
        c3 = ADD128(c3, step);
    }
    
    return 1;
}

b32 cc8_sse_x8(void* data, u32 length, u8* key, u64 iv, u8* cipher)
{
    if (!length || (length % 512)) return 0;
    
    __m128i si = LOAD128(sigma);
    __m128i k0 = LOAD128(key +  0);
    __m128i k1 = LOAD128(key + 16);
    
    __m128i j0 = _mm_set_epi64x(iv, 0);
    __m128i j1 = _mm_set_epi64x(iv, 1);
    __m128i j2 = _mm_set_epi64x(iv, 2);
    __m128i j3 = _mm_set_epi64x(iv, 3);
    __m128i j4 = _mm_set_epi64x(iv, 4);
    __m128i j5 = _mm_set_epi64x(iv, 5);
    __m128i j6 = _mm_set_epi64x(iv, 6);
    __m128i j7 = _mm_set_epi64x(iv, 7);
    
    u8* src = data;
    u8* dst = cipher;
    __m128i step = _mm_set_epi64x(0, 8);
    
    for (u8* opl = src + length; src < opl; src += 512, dst += 512)
    {
#define SET4x4(a, b, c, d, counter) \
    __m128i a = si; \
    __m128i b = k0; \
    __m128i c = k1; \
    __m128i d = counter;
        
        SET4x4(a0, a1, a2, a3, j0);
        SET4x4(b0, b1, b2, b3, j1);
        SET4x4(c0, c1, c2, c3, j2);
        SET4x4(d0, d1, d2, d3, j3);
        SET4x4(e0, e1, e2, e3, j4);
        SET4x4(f0, f1, f2, f3, j5);
        SET4x4(g0, g1, g2, g3, j6);
        SET4x4(h0, h1, h2, h3, j7);
        
        for (i32 round = 8; round > 0; round -= 2)
        {
            QUARTERROUND128(a0, a1, a2, a3);
            QUARTERROUND128(b0, b1, b2, b3);
            QUARTERROUND128(c0, c1, c2, c3);
            QUARTERROUND128(d0, d1, d2, d3);
            QUARTERROUND128(e0, e1, e2, e3);
            QUARTERROUND128(f0, f1, f2, f3);
            QUARTERROUND128(g0, g1, g2, g3);
            QUARTERROUND128(h0, h1, h2, h3);
            
            SWIZZLE128(a1, a2, a3);
            SWIZZLE128(b1, b2, b3);
            SWIZZLE128(c1, c2, c3);
            SWIZZLE128(d1, d2, d3);
            SWIZZLE128(e1, e2, e3);
            SWIZZLE128(f1, f2, f3);
            SWIZZLE128(g1, g2, g3);
            SWIZZLE128(h1, h2, h3);
            
            QUARTERROUND128(a0, a1, a2, a3);
            QUARTERROUND128(b0, b1, b2, b3);
            QUARTERROUND128(c0, c1, c2, c3);
            QUARTERROUND128(d0, d1, d2, d3);
            QUARTERROUND128(e0, e1, e2, e3);
            QUARTERROUND128(f0, f1, f2, f3);
            QUARTERROUND128(g0, g1, g2, g3);
            QUARTERROUND128(h0, h1, h2, h3);
            
            SWIZZLE128(a3, a2, a1);
            SWIZZLE128(b3, b2, b1);
            SWIZZLE128(c3, c2, c1);
            SWIZZLE128(d3, d2, d1);
            SWIZZLE128(e3, e2, e1);
            SWIZZLE128(f3, f2, f1);
            SWIZZLE128(g3, g2, g1);
            SWIZZLE128(h3, h2, h1);
        }
        
#define ADD4x4(a, b, c, d, counter) Stmnt(a = ADD128(a, si); \
                                          b = ADD128(b, k0); \
                                          c = ADD128(c, k1); \
                                          d = ADD128(d, counter))
        ADD4x4(a0, a1, a2, a3, j0);
        ADD4x4(b0, b1, b2, b3, j1);
        ADD4x4(c0, c1, c2, c3, j2);
        ADD4x4(d0, d1, d2, d3, j3);
        ADD4x4(e0, e1, e2, e3, j4);
        ADD4x4(f0, f1, f2, f3, j5);
        ADD4x4(g0, g1, g2, g3, j6);
        ADD4x4(h0, h1, h2, h3, j7);
        
#define ENC4x4(a, b, c, d, src, dst) Stmnt(STORE128((dst) +  0, XOR128(a, LOAD128((src) +  0))); \
                                           STORE128((dst) + 16, XOR128(b, LOAD128((src) + 16))); \
                                           STORE128((dst) + 32, XOR128(c, LOAD128((src) + 32))); \
                                           STORE128((dst) + 48, XOR128(d, LOAD128((src) + 48))))
        ENC4x4(a0, a1, a2, a3, src +   0, dst +   0);
        ENC4x4(b0, b1, b2, b3, src +  64, dst +  64);
        ENC4x4(c0, c1, c2, c3, src + 128, dst + 128);
        ENC4x4(d0, d1, d2, d3, src + 192, dst + 192);
        ENC4x4(e0, e1, e2, e3, src + 256, dst + 256);
        ENC4x4(f0, f1, f2, f3, src + 320, dst + 320);
        ENC4x4(g0, g1, g2, g3, src + 384, dst + 384);
        ENC4x4(h0, h1, h2, h3, src + 448, dst + 448);
        
        j0 = ADD128(j0, step);
        j1 = ADD128(j1, step);
        j2 = ADD128(j2, step);
        j3 = ADD128(j3, step);
        j4 = ADD128(j4, step);
        j5 = ADD128(j5, step);
        j6 = ADD128(j6, step);
        j7 = ADD128(j7, step);
    }
    
    return 1;
}
