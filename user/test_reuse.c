#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

// Declare what we need from umalloc.c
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
    printf("-- Current Memory State --\n");
    
    struct mem_block *current = head;
    while (current != 0) {
        void *block_addr = (void*)current;
        void *end_addr = (char*)current + sizeof(struct mem_block) + get_size(current);
        uint64 size = get_size(current);
        int free = is_free(current);
        
        printf("[BLOCK %p-%p] %ld\t[%s]", 
               block_addr, end_addr, size,
               free ? "FREE" : "USED");
        
        printf("\n");
        
        current = current->next_block;
    }
    
    printf("\n-- Free List --\n");
    if (free_head == 0) {
        printf("(empty)\n");
    } else {
        struct mem_block *current = free_head;
        while (current != 0) {
            printf("[%p]", current);
            struct mem_block **next_ptr = get_free_next(current);
            current = *next_ptr;
            if (current != 0) {
                printf(" -> ");
            }
        }
        printf(" -> NULL\n");
    }
}

int
main(int argc, char *argv[])
{
    printf("=== Testing Block Reuse (Phase 3: First Fit) ===\n\n");
    
    // Step 1: Allocate 3 blocks
    printf("Step 1: Allocate 3 blocks\n");
    int *a = malloc(sizeof(int));
    int *b = malloc(sizeof(int));
    int *c = malloc(sizeof(int));
    
    *a = 10;
    *b = 20;
    *c = 30;
    
    printf("a=%p, b=%p, c=%p\n", a, b, c);
    print_memory_state();
    
    // Step 2: Free middle block
    printf("\nStep 2: Free middle block (b)\n");
    free(b);
    print_memory_state();
    
    // Step 3: Allocate new block - should REUSE b's space!
    printf("\nStep 3: Allocate new block (should reuse b's block)\n");
    int *d = malloc(sizeof(int));
    *d = 40;
    
    printf("d=%p (compare to b=%p - should be SAME!)\n", d, b);
    
    if (d == b) {
        printf("✓ SUCCESS: Block was reused!\n");
    } else {
        printf("✗ FAILED: New memory was allocated instead\n");
    }
    
    print_memory_state();
    
    // Step 4: Free all and allocate - test first fit
    printf("\nStep 4: Free all blocks\n");
    free(a);
    free(c);
    free(d);
    print_memory_state();
    
    // Step 5: Allocate - should get FIRST block in free list
    printf("\nStep 5: Allocate (should get FIRST free block)\n");
    int *e = malloc(sizeof(int));
    *e = 50;
    
    printf("e=%p\n", e);
    print_memory_state();
    
    printf("\n=== Phase 3 Complete! ===\n");
    exit(0);
}
