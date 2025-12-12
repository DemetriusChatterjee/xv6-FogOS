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

// Print function - right here in the test file!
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
        
        if (current->name[0] != '\0') {
            printf("  '%s'", current->name);
        }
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
    printf("=== Testing free() and Free List (Phase 2) ===\n\n");
    
    printf("Step 1: Allocate 3 blocks\n");
    int *a = malloc(sizeof(int));
    int *b = malloc(sizeof(int));
    int *c = malloc(sizeof(int));
    
    *a = 10;
    *b = 20;
    *c = 30;
    
    printf("a = %d, b = %d, c = %d\n\n", *a, *b, *c);
    
    print_memory_state();  // Our local function
    
    printf("\nStep 2: Free middle block (b)\n");
    free(b);
    
    print_memory_state();
    
    printf("\nStep 3: Free first block (a)\n");
    free(a);
    
    print_memory_state();
    
    printf("\nStep 4: Free last block (c)\n");
    free(c);
    
    print_memory_state();
    
    printf("\nStep 5: Allocate new block\n");
    int *d = malloc(sizeof(int));
    *d = 40;
    printf("d = %d\n\n", *d);
    
    print_memory_state();
    
    printf("\n=== Phase 2 Complete! ===\n");
    exit(0);
}
