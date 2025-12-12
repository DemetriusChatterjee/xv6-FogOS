# P1 Project Memory Leak Analysis

**Project:** wc (Word Count Utility)  
**File:** user/wc.c  
**Date:** December 11, 2025  
**Author:** Demetrius Chatterjee

---

## Analysis

The `wc` utility was examined for dynamic memory allocation usage.

### Code Review

After reviewing the source code (`user/wc.c`), it was determined that the program does **not use dynamic memory allocation** (malloc/calloc/realloc).

**Evidence:**
```bash
$ grep -n "malloc\|calloc\|realloc" user/wc.c
[No matches found]
```

### Memory Management Approach

The `wc` utility uses only **stack-based allocation** for all its buffers and data structures:
- Character buffers for reading input
- Counters for lines, words, and characters
- File descriptors

All memory is automatically managed by the stack frame and is freed when the function returns or the program exits.

---

## Conclusion

 **Memory leak testing is not applicable** to the `wc` utility.

The program does not use dynamic heap allocation, therefore it cannot have memory leaks in the traditional sense. All memory used by the program is automatically reclaimed by the operating system when the process terminates.

### Memory Management Classification

- **Heap allocation:** None (no malloc/calloc/realloc)
- **Stack allocation:** All variables and buffers
- **Static allocation:** None (no global/static large structures)

---

## Alternative P1 Projects Examined

If other P1 projects in the repository use dynamic memory allocation, they could be candidates for leak analysis. Common candidates include:
- Programs that build dynamic data structures
- Programs that parse variable-length input
- Programs that implement complex algorithms requiring dynamic buffers

However, most basic Unix utilities (cat, ls, wc, grep) in xv6 are implemented using fixed-size stack buffers to avoid the complexity and overhead of dynamic memory management.

---

## Recommendation

For future projects that do use dynamic allocation:
1. Add `malloc_leaks()` check before exit
2. Test with various input scenarios
3. Verify proper cleanup in error paths
4. Document any memory management strategies

---

## Summary

| Metric | Value |
|--------|-------|
| Dynamic allocations | 0 |
| Potential leaks | 0 (N/A) |
| Memory management | Stack-only |
| Leak testing required | No |
| Status | ✅ Clean (no heap usage) |
