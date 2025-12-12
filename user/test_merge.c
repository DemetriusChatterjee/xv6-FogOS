#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

// Declare what we need
struct mem_block {
    char name[8];
    uint64 size;
    struct mem_block *next_block;
    struct mem_block *prev_block;
};

extern struct mem_block *head;
extern struct mem_block *free_head;
extern uint64 get_size(struct mem_block *block);
extern int is_free(struct mem_block *block);
extern struct mem_block** get_free_next(struct mem_block *block);

void
print_memory_state(void)
{
    printf("-- Memory State --\n");
    struct mem_block *current = head;
    int count = 0;
    while (current != 0) {
        uint64 size = get_size(current);
        int free = is_free(current);
        printf("[%d] addr=%p, size=%ld [%s]\n", 
               count, current, size, free ? "FREE" : "USED");
        current = current->next_block;
        count++;
    }
    printf("Total blocks: %d\n", count);
}

int
main(int argc, char *argv[])
{
    printf("=== Testing Block Merging (Phase 5) ===\n\n");
    
    // Test 1: Merge adjacent free blocks
    printf("Test 1: Allocate 3 small blocks, free them all\n");
    printf("Expected: Should merge into 1 large block\n\n");
    
    char *a = malloc(64);
    char *b = malloc(64);
    char *c = malloc(64);
    
    a[0] = b[0] = c[0] = 'x';  // Use them
    
    printf("After allocating 3 blocks:\n");
    print_memory_state();
    
    printf("\nFreeing all blocks in order a, b, c:\n");
    free(a);
    printf("\nAfter freeing a:\n");
    print_memory_state();
    
    free(b);
    printf("\nAfter freeing b (should merge with a):\n");
    print_memory_state();
    
    free(c);
    printf("\nAfter freeing c (should merge with a+b):\n");
    print_memory_state();
    
    // Test 2: Non-adjacent free blocks don't merge
    printf("\n\n=== Test 2: Non-Adjacent Blocks ===\n\n");
    
    char *d = malloc(64);
    char *e = malloc(64);
    char *f = malloc(64);
    
    d[0] = e[0] = f[0] = 'x';
    
    printf("After allocating d, e, f:\n");
    print_memory_state();
    
    printf("\nFreeing d and f (keeping e allocated):\n");
    free(d);
    free(f);
    
    printf("After freeing (should have 2 separate free blocks):\n");
    print_memory_state();
    
    // Test 3: Merge when middle block is freed
    printf("\n\n=== Test 3: Free Middle Block Last ===\n\n");
    printf("Now freeing e (should merge all 3):\n");
    free(e);
    
    printf("After freeing e:\n");
    print_memory_state();
    
    printf("\n=== Phase 5 Complete! ===\n");
    exit(0);
}
