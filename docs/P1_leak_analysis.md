# P1 Project Memory Leak Analysis

**Project:** echo, less, and more utilities  
**Repository:** https://github.com/manasakri/FogOSv2.git  
**Pull Request:** User-space utilities (echo, less, more)  
**Date:** December 11, 2025  
**Author:** Demetrius Chatterjee

---

## Overview

This analysis examines the memory management practices of three user-space utilities added to FogOS/xv6:
- **echo**: Prints arguments to stdout
- **less**: Interactive pager with navigation
- **more**: Simple pager with screenful display

---

## Analysis

### **echo.c**

**Memory Allocation:** None

The `echo` utility does not use dynamic memory allocation. All operations use stack-based buffers.

```bash
$ grep -n "malloc\|calloc\|realloc" user/echo.c
[No matches found]
```

**Conclusion:** No dynamic allocation, therefore no leak testing required.

---

### **more.c**

**Memory Allocation:** None

The `more` utility does not use dynamic memory allocation. It uses fixed-size buffers for reading and displaying content.

```bash
$ grep -n "malloc\|calloc\|realloc" user/more.c
[No matches found]
```

**Conclusion:** No dynamic allocation, therefore no leak testing required.

---

### **less.c**

**Memory Allocation:** Yes (Line 48)

The `less` utility uses `malloc()` to load file contents into memory:

```c
// Line 48 in load_file() function
lines[total_lines] = malloc(strlen(buf)+1);
```

This allocates memory for each line of the input file (up to MAX_LINES = 100).

**Memory Deallocation:** Yes (Lines 154-156)

The utility properly frees all allocated memory before exit:

```c
// Free memory
for (int i = 0; i < total_lines; i++) {
    free(lines[i]);
}
```

---

## Test Procedure

Added leak detection to `less.c` before each `exit()` call:

```c
printf("\n=== LEAK CHECK (less) ===\n");
if (malloc_leaks()) {
    printf("WARNING: Memory leaks in less!\n");
    malloc_print();
} else {
    printf("SUCCESS: No leaks.\n");
}
```

**Exit points tested:**
- Line 165: Usage error (before file load)
- Line 177: Help display (before file load)
- Line 184: File open error (before file load)
- Line 189: Normal exit (after file processing and cleanup)

---

## Test Results

### Test Case 1: Normal Usage

**Command:**
```bash
$ less moreLessTest1.txt
[Navigate through file, quit with 'q']
```

**Output:**
```
[File content displayed - 24 lines shown]
--Less--
q
=== LEAK CHECK (less) ===
SUCCESS: No leaks.
```

**Result:** No memory leaks detected

---

### Test Case 2: Help Display

**Command:**
```bash
$ less --help
```

**Output:**
```
Usage: less <filename>

Interactive Navigation:
  <Space> : Next page
  <Enter> : Next line
  b       : Previous page
  g       : Go to beginning
  G       : Go to end
  Up/Down : Scroll up or down one line
  q       : Quit

Shows --Less-- prompt when waiting for user input.
=== LEAK CHECK (less) ===
SUCCESS: No leaks.
```

**Result:** No memory leaks detected (no malloc called in this path)

---

### Test Case 3: File Not Found Error

**Command:**
```bash
$ less nonexistent.txt
```

**Output:**
```
less: cannot open nonexistent.txt
Try 'less --help' for more information.
=== LEAK CHECK (less) ===
SUCCESS: No leaks.
```

**Result:** No memory leaks detected (no malloc called before error)

---

### Test Case 4: Missing Argument Error

**Command:**
```bash
$ less
```

**Output:**
```
Usage: less <file>
Try 'less --help' for more information.
=== LEAK CHECK (less) ===
SUCCESS: No leaks.
```

**Result:** No memory leaks detected (no malloc called before error)

---

## Code Review Findings

### Strengths

1. **Proper Memory Management**
   - All `malloc()` calls have corresponding `free()` calls
   - Memory is freed in a loop matching the allocation loop
   - Cleanup happens before normal exit

2. **Clean Exit Paths**
   - Error paths exit before any allocation occurs
   - No memory is leaked in error scenarios
   - Help and usage messages don't allocate memory

3. **Well-Structured Code**
   - Clear separation between file loading and display logic
   - Memory management is centralized in the `less()` function
   - Easy to verify correctness

### Observations

1. **Limited File Size**
   - Maximum 100 lines (MAX_LINES) can be loaded
   - Maximum 128 characters per line (LINE_BUF)
   - These limits prevent excessive memory usage

2. **All-at-Once Loading**
   - Entire file is loaded into memory before display
   - This design choice enables bidirectional navigation
   - Trade-off: memory usage vs. functionality

---

## Summary

| Program | Uses malloc? | Memory Leaks? | Status |
|---------|--------------|---------------|--------|
| echo    | No           | N/A           | Clean |
| more    | No           | N/A           | Clean |
| less    | Yes          | **None found** | Clean |

---

## Conclusion

**All utilities demonstrate excellent memory management practices.**

The `less` utility, which is the only program using dynamic memory allocation, properly frees all allocated memory before termination. All test scenarios (normal operation, error conditions, and help display) passed without detecting any memory leaks.

**Recommendation:** The code is production-ready from a memory management perspective. No fixes are required.

---

## Pull Request Comment

**Repository:** https://github.com/manasakri/FogOSv2.git

**Status:** No leaks found - Clean implementation

**Findings:**
- Tested `echo`, `more`, and `less` utilities for memory leaks
- Only `less` uses dynamic allocation (malloc for line storage)
- All allocated memory is properly freed before exit
- Tested multiple scenarios: normal use, errors, help display
- All tests passed with zero memory leaks detected

**Conclusion:** The memory management in this PR is excellent. The code properly cleans up all allocated resources. No changes needed.

---

## Testing Tools

**Leak Detection:** Custom malloc implementation with `malloc_leaks()` and `malloc_print()` functions  
**Test Environment:** xv6 on QEMU  
**Test Date:** December 11, 2025
