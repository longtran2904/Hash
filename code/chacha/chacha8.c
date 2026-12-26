/*
chacha-merged.c version 20080118
D. J. Bernstein
Public domain.
*/

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
# define SWAP32LE(x) ((((u32)(x) & 0x000000ff) << 24) | (((u32)(x) & 0x0000ff00) <<  8) | \
                      (((u32)(x) & 0x00ff0000) >>  8) | (((u32)(x) & 0xff000000) >> 24))
#else
# define SWAP32LE(x) ((u32)(x))
#endif

/*
* The following macros load words from an array of bytes with
* different types of endianness, and vice versa.
*/
#define LOAD32(p) SWAP32LE(((u32*)(p))[0])
#define STORE32(p, v) (((u32*)(p))[0] = SWAP32LE(v))

b32 chacha8(void* data, u32 length, u8* key, u64 iv, u8* cipher)
{
    if (!length || (length % 64)) return 0;
    
    // Each block starts as a 4x4 grid of 32-bit words:
    //       |  Col 0   |  Col 1   |  Col 2   |  Col 3
    // Row 0 | constant | constant | constant | constant
    // Row 1 | key      | key      | key      | key
    // Row 2 | key      | key      | key      | key
    // Row 3 | counter  | counter  | IV       | IV
    
    // 16 bytes for the constant
    u32 j0  = LOAD32(sigma +  0);
    u32 j1  = LOAD32(sigma +  4);
    u32 j2  = LOAD32(sigma +  8);
    u32 j3  = LOAD32(sigma + 12);
    
    // 32 bytes for the key
    u32 j4  = LOAD32(key +  0);
    u32 j5  = LOAD32(key +  4);
    u32 j6  = LOAD32(key +  8);
    u32 j7  = LOAD32(key + 12);
    u32 j8  = LOAD32(key + 16);
    u32 j9  = LOAD32(key + 20);
    u32 j10 = LOAD32(key + 24);
    u32 j11 = LOAD32(key + 28);
    
    // 8 bytes for the counter (j12, j13)
    u64 counter = 0;
    
    // 8 bytes for the initialization vector
    u32 j14 = (u32)iv;
    u32 j15 = (u32)(iv >> 32);
    
    u8* src = data;
    u8* dst = cipher;
    for (u8* opl = src + length; src < opl; src += 64, dst += 64, counter += 1)
    {
        u32 j12 = (u32)counter;
        u32 j13 = (u32)(counter >> 32);
        
        u32 x0  = j0;
        u32 x1  = j1;
        u32 x2  = j2;
        u32 x3  = j3;
        u32 x4  = j4;
        u32 x5  = j5;
        u32 x6  = j6;
        u32 x7  = j7;
        u32 x8  = j8;
        u32 x9  = j9;
        u32 x10 = j10;
        u32 x11 = j11;
        u32 x12 = j12;
        u32 x13 = j13;
        u32 x14 = j14;
        u32 x15 = j15;
        
#define QUARTERROUND(a, b, c, d) Stmnt(a += b; d = rotl32(d ^ a, 16); \
                                       c += d; b = rotl32(b ^ c, 12); \
                                       a += b; d = rotl32(d ^ a,  8); \
                                       c += d; b = rotl32(b ^ c,  7);)
        
        for (i32 round = 8; round > 0; round -= 2)
        {
            QUARTERROUND(x0, x4,  x8, x12); // Col 0
            QUARTERROUND(x1, x5,  x9, x13); // Col 1
            QUARTERROUND(x2, x6, x10, x14); // Col 2
            QUARTERROUND(x3, x7, x11, x15); // Col 3
            
            QUARTERROUND(x0, x5, x10, x15); // Diag 0
            QUARTERROUND(x1, x6, x11, x12); // Diag 1
            QUARTERROUND(x2, x7,  x8, x13); // Diag 2
            QUARTERROUND(x3, x4,  x9, x14); // Diag 3
        }
        
        x0  += j0;
        x1  += j1;
        x2  += j2;
        x3  += j3;
        x4  += j4;
        x5  += j5;
        x6  += j6;
        x7  += j7;
        x8  += j8;
        x9  += j9;
        x10 += j10;
        x11 += j11;
        x12 += j12;
        x13 += j13;
        x14 += j14;
        x15 += j15;
        
        u32 v0  = x0  ^ LOAD32(src +  0);
        u32 v1  = x1  ^ LOAD32(src +  4);
        u32 v2  = x2  ^ LOAD32(src +  8);
        u32 v3  = x3  ^ LOAD32(src + 12);
        u32 v4  = x4  ^ LOAD32(src + 16);
        u32 v5  = x5  ^ LOAD32(src + 20);
        u32 v6  = x6  ^ LOAD32(src + 24);
        u32 v7  = x7  ^ LOAD32(src + 28);
        u32 v8  = x8  ^ LOAD32(src + 32);
        u32 v9  = x9  ^ LOAD32(src + 36);
        u32 v10 = x10 ^ LOAD32(src + 40);
        u32 v11 = x11 ^ LOAD32(src + 44);
        u32 v12 = x12 ^ LOAD32(src + 48);
        u32 v13 = x13 ^ LOAD32(src + 52);
        u32 v14 = x14 ^ LOAD32(src + 56);
        u32 v15 = x15 ^ LOAD32(src + 60);
        
        STORE32(dst +  0, v0 );
        STORE32(dst +  4, v1 );
        STORE32(dst +  8, v2 );
        STORE32(dst + 12, v3 );
        STORE32(dst + 16, v4 );
        STORE32(dst + 20, v5 );
        STORE32(dst + 24, v6 );
        STORE32(dst + 28, v7 );
        STORE32(dst + 32, v8 );
        STORE32(dst + 36, v9 );
        STORE32(dst + 40, v10);
        STORE32(dst + 44, v11);
        STORE32(dst + 48, v12);
        STORE32(dst + 52, v13);
        STORE32(dst + 56, v14);
        STORE32(dst + 60, v15);
    }
    
    return 1;
}
