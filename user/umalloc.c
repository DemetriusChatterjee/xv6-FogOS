#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/param.h"

#define ALIGNMENT 16

// Metadata for each memory block
struct mem_block {
    char name[8];
    uint64 size;
    struct mem_block *next_block;
    struct mem_block *prev_block;
};

// Global state
struct mem_block *head = 0;
struct mem_block *free_head = 0;

// Free space management algorithm
static int fsm_algorithm = 0;  // 0=first fit, 1=best fit, 2=worst fit

// Scribbling setting
static int scribble_enabled = 0;

//=============================================================================
// Helper Functions
//=============================================================================

// Round up to nearest multiple of ALIGNMENT
static uint64
align_size(uint64 size)
{
    return (size + ALIGNMENT - 1) & ~(ALIGNMENT - 1);
}

// Get actual size (strip free bit from size field)
uint64
get_size(struct mem_block *block)
{
    return block->size & ~1UL;  // Clear the free bit
}

// Set size (preserve free bit)
static void
set_size(struct mem_block *block, uint64 size)
{
    int was_free = block->size & 1;
    block->size = size | (was_free ? 1 : 0);
}

// Check if block is free
int
is_free(struct mem_block *block)
{
    return block->size & 1;  // Check bit 0
}

// Set free status
static void
set_free(struct mem_block *block, int free_flag)
{
    if (free_flag) {
        block->size |= 1;
    } else {
        block->size &= ~1UL;
    }
}

// Get pointer to free list pointers stored in freed block's data
struct mem_block**
get_free_next(struct mem_block *block)
{
    // Returns pointer to the next_free pointer stored in the data area
    return (struct mem_block**)(block + 1);
}

struct mem_block**
get_free_prev(struct mem_block *block)
{
    // Returns pointer to the prev_free pointer stored in the data area
    return (struct mem_block**)((char*)(block + 1) + sizeof(struct mem_block*));
}

// Add block to free list (at tail - FIFO order)
static void
add_to_free_list(struct mem_block *block)
{
    struct mem_block **next_ptr = get_free_next(block);
    struct mem_block **prev_ptr = get_free_prev(block);
    
    *next_ptr = 0;  // This will be the new tail
    
    if (free_head == 0) {
        // Empty list - block becomes head
        *prev_ptr = 0;
        free_head = block;
    } else {
        // Find the current tail
        struct mem_block *current = free_head;
        while (1) {
            struct mem_block **current_next = get_free_next(current);
            if (*current_next == 0) {
                // Found the tail
                break;
            }
            current = *current_next;
        }
        
        // Append block to tail
        struct mem_block **tail_next = get_free_next(current);
        *tail_next = block;
        *prev_ptr = current;
    }
}

// Remove block from free list
static void
remove_from_free_list(struct mem_block *block)
{
    struct mem_block **next_ptr = get_free_next(block);
    struct mem_block **prev_ptr = get_free_prev(block);
    struct mem_block *next = *next_ptr;
    struct mem_block *prev = *prev_ptr;
    
    if (prev != 0) {
        struct mem_block **prev_next = get_free_next(prev);
        *prev_next = next;
    } else {
        free_head = next;
    }
    
    if (next != 0) {
        struct mem_block **next_prev = get_free_prev(next);
        *next_prev = prev;
    }
}

// Request memory from OS
static struct mem_block*
request_memory(uint64 size)
{
    // Round up to page size (4096 in xv6)
    uint64 page_size = 4096;
    uint64 total_size = size + sizeof(struct mem_block);
    uint64 pages_needed = (total_size + page_size - 1) / page_size;
    uint64 request_size = pages_needed * page_size;
    
    // Use sbrk to get memory
    char *ptr = sbrk(request_size);
    if (ptr == (char*)-1) {
        return 0;
    }
    
    // Initialize block
    struct mem_block *block = (struct mem_block*)ptr;
    block->name[0] = '\0';
    set_size(block, size);
    set_free(block, 0);  // Mark as not free
    block->next_block = 0;
    block->prev_block = 0;
    
    // Add to block list
    if (head == 0) {
        head = block;
    } else {
        struct mem_block *current = head;
        while (current->next_block != 0) {
            current = current->next_block;
        }
        current->next_block = block;
        block->prev_block = current;
    }

    // Calculate leftover space
    uint64 used_space = sizeof(struct mem_block) + size;
    uint64 leftover = request_size - used_space;
    
    // If there's leftover space >= minimum block size (48 bytes),
    // create a free block for it
    if (leftover >= 48) {
        struct mem_block *free_block = (struct mem_block*)((char*)ptr + used_space);
        
        // Initialize free block
        free_block->name[0] = '\0';
        set_size(free_block, leftover - sizeof(struct mem_block));
        set_free(free_block, 1);  // Mark as FREE
        
        // Add to block list (after our allocated block)
        free_block->next_block = 0;
        free_block->prev_block = block;
        block->next_block = free_block;
        
        // Add to free list
        add_to_free_list(free_block);
    }
    
    return block;
}

// Fill memory with 0xAA pattern if scribbling is enabled
static void
scribble_memory(void *ptr, uint64 size)
{
    if (scribble_enabled && ptr != 0) {
        char *p = (char*)ptr;
        for (uint64 i = 0; i < size; i++) {
            p[i] = 0xAA;
        }
    }
}

//=============================================================================
// Main Functions
//=============================================================================

// Search free list for a block (using current algorithm)
static struct mem_block*
find_free_block(uint64 size)
{
    if (fsm_algorithm == 0) {
        // FIRST FIT: Return first block that's big enough
        struct mem_block *current = free_head;
        while (current != 0) {
            uint64 block_size = get_size(current);
            if (block_size >= size) {
                return current;
            }
            struct mem_block **next_ptr = get_free_next(current);
            current = *next_ptr;
        }
        return 0;
        
    } else if (fsm_algorithm == 1) {
        // BEST FIT: Find smallest block that fits
        struct mem_block *best = 0;
        uint64 best_size = 0;
        
        struct mem_block *current = free_head;
        while (current != 0) {
            uint64 block_size = get_size(current);
            
            if (block_size >= size) {
                if (best == 0 || block_size < best_size) {
                    best = current;
                    best_size = block_size;
                }
            }
            
            struct mem_block **next_ptr = get_free_next(current);
            current = *next_ptr;
        }
        return best;
        
    } else {
        // WORST FIT: Find largest block
        struct mem_block *worst = 0;
        uint64 worst_size = 0;
        
        struct mem_block *current = free_head;
        while (current != 0) {
            uint64 block_size = get_size(current);
            
            if (block_size >= size) {
                if (worst == 0 || block_size > worst_size) {
                    worst = current;
                    worst_size = block_size;
                }
            }
            
            struct mem_block **next_ptr = get_free_next(current);
            current = *next_ptr;
        }
        return worst;
    }
}

// Merge a block with its neighbors if they're free
static void
merge_with_neighbors(struct mem_block *block)
{
    // Try to merge with next block
    if (block->next_block != 0 && is_free(block->next_block)) {
        struct mem_block *next = block->next_block;
        
        // Remove next block from free list
        remove_from_free_list(next);
        
        // Combine sizes (add next block's size + its header)
        uint64 new_size = get_size(block) + sizeof(struct mem_block) + get_size(next);
        set_size(block, new_size);
        
        // Update block list pointers
        block->next_block = next->next_block;
        if (next->next_block != 0) {
            next->next_block->prev_block = block;
        }
    }
    
    // Try to merge with previous block
    if (block->prev_block != 0 && is_free(block->prev_block)) {
        struct mem_block *prev = block->prev_block;
        
        // Remove current block from free list (it was just added)
        remove_from_free_list(block);
        
        // Combine sizes
        uint64 new_size = get_size(prev) + sizeof(struct mem_block) + get_size(block);
        set_size(prev, new_size);
        
        // Update block list pointers
        prev->next_block = block->next_block;
        if (block->next_block != 0) {
            block->next_block->prev_block = prev;
        }
        
        // Note: prev is already in the free list, so we're done
    }
}

// Split a block if it's significantly larger than needed
// Returns 1 if split occurred, 0 otherwise
static int
split_block(struct mem_block *block, uint64 needed_size)
{
    uint64 block_size = get_size(block);
    
    // Only split if we have enough leftover space for a new block
    // Need: header (32 bytes) + minimum data (16 bytes) = 48 bytes minimum
    uint64 leftover = block_size - needed_size;
    
    if (leftover < 48) {
        // Not enough space to split, use entire block
        return 0;
    }
    
    // Create new block from leftover space
    struct mem_block *new_block = (struct mem_block*)((char*)(block + 1) + needed_size);
    
    // Initialize new block
    new_block->name[0] = '\0';
    set_size(new_block, leftover - sizeof(struct mem_block));
    set_free(new_block, 1);  // Mark as free
    
    // Update original block size
    set_size(block, needed_size);
    
    // Insert new block into block list (after current block)
    new_block->next_block = block->next_block;
    new_block->prev_block = block;
    
    if (block->next_block != 0) {
        block->next_block->prev_block = new_block;
    }
    block->next_block = new_block;
    
    // Add new block to free list
    add_to_free_list(new_block);

    // Merge with neighbors if they're also free
    merge_with_neighbors(new_block);
    
    return 1;  // Split occurred
}

void*
malloc(uint nbytes)
{
    if (nbytes == 0) {
        return 0;
    }
    
    // Align size
    uint64 size = align_size(nbytes);
    if (size < 16) {
        size = 16;
    }
    
    // Try to find a free block (using current algorithm)
    struct mem_block *block = find_free_block(size);
    
    if (block != 0) {
        // Found a free block - reuse it!
        remove_from_free_list(block);
        set_free(block, 0);  // Mark as used
        
        // Try to split the block if it's too large
        split_block(block, size);
        
        // Scribble reused block
        void *ptr = (void*)(block + 1);
        scribble_memory(ptr, get_size(block));
        return ptr;
        
    } else {
        // No free block found - request new memory from OS
        block = request_memory(size);
        if (block == 0) {
            return 0;
        }
        
        // Scribble new block
        void *ptr = (void*)(block + 1);
        scribble_memory(ptr, get_size(block));
        return ptr;
    }
}

// Return memory to OS if the last block is free and >= 4096 bytes
static void
return_memory_to_os(void)
{
    if (head == 0) {
        return;  // No blocks at all
    }
    
    // Find the last block
    struct mem_block *last = head;
    while (last->next_block != 0) {
        last = last->next_block;
    }
    
    // Check if last block is free and >= one page (4096 bytes)
    if (!is_free(last)) {
        return;  // Last block is in use, can't return
    }

    // Checks total block size (data + header)
    uint64 data_size = get_size(last);
    uint64 total_block_size = data_size + sizeof(struct mem_block);
    
    if (total_block_size < 4096) {
        return;  // Too small to return to OS
    }
    
    // Calculate how many complete pages we can return
    uint64 pages_to_return = total_block_size / 4096;
    uint64 bytes_to_return = pages_to_return * 4096;
    
    // Remove this block from the free list
    remove_from_free_list(last);
    
    // Update the block list
    if (last->prev_block != 0) {
        // There are blocks before this one
        last->prev_block->next_block = 0;
    } else {
        // This was the only block
        head = 0;
    }
    
    // Return memory to OS with negative sbrk
    sbrk(-(int)bytes_to_return);
}

void
free(void *ptr)
{
    if (ptr == 0) {
        return;
    }
    
    // Get block header
    struct mem_block *block = (struct mem_block*)ptr - 1;
    
    // Mark as free
    set_free(block, 1);
    
    // Add to free list
    add_to_free_list(block);
    
    // Merge with adjacent free blocks
    merge_with_neighbors(block);

    // Try to return memory to OS if appropriate
    return_memory_to_os();
}

void*
calloc(uint nmemb, uint size)
{
    uint64 total = nmemb * size;
    void *ptr = malloc(total);
    
    if (ptr != 0) {
        memset(ptr, 0, total);
    }
    
    return ptr;
}

void*
realloc(void *ptr, uint size)
{
    // Edge case 1: If ptr is NULL, behave like malloc
    if (ptr == 0) {
        return malloc(size);
    }
    
    // Edge case 2: If size is 0, behave like free
    if (size == 0) {
        free(ptr);
        return 0;
    }
    
    // Get the block header
    struct mem_block *block = (struct mem_block*)ptr - 1;
    uint64 current_size = get_size(block);
    
    // Align requested size
    uint64 new_size = align_size(size);
    if (new_size < 16) {
        new_size = 16;
    }
    
    // Case 1: Block already has enough space (due to alignment or previous size)
    if (new_size <= current_size) {
        // Shrinking or staying same size
        
        // Try to split off leftover space if significant
        if (current_size - new_size >= 48) {
            // Enough space to create a new free block
            split_block(block, new_size);
        }
        
        return ptr;  // Same pointer, resized in place
    }
    
    // Case 2: Try to expand into next block if it's free
    if (block->next_block != 0 && is_free(block->next_block)) {
        struct mem_block *next = block->next_block;
        uint64 next_size = get_size(next);
        uint64 combined_size = current_size + sizeof(struct mem_block) + next_size;
        
        if (combined_size >= new_size) {
            // We can expand by consuming the next block!
            remove_from_free_list(next);
            
            // Merge with next block
            set_size(block, combined_size);
            block->next_block = next->next_block;
            if (next->next_block != 0) {
                next->next_block->prev_block = block;
            }
            
            // Scribble the NEW space that was just added
            if (scribble_enabled) {
                char *new_space = (char*)ptr + current_size;
                uint64 new_space_size = combined_size - current_size;
                scribble_memory(new_space, new_space_size);
            }
            
            // Try to split if we have leftover space
            if (combined_size - new_size >= 48) {
                split_block(block, new_size);
            }
            
            return ptr;  // Same pointer, expanded in place
        }
    }
    
    // Case 3: Can't resize in place - allocate new block, copy, and free old
    void *new_ptr = malloc(size);  // malloc already scribbles the entire new block
    if (new_ptr == 0) {
        return 0;  // Allocation failed
    }
    
    // Copy data from old block to new block
    // Copy the minimum of old size and new size
    uint64 copy_size = current_size < new_size ? current_size : new_size;
    char *src = (char*)ptr;
    char *dst = (char*)new_ptr;
    for (uint64 i = 0; i < copy_size; i++) {
        dst[i] = src[i];
    }
    
    // Note: malloc already scribbled the entire new block.
    // The copy above overwrote scribble in the copied region,
    // but any space beyond copy_size still has 0xAA from malloc.
    
    // Free the old block
    free(ptr);
    
    return new_ptr;  // Return new pointer
}

//=============================================================================
// Configuration Functions
//=============================================================================

void
malloc_setfsm(int algorithm)
{
    if (algorithm >= 0 && algorithm <= 2) {
        fsm_algorithm = algorithm;
    }
}

// Set the name of a block for debugging
void
malloc_name(void *ptr, char *name)
{
    if (ptr == 0) {
        return;
    }
    
    struct mem_block *block = (struct mem_block*)ptr - 1;
    
    // Copy name (max 7 chars + null terminator)
    int i;
    for (i = 0; i < 7 && name[i] != '\0'; i++) {
        block->name[i] = name[i];
    }
    block->name[i] = '\0';
}

int
malloc_leaks(void)
{
    int leak_count = 0;
    uint64 leaked_bytes = 0;
    
    // We can't use printf in umalloc.c, so we'll just count
    // The test program will call a separate function to print
    
    struct mem_block *current = head;
    while (current != 0) {
        if (!is_free(current)) {
            leak_count++;
            leaked_bytes += get_size(current);
        }
        current = current->next_block;
    }
    
    // Return 1 if leaks found, 0 if no leaks
    return (leak_count > 0) ? 1 : 0;
}

void
malloc_scribble(int enable)
{
    scribble_enabled = enable;
}
