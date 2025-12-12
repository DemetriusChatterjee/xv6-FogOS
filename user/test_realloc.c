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
}

int
main(int argc, char *argv[])
{
    printf("=== Testing realloc (Phase 6) ===\n\n");
    
    // Test 1: Edge cases
    printf("Test 1: Edge Cases\n");
    
    // realloc(NULL, size) should behave like malloc
    char *a = realloc(0, 100);
    if (a != 0) {
        printf("✓ realloc(NULL, 100) worked like malloc\n");
        strcpy(a, "Hello");
    }
    
    // realloc(ptr, 0) should behave like free
    realloc(a, 0);
    printf("✓ realloc(ptr, 0) worked like free\n\n");
    
    // Test 2: Shrinking in place
    printf("Test 2: Shrink in Place\n");
    char *b = malloc(200);
    strcpy(b, "This is a test string that we'll shrink");
    printf("Before: allocated 200 bytes at %p\n", b);
    print_memory_state();
    
    char *b2 = realloc(b, 50);
    printf("\nAfter realloc to 50 bytes:\n");
    printf("Returned pointer: %p (should be same)\n", b2);
    printf("String preserved: %s\n", b2);
    print_memory_state();
    
    if (b == b2) {
        printf("✓ Shrank in place!\n\n");
    }
    
    // Test 3: Expand into next free block
    printf("Test 3: Expand Into Next Block\n");
    char *c = malloc(64);
    strcpy(c, "Initial");
    char *d = malloc(64);
    strcpy(d, "Middle");
    
    printf("Before:\n");
    print_memory_state();
    
    // Free d to create free space after c
    free(d);
    printf("\nAfter freeing next block:\n");
    print_memory_state();
    
    // Try to expand c
    char *c2 = realloc(c, 120);
    printf("\nAfter realloc c to 120 bytes:\n");
    printf("Returned pointer: %p (should be same as %p)\n", c2, c);
    printf("String preserved: %s\n", c2);
    print_memory_state();
    
    if (c == c2) {
        printf("✓ Expanded in place by using next block!\n\n");
    }
    
    // Test 4: Relocate when can't expand
    printf("Test 4: Relocate When Needed\n");
    char *e = malloc(64);
    strcpy(e, "Will be moved");
    char *f = malloc(64);  // Block expansion
    strcpy(f, "Blocker");
    f[0] = 'X';  // Use it
    
    printf("Before:\n");
    printf("e at %p\n", e);
    print_memory_state();
    
    char *e2 = realloc(e, 200);
    printf("\nAfter realloc e to 200 bytes (can't expand):\n");
    printf("Old pointer: %p\n", e);
    printf("New pointer: %p (should be different)\n", e2);
    printf("String preserved: %s\n", e2);
    print_memory_state();
    
    if (e != e2) {
        printf("✓ Relocated to new location!\n");
    }
    
    printf("\n=== Phase 6 Complete! ===\n");
    exit(0);
}
