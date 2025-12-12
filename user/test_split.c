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
        printf("[%d] %ld bytes [%s]\n", count, size, free ? "FREE" : "USED");
        current = current->next_block;
        count++;
    }
}

int
main(int argc, char *argv[])
{
    printf("=== Testing Block Splitting (Phase 4) ===\n\n");
    
    // Test 1: Splitting
    printf("Test 1: Allocate 100 bytes, free it, then allocate 16 bytes\n");
    printf("Expected: Block should split into 16-byte used + remainder free\n\n");
    
    char *big = malloc(100);
    printf("After allocating 100 bytes:\n");
    print_memory_state();
    
    free(big);
    printf("\nAfter freeing:\n");
    print_memory_state();
    
    char *small = malloc(16);
    small[0] = 'x';  // Use the variable to avoid warning
    printf("\nAfter allocating 16 bytes (should split!):\n");
    print_memory_state();
    
    // Test 2: Algorithm comparison
    printf("\n\n=== Test 2: Algorithm Comparison ===\n\n");
    
    // Create varied-size free blocks
    char *a = malloc(64);
    char *b = malloc(128);
    char *c = malloc(256);
    char *d = malloc(32);

    // Use variables to avoid warnings
    a[0] = b[0] = c[0] = d[0] = 'x';
    
    free(a);  // 64 bytes free
    free(c);  // 256 bytes free
    free(d);  // 32 bytes free
    
    printf("Free blocks: 32, 64, 256 bytes\n");
    printf("Requesting 50 bytes with different algorithms:\n\n");
    
    // First fit
    malloc_setfsm(0);
    printf("FIRST FIT: ");
    char *test1 = malloc(50);
    printf("Got block at %p\n", test1);
    free(test1);
    
    // Best fit
    malloc_setfsm(1);
    printf("BEST FIT: ");
    char *test2 = malloc(50);
    printf("Got block at %p (should be 64-byte block)\n", test2);
    free(test2);
    
    // Worst fit
    malloc_setfsm(2);
    printf("WORST FIT: ");
    char *test3 = malloc(50);
    printf("Got block at %p (should be 256-byte block)\n", test3);
    
    printf("\n=== Phase 4 Complete! ===\n");
    exit(0);
}
