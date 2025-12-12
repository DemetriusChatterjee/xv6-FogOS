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
extern uint64 get_size(struct mem_block *block);
extern int is_free(struct mem_block *block);

void
print_leaks(void)
{
    printf("-- Leak Check --\n");
    
    int leak_count = 0;
    uint64 leaked_bytes = 0;
    
    struct mem_block *current = head;
    while (current != 0) {
        if (!is_free(current)) {
            void *block_addr = (void*)current;
            uint64 size = get_size(current);
            printf("[BLOCK %p] %ld", block_addr, size);
            
            if (current->name[0] != '\0') {
                printf("  '%s'", current->name);
            }
            printf("\n");
            
            leak_count++;
            leaked_bytes += size;
        }
        current = current->next_block;
    }
    
    if (leak_count == 0) {
        printf("No leaks detected!\n");
    } else {
        printf("\n-- Summary --\n");
        printf("%d blocks lost (%ld bytes)\n", leak_count, leaked_bytes);
    }
}

int
main(int argc, char *argv[])
{
    printf("=== Testing Leak Detection (Phase 7) ===\n\n");
    
    // Test 1: No leaks
    printf("Test 1: Allocate and free everything (no leaks)\n");
    int *a = malloc(sizeof(int));
    int *b = malloc(sizeof(int));
    int *c = malloc(sizeof(int));
    
    *a = 10;
    *b = 20;
    *c = 30;
    
    free(a);
    free(b);
    free(c);
    
    print_leaks();
    
    if (malloc_leaks() == 0) {
        printf("✓ No leaks detected!\n\n");
    }
    
    // Test 2: Intentional leaks
    printf("Test 2: Allocate but don't free (intentional leaks)\n");
    int *d = malloc(100);
    char *e = malloc(50);
    int *f = malloc(sizeof(int));
    
    *d = 100;
    e[0] = 'A';
    *f = 999;
    
    // Don't free d, e, f - intentional leak!
    
    print_leaks();
    
    if (malloc_leaks() == 1) {
        printf("✓ Leaks detected correctly!\n");
    }
    
    printf("\n=== Leak Detection Complete! ===\n");
    exit(0);
}
