
global const u32 steps[COL_COUNT] = {
    [COL_LINEAR] = 1,
    [COL_TRIANGULAR] = 0,
    [COL_SQUARE] = 1,
    [COL_DOUBLE] = HASH_STEP(key),
}

global const u32 deltas[COL_COUNT] = {
    [COL_LINEAR] = 0,
    [COL_TRIANGULAR] = 1,
    [COL_SQUARE] = 2,
    [COL_DOUBLE] = 0,
}

void PushHashTable(Context* ctx)
{
    Arena* arena = ctx->arena;
    
    b32 chain = ctx->col == COL_CHAIN;
    u32 elemSize = chain ? sizeof(ChainSlot) : sizeof(MapSlot);
    u32 indexSize = ctx->tableSize * sizeof(u32);
    
    u32 size = 0;
    switch (ctx->lay)
    {
        case LAYOUT_INLINE:  size = ctx->tableSize * elemSize; break;
        case LAYOUT_POINTER: size = indexSize + ctx->lines.nodeCount * elemSize; break;
    }
    
    ArenaAlignNZ(arena, 64);
    ctx->allocSize = elemSize * ctx->tableSize;
    ctx->table = ArenaPushNZ(arena, ctx->allocSize);
    ctx->extra = PtrAdd(ctx->table, indexSize);
}

void InitHashTable(Context* ctx)
{
    ctx->collisions = 0;
    ZeroMem(ctx->table, ctx->allocSize);
}

b32 Lookup(Context* ctx, String key, b32 add)
{
    ChainSlot** chains = ctx->table;
    u32 hash = HASH(key) & ctx->tableMask;
    
    // Look up the value in the chain
    switch (ctx->collider)
    {
        case COL_CHAIN:
        {
            for (ChainSlot* chain = chains[hash]; chain; chain = chain->next)
            {
                if (StrCompare(key, chain->key, 0))
                    return 1;
                ctx->collisions++;
            }
        } break;
        
        case COL_LINEAR
        {
        } break;
    }
    
    // Look up the value in the chain
    for (ChainSlot* chain = chains[hash]; chain; chain = chain->next)
    {
        if (StrCompare(key, chain->key, 0))
            return 1;
        HASH_PROBE(ctx);
    }
    
    // If it was not found, add it
    if (add)
    {
        ChainSlot* next = PushStruct(ctx->arena, ChainSlot);
        next->key = key;
        
        next->next = chains[hash];
        chains[hash] = next;
        
        HASH_INSERT(ctx);
    }
    
    return 0;
}

//~ long: External Chaining

//- Pointers
void PushHashTable(Context* ctx)
{
    ctx->table = PushArray(ctx->arena, ChainSlot*, ctx->tableSize);
}

void InitHashTable(Context* ctx)
{
    ctx->collisions = 0;
    ChainSlot** chains = ctx->table;
    ZeroTypedArr(chains, ctx->tableSize);
}

b32 Lookup(Context* ctx, String key, b32 add)
{
    ChainSlot** chains = ctx->table;
    u32 hash = HASH(key) & ctx->tableMask;
    
    // Look up the value in the chain
    for (ChainSlot* chain = chains[hash]; chain; chain = chain->next)
    {
        if (StrCompare(key, chain->key, 0))
            return 1;
        ctx->collisions++;
    }
    
    // If it was not found, add it
    if (add)
    {
        ChainSlot* next = PushStruct(ctx->arena, ChainSlot);
        next->key = key;
        
        next->next = chains[hash];
        chains[hash] = next;
        
        ctx->count++;
    }
    
    return 0;
}

//- Inline
void PushHashTable(Context* ctx)
{
    ctx->table = PushArray(ctx->arena, ChainSlot, ctx->tableSize);
}

void InitHashTable(Context* ctx)
{
    ctx->collisions = 0;
    ChainSlot* chains = ctx->table;
    ZeroTypedArr(chains, ctx->tableSize);
}

b32 Lookup(Context* ctx, String key, b32 add)
{
    ChainSlot* chains = ctx->table;
    u32 hash = HASH(key) & ctx->tableMask;
    
    ChainSlot* first = &chains[hash];
    b32 empty = first->key.size;
    
    // Look up the value in the chain
    if (empty)
    {
        for (ChainSlot* chain = first; chain; chain = chain->next)
        {
            if (StrCompare(key, chain->key, 0))
                return 1;
            ctx->collisions++;
        }
    }
    
    // If it was not found, add it
    if (add)
    {
        ChainSlot* node = first;
        
        if (!empty)
        {
            node = PushStruct(ctx->arena, ChainSlot);
            node->next = first->next;
            first->next = node;
        }
        
        node->key = key;
        ctx->count++;
    }
    
    return 0;
}

//~ long: Open Addressing

//- NOTE(long): Inline
void PushHashTable(Context* ctx)
{
    ctx->table = PushArray(ctx->arena, MapSlot, ctx->tableSize);
}

void InitHashTable(Context* ctx)
{
    ctx->collisions = 0;
    MapSlot* slots = ctx->table;
    ZeroTypedArr(slots, ctx->tableSize);
}

b32 Lookup(Context* ctx, String key, b32 add)
{
    MapSlot* slots = ctx->table;
    u32 hash = HASH(key) & ctx->tableMask;
    
    // Look up the value in the table
    for (u32 step = steps[ctx->collider]; slots[hash].key.size; step += deltas[ctx->collider])
    {
        if (StrCompare(slots[hash].key, key, 0))
            return 1;
        
        ctx->collisions++;
        hash = (hash + step) & ctx->tableMask;
    }
    
    // If it was not found, add it
    if (add)
    {
        slots[hash].key = key;
        ctx->count++;
    }
    
    return 0;
}

//- NOTE(long): Pointers
void PushHashTable(Context* ctx)
{
    ctx->table = PushArray(ctx->arena, u32, ctx->tableSize);
    ctx->extra = PushArray(ctx->arena, MapSlot, ctx->lines.nodeCount);
}

void InitHashTable(Context* ctx)
{
    ctx->collisions = 0;
    
    u32* table = ctx->table;
    SetMem(table, MAX_U32, sizeof(u32) * ctx->tableSize);
    
    MapSlot* slots = ctx->extra;
    ZeroTypedArr(slots, ctx->lines.nodeCount);
}

b32 Lookup(Context* ctx, String key, b32 add)
{
    u32* maps = ctx->table;
    MapSlot* slots = ctx->extra;
    u32 hash = HASH(key) & ctx->tableMask;
    
    // Look up the value in the table
    for (u32 step = steps[ctx->collider]; maps[hash] != MAX_U32; step += deltas[ctx->collider])
    {
        if (StrCompare(slots[maps[hash]].key, key, 0))
            return 1;
        
        ctx->collisions++;
        hash = (hash + step) & ctx->tableMask;
    }
    
    // If it was not found, add it
    if (add)
    {
        maps[hash] = ctx->count;
        slots[ctx->count].key = key;
        ctx->count++;
    }
    
    return 0;
}
