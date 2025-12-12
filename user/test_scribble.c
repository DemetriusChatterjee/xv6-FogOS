#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
    printf("=== Testing Scribbling (Phase 7) ===\n\n");
    
    // Test 1: Without scribbling
    printf("Test 1: Allocate without scribbling\n");
    malloc_scribble(0);
    
    char *a = malloc(10);
    printf("First byte without scribble: 0x%x (probably 0)\n", (unsigned char)a[0]);
    free(a);
    
    // Test 2: With scribbling
    printf("\nTest 2: Allocate with scribbling enabled\n");
    malloc_scribble(1);
    
    char *b = malloc(10);
    printf("First byte with scribble: 0x%x (should be 0xAA)\n", (unsigned char)b[0]);
    printf("Fifth byte with scribble: 0x%x (should be 0xAA)\n", (unsigned char)b[4]);
    
    if ((unsigned char)b[0] == 0xAA && (unsigned char)b[4] == 0xAA) {
        printf("✓ Scribbling works!\n");
    }
    
    // Test 3: Reused blocks also scribbled
    printf("\nTest 3: Reused blocks are scribbled\n");
    strcpy(b, "test");  // Write data
    free(b);
    
    char *c = malloc(10);  // Should reuse b's block
    printf("Reused block first byte: 0x%x (should be 0xAA, not 't')\n", (unsigned char)c[0]);
    
    if ((unsigned char)c[0] == 0xAA) {
        printf("✓ Reused blocks are scribbled!\n");
    }
    
    // Test 4: Expanded space in realloc is scribbled
    printf("\nTest 4: Expanded space in realloc is scribbled\n");
    char *d = malloc(20);
    strcpy(d, "short");
    
    char *e = realloc(d, 50);  // Expand
    printf("Byte 30 in expanded space: 0x%x (should be 0xAA)\n", (unsigned char)e[30]);
    
    if ((unsigned char)e[30] == 0xAA) {
        printf("✓ Expanded space is scribbled!\n");
    }
    
    printf("\n=== Scribbling Complete! ===\n");
    exit(0);
}
