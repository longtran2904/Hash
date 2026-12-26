/* date = December 13th 2026 0:11 pm */

#ifndef _HASH_TABLE_H
#define _HASH_TABLE_H

typedef enum
{
    FIN_NONE,
    FIN_FOLD, // XORing high and low part: hash ^ (hash >> 16)
    FIN_FMIX, // murmur3 fmix32
    FIN_BIAS, // lowbias32 (https://nullprogram.com/blog/2018/07/31/)
    FIN_FIBO, // Fibonacci Hashing (this is the only finalizer that doesn't need a mask)
} Finalizer;

typedef enum
{
    COL_CHAIN,
    COL_LINEAR,
    COL_TRIANGULAR,
    COL_SQUARE,
    COL_DOUBLE,
    
    COL_COUNT,
} Collider;

typedef enum
{
    LAYOUT_INLINE,
    LAYOUT_POINTER,
    LAYOUT_BUCKET,
    
    LAYOUT_COUNT,
} Layout;

#define HASH_FIN
#define HASH_COL
#define HASH_LAY
#define HASH_TAG
#define HASH(str) (0)
#define HASH_STEP(key) ((u32)Hash64((key).str, (key).size))

#define HASH_PROBE(ctx)
#define HASH_INSERT(ctx)

typedef struct
{
    ChainSlot* next;
    String key;
#if HASH_TAG
    u32 hash;
#endif
} ChainSlot;

typedef struct
{
    String key;
#if HASH_TAG
    u32 hash;
#endif
} MapSlot;

//~

typedef struct
{
    Arena* arena;
    StringList lines;
    
    Collider collider;
    Layout layout;
    void* keys;
    void* maps;
    
    u32 tableMask;
    u32 tableSize;
    u32 allocSize;
    
    u32 collisions;
    u32 count;
} Context;

#endif //_HASH_TABLE_H
