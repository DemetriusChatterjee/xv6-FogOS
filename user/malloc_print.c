// Printing functions for malloc - separate file to avoid printf linking issues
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
malloc_print(void)
{
    printf("-- Current Memory State --\n");
    
    struct mem_block *current = head;
    while (current != 0) {
        void *block_addr = (void*)current;
        void *end_addr = (char*)current + sizeof(struct mem_block) + get_size(current);
        uint64 size = get_size(current) + sizeof(struct mem_block);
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
        printf("NULL\n");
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
