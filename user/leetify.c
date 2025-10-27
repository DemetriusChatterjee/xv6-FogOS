#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fcntl.h"

int main(int argc, char *argv[]) {
    // Check command line arguments
    if (argc < 2) {
        fprintf(2, "Usage: leetify input.txt [output.txt]\n");
        exit(1);
    }
    
    char *input_file = argv[1];
    char *output_file = (argc == 3) ? argv[2] : 0;
    
    // Create three pipes for connecting 4 processes
    // pipe1: cat -> tolower
    // pipe2: tolower -> fnr1
    // pipe3: fnr1 -> fnr2
    int pipe1[2], pipe2[2], pipe3[2];
    
    if (pipe(pipe1) < 0) {
        fprintf(2, "pipe1 failed\n");
        exit(1);
    }
    if (pipe(pipe2) < 0) {
        fprintf(2, "pipe2 failed\n");
        exit(1);
    }
    if (pipe(pipe3) < 0) {
        fprintf(2, "pipe3 failed\n");
        exit(1);
    }
    
    // ===== Process 1: cat input.txt =====
    if (fork() == 0) {
        // Child process for cat
        
        // Close read end of pipe1 (we only write)
        close(pipe1[0]);
        
        // Redirect stdout (fd 1) to pipe1 write end
        close(1);
        dup(pipe1[1]);
        close(pipe1[1]);
        
        // Close all other pipes (not used by cat)
        close(pipe2[0]);
        close(pipe2[1]);
        close(pipe3[0]);
        close(pipe3[1]);
        
        // Execute cat with input file
        char *cat_argv[] = { "cat", input_file, 0 };
        exec("cat", cat_argv);
        
        // If exec fails
        fprintf(2, "exec cat failed\n");
        exit(1);
    }
    
    // ===== Process 2: tolower =====
    if (fork() == 0) {
        // Child process for tolower
        
        // Close write end of pipe1 (we only read)
        close(pipe1[1]);
        
        // Redirect stdin (fd 0) from pipe1 read end
        close(0);
        dup(pipe1[0]);
        close(pipe1[0]);
        
        // Close read end of pipe2 (we only write)
        close(pipe2[0]);
        
        // Redirect stdout (fd 1) to pipe2 write end
        close(1);
        dup(pipe2[1]);
        close(pipe2[1]);
        
        // Close pipe3 (not used)
        close(pipe3[0]);
        close(pipe3[1]);
        
        // Execute tolower
        char *tolower_argv[] = { "tolower", 0 };
        exec("tolower", tolower_argv);
        
        // If exec fails
        fprintf(2, "exec tolower failed\n");
        exit(1);
    }
    
    // ===== Process 3: fnr (first substitution) =====
    if (fork() == 0) {
        // Child process for first fnr
        
        // Close pipe1 entirely (not used)
        close(pipe1[0]);
        close(pipe1[1]);
        
        // Close write end of pipe2 (we only read)
        close(pipe2[1]);
        
        // Redirect stdin (fd 0) from pipe2 read end
        close(0);
        dup(pipe2[0]);
        close(pipe2[0]);
        
        // Close read end of pipe3 (we only write)
        close(pipe3[0]);
        
        // Redirect stdout (fd 1) to pipe3 write end
        close(1);
        dup(pipe3[1]);
        close(pipe3[1]);
        
        // Execute fnr with first set of substitutions
        // Substitutions: the->teh, a->4, e->3, i->!
        char *fnr_argv[] = { "fnr", "the", "teh", "a", "4", "e", "3", "i", "!", 0 };
        exec("fnr", fnr_argv);
        
        // If exec fails
        fprintf(2, "exec fnr failed\n");
        exit(1);
    }
    
    // ===== Process 4: fnr (second substitution) =====
    if (fork() == 0) {
        // Child process for second fnr
        
        // Close pipe1 and pipe2 entirely (not used)
        close(pipe1[0]);
        close(pipe1[1]);
        close(pipe2[0]);
        close(pipe2[1]);
        
        // Close write end of pipe3 (we only read)
        close(pipe3[1]);
        
        // Redirect stdin (fd 0) from pipe3 read end
        close(0);
        dup(pipe3[0]);
        close(pipe3[0]);
        
        // Handle output redirection if output file is specified
        if (output_file != 0) {
            // Open output file for writing
            int fd = open(output_file, O_WRONLY | O_CREATE | O_TRUNC);
            if (fd < 0) {
                fprintf(2, "leetify: cannot open %s\n", output_file);
                exit(1);
            }
            
            // Redirect stdout (fd 1) to output file
            close(1);
            dup(fd);
            close(fd);
        }
        // If no output file, stdout remains as terminal (default)
        
        // Execute fnr with second set of substitutions
        // Substitutions: l->1, o->0, s->5
        char *fnr_argv[] = { "fnr", "l", "1", "o", "0", "s", "5", 0 };
        exec("fnr", fnr_argv);
        
        // If exec fails
        fprintf(2, "exec fnr failed\n");
        exit(1);
    }
    
    // ===== Parent Process =====
    // Close all pipe file descriptors in parent
    // This is CRITICAL - if parent doesn't close pipes,
    // the reading processes will hang waiting for EOF
    close(pipe1[0]);
    close(pipe1[1]);
    close(pipe2[0]);
    close(pipe2[1]);
    close(pipe3[0]);
    close(pipe3[1]);
    
    // Wait for all 4 child processes to finish
    for (int i = 0; i < 4; i++) {
        wait(0);
    }
    
    exit(0);
}
