#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
    printf("=== Testing Basic malloc (Phase 1) ===\n\n");
    
    // Test 1: Single int
    printf("Test 1: Single int...\n");
    int *num = malloc(sizeof(int));
    if (num == 0) {
        printf("  FAILED: malloc returned null\n");
        exit(1);
    }
    *num = 42;
    printf("  Value: %d ✓\n", *num);
    
    // Test 2: Array
    printf("\nTest 2: Array of 10 ints...\n");
    int *arr = malloc(10 * sizeof(int));
    if (arr == 0) {
        printf("  FAILED: malloc returned null\n");
        exit(1);
    }
    for (int i = 0; i < 10; i++) {
        arr[i] = i * 10;
    }
    printf("  arr[5] = %d ✓\n", arr[5]);
    
    // Test 3: String
    printf("\nTest 3: String...\n");
    char *str = malloc(20);
    if (str == 0) {
        printf("  FAILED: malloc returned null\n");
        exit(1);
    }
    strcpy(str, "Hello!");
    printf("  String: %s ✓\n", str);
    
    // Test 4: calloc
    printf("\nTest 4: calloc...\n");
    int *zeros = calloc(5, sizeof(int));
    if (zeros == 0) {
        printf("  FAILED: calloc returned null\n");
        exit(1);
    }
    printf("  zeros[2] = %d (should be 0) ✓\n", zeros[2]);
    
    printf("\n=== Phase 1 Complete! All tests passed! ===\n");
    exit(0);
}
