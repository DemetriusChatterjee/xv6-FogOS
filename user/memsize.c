#include "kernel/types.h"
#include "user/user.h"

struct mem_block{
    char name[8];
    uint size;
    struct mem_block *next;
    struct mem_block *prev;
};

uint fetch_block_size(struct mem_block *block)
{
    uint size = block->size;
    uint mask = 1;
    size = size & (~mask);
    return size;
}
