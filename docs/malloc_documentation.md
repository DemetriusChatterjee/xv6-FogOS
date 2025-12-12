# Custom Memory Allocator (malloc) Documentation

**Project 3: Memory Allocator Implementation**  
**Author:** Demetrius Chatterjee  
**Date:** December 2025

---

## Table of Contents

1. [Overview](#overview)
2. [Architecture](#architecture)
3. [Core Functions](#core-functions)
4. [Advanced Features](#advanced-features)
5. [Configuration Functions](#configuration-functions)
6. [Implementation Details](#implementation-details)
7. [Usage Examples](#usage-examples)
8. [Testing](#testing)
9. [Design Decisions](#design-decisions)

---

## Overview

This is a custom memory allocator implementation for xv6 that provides dynamic memory allocation capabilities. The allocator manages heap memory through a doubly-linked list of memory blocks, supports multiple allocation strategies, and includes debugging features.

### Key Features

- **Dynamic memory allocation**: `malloc()`, `free()`, `calloc()`, `realloc()`
- **Multiple allocation strategies**: First fit, best fit, worst fit
- **Block splitting**: Efficiently divides large blocks when only part is needed
- **Block merging**: Coalesces adjacent free blocks to reduce fragmentation
- **Memory leak detection**: Identifies unreleased memory allocations
- **Memory scribbling**: Fills freed/reallocated memory with patterns for debugging
- **OS memory management**: Returns unused memory to the operating system

---

## Architecture

### Memory Block Structure

Each memory block consists of a **header** (32 bytes) followed by the **data area**:

```c
struct mem_block {
    char name[8];               // Optional debug name (7 chars + null terminator)
    uint64 size;                // Size of data area (bit 0 = free flag)
    struct mem_block *next_block;  // Next block in memory order
    struct mem_block *prev_block;  // Previous block in memory order
};
```

**Size field encoding:**
- Bits 63-1: Actual size of the data area
- Bit 0: Free flag (1 = free, 0 = used)

This encoding works because all sizes are aligned to 16 bytes, so bit 0 is always available.

### Free List Structure

Free blocks maintain a **separate doubly-linked free list** using pointers stored in their data area:

```
Free block data area:
[0-7 bytes]:  struct mem_block *next_free
[8-15 bytes]: struct mem_block *prev_free
[16+ bytes]:  Unused
```

This allows the allocator to quickly find free blocks without scanning all memory.

### Memory Layout Example

```
┌─────────────┬──────────────────┐
│   Header    │   Data (used)    │  Block A (USED)
│   32 bytes  │   144 bytes      │
├─────────────┼──────────────────┤
│   Header    │   Free pointers  │  Block B (FREE)
│   32 bytes  │   80 bytes       │
├─────────────┼──────────────────┤
│   Header    │   Data (used)    │  Block C (USED)
│   32 bytes  │   176 bytes      │
└─────────────┴──────────────────┘
```

---

## Core Functions

### `void* malloc(uint nbytes)`

Allocates memory for the specified number of bytes.

**Parameters:**
- `nbytes`: Number of bytes to allocate

**Returns:**
- Pointer to allocated memory, or `NULL` on failure

**Behavior:**
1. Rounds `nbytes` up to 16-byte alignment (minimum 16 bytes)
2. Searches free list using current allocation strategy
3. If free block found:
   - Removes it from free list
   - Splits if significantly larger than needed
   - Returns pointer to data area
4. If no free block found:
   - Requests memory from OS via `sbrk()`
   - Creates leftover free block if space remains
   - Returns pointer to allocated block

**Example:**
```c
char *buffer = malloc(100);
if (buffer == NULL) {
    printf("Allocation failed!\n");
    exit(1);
}
// Use buffer...
free(buffer);
```

---

### `void free(void *ptr)`

Frees previously allocated memory.

**Parameters:**
- `ptr`: Pointer to memory to free (obtained from `malloc`, `calloc`, or `realloc`)

**Returns:** Nothing

**Behavior:**
1. Marks block as free (sets bit 0 of size)
2. Adds block to free list (at tail, maintaining insertion order)
3. Attempts to merge with adjacent free blocks
4. Returns memory to OS if last block is ≥4096 bytes

**Example:**
```c
char *data = malloc(256);
// Use data...
free(data);
data = NULL;  // Good practice to avoid use-after-free
```

**Important:** Freeing `NULL` is safe (no-op). Freeing the same pointer twice causes undefined behavior.

---

### `void* calloc(uint nmemb, uint size)`

Allocates memory for an array and initializes it to zero.

**Parameters:**
- `nmemb`: Number of elements
- `size`: Size of each element in bytes

**Returns:**
- Pointer to allocated and zeroed memory, or `NULL` on failure

**Behavior:**
1. Calculates total size: `nmemb * size`
2. Calls `malloc(total_size)`
3. Initializes entire memory region to zero using `memset()`

**Example:**
```c
int *array = calloc(10, sizeof(int));
// array[0] through array[9] are all initialized to 0
free(array);
```

---

### `void* realloc(void *ptr, uint size)`

Resizes a previously allocated memory block.

**Parameters:**
- `ptr`: Pointer to existing allocation (or `NULL`)
- `size`: New size in bytes (or `0` to free)

**Returns:**
- Pointer to resized memory (may be same or different address), or `NULL` on failure

**Behavior:**

**Special cases:**
- If `ptr == NULL`: behaves like `malloc(size)`
- If `size == 0`: behaves like `free(ptr)` and returns `NULL`

**Normal operation:**
1. **Shrinking** (new size < current size):
   - Keeps same pointer
   - Splits off excess space into new free block if ≥48 bytes
   
2. **Growing** - attempts in order:
   - **In-place expansion**: If next block is free and large enough, merges it
   - **New allocation**: Allocates new block, copies data, frees old block

**Example:**
```c
char *buffer = malloc(100);
strcpy(buffer, "Hello");

// Need more space
buffer = realloc(buffer, 200);  // May move to new location
if (buffer == NULL) {
    printf("Realloc failed!\n");
    exit(1);
}

// Shrink
buffer = realloc(buffer, 50);   // Same pointer, space freed
free(buffer);
```

---

## Advanced Features

### Block Splitting

When a free block is significantly larger than the requested size, it is split:

**Threshold:** Leftover space must be ≥48 bytes (32-byte header + 16-byte minimum data)

**Example:**
```
Before: [FREE: 400 bytes]
malloc(80) with splitting:
After:  [USED: 80 bytes] [FREE: 288 bytes]
        (32 header + 80 data + 32 header + 256 data)
```

This reduces internal fragmentation and makes better use of memory.

---

### Block Merging

When a block is freed, the allocator attempts to merge it with adjacent free blocks:

**Merge operations:**
1. Try to merge with next block (if free)
2. Try to merge with previous block (if free)

**Example:**
```
Before: [USED: A] [FREE: B] [USED: C] [FREE: D] [USED: E]

free(C):
After:  [USED: A] [FREE: B+C+D merged: 400 bytes] [USED: E]
```

This reduces external fragmentation and increases the likelihood of satisfying large allocations.

---

### Memory Return to OS

When the **last block** in the heap is free and ≥4096 bytes (one page), the allocator returns it to the OS:

**Process:**
1. Remove block from free list
2. Update block list to remove it
3. Call `sbrk()` with negative value to shrink heap

**Example:**
```
Before free:
[USED blocks...] [FREE: 8192 bytes at end]

After free (auto-triggered):
[USED blocks...] 
Heap shrunk by 8192 bytes
```

This ensures the allocator doesn't hold onto large amounts of unused memory.

---

## Configuration Functions

### `void malloc_setfsm(int algorithm)`

Sets the free space management (FSM) allocation strategy.

**Parameters:**
- `algorithm`: 
  - `0` = First fit
  - `1` = Best fit  
  - `2` = Worst fit

**Strategies:**

**First Fit (default):**
- Returns the **first** free block large enough
- **Fast** (stops searching once suitable block found)
- **Medium fragmentation**

**Best Fit:**
- Returns the **smallest** free block that fits
- **Slower** (must scan entire free list)
- **Low fragmentation** (minimizes wasted space per allocation)

**Worst Fit:**
- Returns the **largest** free block
- **Slower** (must scan entire free list)
- **High fragmentation** but avoids creating tiny unusable blocks

**Example:**
```c
malloc_setfsm(0);  // Use first fit
char *a = malloc(100);

malloc_setfsm(1);  // Switch to best fit
char *b = malloc(50);

malloc_setfsm(2);  // Switch to worst fit
char *c = malloc(200);
```

---

### `void malloc_name(void *ptr, char *name)`

Assigns a debug name to an allocated block.

**Parameters:**
- `ptr`: Pointer to allocated memory
- `name`: Name string (max 7 characters + null terminator)

**Purpose:** 
Helps identify blocks when debugging with `malloc_print()`.

**Example:**
```c
char *buffer = malloc(256);
malloc_name(buffer, "MainBuf");

malloc_print();
// Output shows: [BLOCK ...] 256 [USED] 'MainBuf'
```

---

### `int malloc_leaks(void)`

Checks for memory leaks (allocated blocks that haven't been freed).

**Returns:**
- `1` if leaks detected
- `0` if no leaks

**Behavior:**
Scans all blocks and counts how many are still marked as USED. Any USED blocks at program termination represent memory leaks.

**Example:**
```c
char *leak1 = malloc(100);
char *leak2 = malloc(200);
free(leak2);

if (malloc_leaks()) {
    printf("WARNING: Memory leaks detected!\n");
}
// Prints warning because leak1 was never freed
```

---

### `void malloc_scribble(int enable)`

Enables/disables memory scribbling for debugging.

**Parameters:**
- `enable`: `1` to enable, `0` to disable

**Behavior:**
When enabled, fills memory with `0xAA` pattern in these situations:
- When reusing a freed block in `malloc()`
- When allocating a new block from OS
- When `realloc()` expands into adjacent space

**Purpose:**
Helps detect:
- Use of uninitialized memory (you'll see `0xAA` bytes)
- Use-after-free bugs (freed memory contains `0xAA`)
- Buffer overruns (check neighboring blocks for `0xAA` corruption)

**Example:**
```c
malloc_scribble(1);  // Enable scribbling

char *buf = malloc(100);
printf("%x\n", buf[0]);  // Prints "aa" (scribbled)

// Initialize the buffer yourself before use!
memset(buf, 0, 100);

free(buf);
```

---

### `void malloc_print(void)`

Prints the current state of all memory blocks and the free list.

**Output format:**
```
-- Current Memory State --
[BLOCK 0x5000-0x50B0] 176    [USED]  'Name'
[BLOCK 0x50B0-0x5100] 80     [FREE]  'B'
...

-- Free List --
[0x50B0] -> [0x51B0] -> NULL
```

**Purpose:**
- Debugging allocator behavior
- Visualizing memory fragmentation
- Verifying free list integrity
- Checking block sizes and addresses

**Example usage:**
```c
char *a = malloc(100);
malloc_name(a, "A");
char *b = malloc(50);
malloc_name(b, "B");

malloc_print();  // See current allocations

free(b);
malloc_print();  // See B is now free
```

---

## Implementation Details

### Alignment

All allocations are aligned to **16-byte boundaries**:
- Provides optimal CPU access on most architectures
- Allows bit 0 of size field to be used as free flag
- Formula: `aligned_size = (size + 15) & ~15`

Minimum allocation is **16 bytes** to ensure free block pointers fit.

---

### Free List Management

**Insertion strategy:** Append to tail (FIFO order)
- Maintains order blocks were freed
- Provides consistent first-fit behavior

**Removal:** O(1) operation using doubly-linked list

**Storage:** Uses first 16 bytes of freed block's data area
- `next_free` pointer at offset 0
- `prev_free` pointer at offset 8

---

### Memory Request Strategy

When no suitable free block exists:
1. Calculate pages needed: `pages = (size + header + 4095) / 4096`
2. Request `pages * 4096` bytes via `sbrk()`
3. Create block with requested size
4. Create free block from leftover space (if ≥48 bytes remain)

This ensures we always request memory in page-sized chunks while minimizing waste.

---

### Merge Algorithm

**Forward merge** (with next block):
```
1. Check if next block exists and is free
2. Remove next block from free list
3. Add next block's size + header to current block
4. Update block list pointers
```

**Backward merge** (with previous block):
```
1. Check if previous block exists and is free
2. Remove current block from free list  
3. Add current block's size + header to previous block
4. Update block list pointers
```

Both merges can happen in a single `free()` call, combining 3 blocks into 1.

---

## Usage Examples

### Basic Allocation

```c
#include "kernel/types.h"
#include "user/user.h"

int main(void) {
    // Allocate memory
    char *buffer = malloc(256);
    if (buffer == NULL) {
        printf("Allocation failed\n");
        exit(1);
    }
    
    // Use the memory
    strcpy(buffer, "Hello, malloc!");
    printf("%s\n", buffer);
    
    // Free when done
    free(buffer);
    
    exit(0);
}
```

---

### Array Allocation with calloc

```c
int main(void) {
    // Allocate array of 100 integers, initialized to 0
    int *numbers = calloc(100, sizeof(int));
    
    // Use array
    for (int i = 0; i < 100; i++) {
        numbers[i] = i * 2;
    }
    
    // Free when done
    free(numbers);
    
    exit(0);
}
```

---

### Dynamic Resizing with realloc

```c
int main(void) {
    int *array = malloc(10 * sizeof(int));
    malloc_name(array, "Array");
    
    // Fill initial array
    for (int i = 0; i < 10; i++) {
        array[i] = i;
    }
    
    // Need more space
    array = realloc(array, 20 * sizeof(int));
    if (array == NULL) {
        printf("Realloc failed\n");
        exit(1);
    }
    
    // Fill expanded portion
    for (int i = 10; i < 20; i++) {
        array[i] = i;
    }
    
    free(array);
    exit(0);
}
```

---

### Testing Different Allocation Strategies

```c
int main(void) {
    // Allocate and free some blocks to create fragmentation
    char *a = malloc(100);
    char *b = malloc(50);
    char *c = malloc(200);
    free(b);  // Creates hole in middle
    
    // Test first fit
    malloc_setfsm(0);
    char *d = malloc(30);  // Uses first suitable block
    malloc_print();
    
    free(d);
    
    // Test best fit
    malloc_setfsm(1);
    d = malloc(30);  // Uses smallest suitable block
    malloc_print();
    
    free(d);
    
    // Test worst fit
    malloc_setfsm(2);
    d = malloc(30);  // Uses largest block
    malloc_print();
    
    // Cleanup
    free(a);
    free(c);
    free(d);
    
    exit(0);
}
```

---

### Memory Leak Detection

```c
int main(void) {
    char *leak1 = malloc(100);
    malloc_name(leak1, "Leak1");
    
    char *leak2 = malloc(200);
    malloc_name(leak2, "Leak2");
    
    char *not_leak = malloc(50);
    malloc_name(not_leak, "OK");
    free(not_leak);  // Properly freed
    
    // Check for leaks before exit
    if (malloc_leaks()) {
        printf("WARNING: Memory leaks detected!\n");
        malloc_print();  // Show which blocks leaked
    }
    
    // Fix leaks
    free(leak1);
    free(leak2);
    
    if (!malloc_leaks()) {
        printf("All memory freed correctly!\n");
    }
    
    exit(0);
}
```

---

### Debugging with Scribbling

```c
int main(void) {
    malloc_scribble(1);  // Enable scribbling
    
    char *buf = malloc(100);
    
    // Memory contains 0xAA pattern
    printf("Uninitialized byte: 0x%x\n", (unsigned char)buf[0]);
    // Prints: "Uninitialized byte: 0xaa"
    
    // Initialize before use
    memset(buf, 0, 100);
    strcpy(buf, "Safe to use now");
    
    free(buf);
    
    // After free, memory is scribbled again
    // Accessing buf[0] now would show 0xAA (don't actually do this!)
    
    exit(0);
}
```

---

## Testing

### Test Programs

**mt80.c** - Tests basic functionality (70-80% features):
- Block allocation and alignment
- Free list management
- First fit algorithm
- Block splitting

**mt90.c** - Tests advanced functionality (90% features):
- Block merging
- Memory return to OS
- `realloc()` in various scenarios

---

### Additional Test Programs

#### **test_malloc.c**
**Purpose:** Test basic malloc functionality

**Typical Contents:**
```c
int main(void) {
    char *ptr = malloc(100);
    if (ptr == NULL) {
        printf("malloc failed\n");
        exit(1);
    }
    printf("malloc success\n");
    free(ptr);
    exit(0);
}
```

**What It Tests:**
- malloc() returns valid pointer
- malloc() aligns properly
- Basic allocation/deallocation

---

#### **test_free.c**
**Purpose:** Test free() functionality

**Typical Contents:**
- Allocate multiple blocks
- Free some blocks
- Verify free list is updated
- Check malloc_print() output

**What It Tests:**
- free() marks blocks as free
- Free list is properly maintained
- Double-free detection (if implemented)

---

#### **test_reuse.c**
**Purpose:** Test block reuse (70% requirement)

**Typical Contents:**
- Allocate blocks A, B, C
- Free B
- Allocate D (should reuse B's space)
- Verify D is at B's old address

**What It Tests:**
- First fit algorithm
- Free block reuse
- Free list search logic

---

#### **test_split.c**
**Purpose:** Test block splitting (80% requirement)

**Typical Contents:**
- Allocate large block (e.g., 4096 bytes)
- Free it
- Allocate small block (e.g., 64 bytes)
- Verify large block was split
- Check for leftover free block

**What It Tests:**
- split_block() function
- Proper size calculation
- New free block creation and insertion

---

#### **test_merge.c**
**Purpose:** Test block merging (90% requirement)

**Typical Contents:**
- Allocate A, B, C (adjacent blocks)
- Free B
- Free A (should merge with B)
- Free C (should merge with A+B)
- Verify single large free block

**What It Tests:**
- merge_with_neighbors() function
- Forward and backward merging
- Free list maintenance after merge

---

#### **test_realloc.c**
**Purpose:** Test realloc() functionality (90% requirement)

**Typical Contents:**
- Test growing allocation
- Test shrinking allocation
- Test realloc with NULL pointer
- Test realloc with size 0
- Test in-place expansion

**What It Tests:**
- realloc() correctness
- Data preservation during realloc
- All realloc edge cases

---

#### **test_scribble.c**
**Purpose:** Test scribbling feature (95% requirement)

**Typical Contents:**
```c
malloc_scribble(1);  // Enable
char *buf = malloc(100);
// Check if buf contains 0xAA pattern
for (int i = 0; i < 100; i++) {
    if ((unsigned char)buf[i] != 0xAA) {
        printf("FAIL: scribbling not working\n");
        exit(1);
    }
}
printf("PASS: scribbling works\n");
```

**What It Tests:**
- malloc_scribble() toggle
- Memory filled with 0xAA pattern
- Pattern appears in malloc, realloc, reused blocks

---

#### **test_leaks.c**
**Purpose:** Test leak detection (95% requirement)

**Typical Contents:**
```c
// Test 1: No leaks
char *a = malloc(100);
free(a);
if (malloc_leaks()) {
    printf("FAIL: false positive\n");
}

// Test 2: With leaks
char *b = malloc(200);
// Don't free b
if (!malloc_leaks()) {
    printf("FAIL: didn't detect leak\n");
}
```

**What It Tests:**
- malloc_leaks() detection accuracy
- True positive (finds leaks)
- True negative (no false positives)

---

### Running Tests

```bash
$ make qemu
...
$ mt80
-- Current Memory State --
[Shows allocations and free list]

$ mt90
---- MERGE TEST ----
...
Success! start == end!

---- REALLOC TEST ----
[Shows realloc operations]
```

### Expected Behavior

**Successful test run:**
- All blocks properly aligned (addresses end in 0x0, 0x10, 0x20, etc.)
- Free list contains expected blocks
- Total memory equals page size multiples (4096, 8192, etc.)
- Merge test shows "Success! start == end!" (memory returned to OS)
- Realloc test shows proper resizing behavior

---

## Design Decisions

### Why Doubly-Linked Lists?

**Block list:**
- Allows forward and backward traversal
- Enables merging with previous block efficiently
- O(1) insertion/removal when you have a pointer to the block

**Free list:**
- Allows O(1) removal from middle of list
- Simplifies merge operations

### Why Store Free Pointers in Data Area?

**Advantages:**
- No memory overhead for free blocks
- Free blocks already exist in memory
- 16-byte minimum ensures enough space for pointers

**Alternative considered:**
Separate data structure for free list, but this wastes memory on metadata.

### Why FIFO Free List Order?

**Advantages:**
- Predictable first-fit behavior
- Matches test expectations
- Natural insertion order

**Alternatives considered:**
- Address-sorted: More complex, potential better locality
- LIFO (stack): Simpler but can cause fragmentation

### Why 16-Byte Alignment?

**Advantages:**
- Optimal for most CPU architectures
- Allows using bit 0 for free flag
- Prevents misaligned access issues

**Trade-off:**
- Up to 15 bytes wasted per allocation
- Acceptable for typical allocations (100+ bytes)

### Why Return Memory to OS?

**Advantages:**
- Prevents heap from growing unbounded
- Allows OS to reclaim memory for other processes
- Important in constrained environments (xv6)

**Implementation:**
- Only returns complete pages (4096 bytes)
- Only from end of heap (can't return middle blocks)
