/**
 * @file broken.c
 * @author mmalensek
 *
 * This program contains a series of buggy, broken, or strange C functions for
 * you to ponder. Your job is to analyze each function, fix whatever bugs the
 * functions might have, and then explain what went wrong. Sometimes the
 * compiler will give you a hint.
 *
 *  ____________
 * < Good luck! >
 *  ------------
 *      \   ^__^
 *       \  (oo)\_______
 *          (__)\       )\/\
 *              ||----w |
 *              ||     ||
 */

#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

static int func_counter = 1;
#define FUNC_START() printf("\n\n%d.) %s\n", func_counter++, __func__);

#pragma GCC diagnostic ignored "-Waggressive-loop-optimizations"
#pragma GCC diagnostic ignored "-Wdangling-pointer"
#pragma GCC diagnostic ignored "-Wformat-overflow"

/**
 * This code example was taken from the book 'Mastering C Pointers,' one of the
 * not so good ways to learn pointers. It was trying to demonstrate how to print
 * 'BNGULAR'... with pointers...? Maybe?
 *
 * (1) Fix the problem.
 * (2) Explain what's wrong with this code:
 *      Hint: where are string literals stored in memory?
 *      Hint: what is '66' in this example? Can we do better?

 
 *      Answer: String literals are stored in read-only memory,
 *      66 is B in ascii and it is easier to read B than 66.
 *      Char *a points to a fixed read-only literal, if we are going to write to it then we need
 *      to use char[] which provides a mutable array on the stack.
 */
void
angular(void)
{
  FUNC_START();

  char a[] = "ANGULAR";
  a[0] = 'B';
  printf("%s\n", a);
}

/**
 * This function is the next step after 'Hello world' -- it takes user input and
 * prints it back out! (Wow).
 *
 * But, unfortunately, it doesn't work.
 *
 * (1) Fix the problem.
 * (2) Explain what's wrong with this code:
 *
 *   (answer) = "char *name = 0;" is a null pointer and does not allocate any memory 
 */
void
greeter(void)
{
  FUNC_START();

  char name[128];

  printf("Please enter your name: ");
  gets(name, 127);

  // Remove newline character
  char *p = name;
  for ( ; *p != '\n' && *p != 0; p++) { }
  *p = '\0';

  printf("Hello, %s!\n", name);
}

/**
 * This code isn't so much broken, but more of an exercise in understanding how
 * C data types are represented in memory.
 *
 * (1) Fill in your guesses below to see if you can get all 6 correct on the
 *     first try.
 * (2) Explain *WHY* you get the sizes you do for each of the 6 entries.
 *     sizeof(int) and sizeof(float) are fairly straightforward.
 *      
 *     Answer: char is 1 byte, int is 4 bytes, float is 4 bytes
 *     things is 48 as it is made up of 12 ints (12*4=48) and 'A' is consdered int
 *     in c as it is 65 in ascii and "A\" is 2 bytes as it has A character and the null terminator.
 *
 */
#define SIZE_CHECK(sz, guess) (sz), sz == guess ? "Right!" : "Wrong!"
void
sizer(void)
{
  FUNC_START();

  int guesses[] = { 1, 4, 4, 48, 4, 2 }; // fill in 6 guesses here
  if (sizeof(guesses) / sizeof(int) != 6) {
    printf("Please enter a guess for each of the sizes below.\n");
    printf("Example: guesses[] = { 1, 4, 0, 0, 0, 0 }\n");
    printf("would mean sizeof(char) == 1, sizeof(int) == 4, and so on");
    return;
  }

  int things[12] = { 0 };
  printf("sizeof(char)   = %ld\t[%s]\n", SIZE_CHECK(sizeof(char), guesses[0]));
  printf("sizeof(int)    = %ld\t[%s]\n", SIZE_CHECK(sizeof(int), guesses[1]));
  printf("sizeof(float)  = %ld\t[%s]\n", SIZE_CHECK(sizeof(float), guesses[2]));
  printf("sizeof(things) = %ld\t[%s]\n", SIZE_CHECK(sizeof(things), guesses[3]));
  printf("sizeof('A')    = %ld\t[%s]\n", SIZE_CHECK(sizeof('A'), guesses[4]));
  printf("sizeof(\"A\")    = %ld\t[%s]\n", SIZE_CHECK(sizeof("A"), guesses[5]));
}

/**
 * This 'useful' function prints out an array of integers with their indexes, or
 * at least tries to. It even has a special feature where it adds '12' to the
 * array.
 *
 * (1) Fix the problem.
 * (2) Explain what's wrong with this code:
 *
 *   (answer): "14[stuff + 1] = 12;" is confusing so use stuff[15] to improve readibility
 *    and the upper bound of the for loop should be 100 not 1000 because we will get undefined behavior if we 
 *    go over 100 as stuff is only allocated space for 100 ints not 1000. We will read unallocated memory that is not for "stuff".
 */
void
displayer(void)
{
  FUNC_START();

  int stuff[100] = { 0 };

  /* Can you guess what the following does without running the program? */
  /* Rewrite it so it's easier to read. */
  stuff[15] = 12;

  for (int i = 0; i < 100; ++i) {
    printf("%d: %d\n", i, stuff[i]);
  }
}

/**
 * Adds up the contents of an array and prints the total. Unfortunately the
 * total is wrong! See main() for the arguments that were passed in.
 *
 * (1) Fix the problem.
 * (2) Explain what's wrong with this code:
 *
 *   (answer): arr as an arg is a pointer not a array as passed in so the total length is going to be wrong
 *   To fix this pass in the length of the array in the main and use another arg
 */
void
adder(int *arr, int length)
{
  FUNC_START();

  int total = 0;

  for (int i = 0; i < length; ++i) {
    total += arr[i];
  }

  printf("Total is: %d\n", total);
}

/**
 * This function is supposed to be somewhat like strcat, but it doesn't work.
 *
 * (1) Fix the problem.
 * (2) Explain what's wrong with this code:
 *
 *   (answer): buf lives on the stack after suffixer returns buf_start points to invalid memory
 *   Replace the stack use with a heap allocation so it stays after the suffixer call
 */
char *
suffixer(char *a, char *b)
{
  FUNC_START();

  char *buf = malloc(strlen(a) + strlen(b) + 1);
  if (!buf) return 0;
  strcpy(buf, a);
  strcpy(buf + strlen(a), b);
  return buf;            
}

/**
 * This is an excerpt of Elon Musk's Full Self Driving code. Unfortunately, it
 * keeps telling people to take the wrong turn. Figure out how to fix it, and
 * explain what's going on so Elon can get back to work on leaving Earth for
 * good.
 *
 * (1) Fix the problem.
 * (2) Explain what's wrong with this code:
 *
 *   (answer): We need to check the strcmp==0, char street3 should be 9
 *   because it has the null terminator as well after the 8 characters.
 *   Without the null terminator it causes a an overflow and undefined behavior.
 *   12 bytes are being copied into street4, so space allocated should be 12+1(plus \0)
 *   so any allocation above 13 is going to be valid. Memcpy should add 1 for the \0.
 */
void
driver(void)
{
  FUNC_START();

  char street1[8] = { "fulton" };
  char street2[8] = { "gomery" };
  char street3[9] = { "piedmont" };
  char street4[16] = { "baker" };
  char street5[8] = { "haight" };

  if (strcmp(street1, street2)) {
    char *new_name = "saint agnew ";
    memcpy(street4, new_name, strlen(new_name) + 1);
  }

  printf("Welcome to TeslaOS 0.1!\n");
  printf("Calculating route...\n");
  printf("Turn left at the intersection of %s and %s.\n", street5, street3);
}

/**
 * This function tokenizes a string by space, sort of like a basic strtok or
 * strsep. It has two subtle memory bugs for you to find.
 *
 * (1) Fix the problem.
 * (2) Explain what's wrong with this code:
 *
 *   (answer): malloc(strlen(str)) doesn’t leave room for the terminating '\0'.
 *   Increment line as you tokenize, then call free(line). 
 *   free must be called on the original pointer returned by malloc, not an incremented one.
 *   After line = c + 1, line no longer equals the pointer returned by malloc. This is why we should
 *   a pointer pointing to line which we free to free the memory allocated in malloc.
 */
void
tokenizer(void)
{
  FUNC_START();

  char *str = "Hope was a letter I never could send";
  char *line = malloc(strlen(str) + 1);
  char *original = line;
  char *c = line;

  strcpy(line, str);

  while (*c != '\0') {

    for ( ; *c != ' ' && *c != '\0'; c++) {
      // find the next space (or end of string)
    }

    if(*c == ' '){
        *c = '\0';
        printf("%s\n", line);

        line = c + 1;
        c = line;
    } else { 
        printf("%s\n", line);
        break;
    }
  }

  free(original);
}

/**
* This function should print one thing you like about C, and one thing you
* dislike about it. Assuming you don't mess up, there will be no bugs to find
* here!
*/
void
finisher(void)
{
  FUNC_START();

  
  printf("I like that it you can build really cool projects with it.\n");
  printf("I don't like how quickly the programs break!\n");
}

int
main(void)
{
  printf("Starting up!");


  angular();

  greeter();

  sizer();

  displayer();

  int nums[] = { 1, 2, 4, 8, 16, 32, 64, 128, 256, 512 };
  adder(nums, sizeof(nums)/sizeof(nums[0]));

  char *result = suffixer("kayak", "ing");
  printf("Suffixed: %s\n", result);

  driver();

  tokenizer();

  finisher();

  return 0;
}
