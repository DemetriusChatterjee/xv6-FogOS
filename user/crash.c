#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "user/user.h"
#include "kernel/fs.h" 

#define MAX_LINE 1024
#define MAX_ARGS 128
#define MAX_HISTORY 100
#define MAX_PIPES 16
#define MAX_PATH 128


// History entry
struct history_entry {
    char cmd[MAX_LINE];
    int cmd_num;
    int duration_ms;  // execution time
};

// Global state
struct {
    struct history_entry history[MAX_HISTORY];
    int history_count;
    int cmd_counter;
    int last_exit_status;
    char cwd[MAX_PATH];
    int interactive;  // 1 if reading from terminal, 0 if script
} shell;

// Command structure
struct command {
    char *argv[MAX_ARGS];
    int argc;
    char *input_file;
    char *output_file;
    int append;  // 1 for >>, 0 for >
    int background;
};

// Forward declarations
void run_shell(int fd);
void execute_line(char *line);
int parse_line(char *line, struct command *cmds, int *num_cmds);
void execute_pipeline(struct command *cmds, int num_cmds);
void execute_command(struct command *cmd);
int builtin_command(struct command *cmd);
void print_prompt(void);
void add_to_history(char *cmd, uint64 duration);
char* get_history_entry(int n);
int find_history_prefix(char *prefix);
void handle_history_execution(char *line, char *expanded);
void trim(char *str);
int my_execvp(char *file, char **argv);

// Note: strchr and strrchr are already provided by xv6 in user/user.h

// Use the Goldfish RTC system call for wall clock time
uint64 get_time_ms(void) {
    return gettime();  // System call to read Goldfish RTC in milliseconds
}

void
trim(char *str)
{
    int len = strlen(str);
    
    // Trim trailing whitespace
    while(len > 0 && (str[len-1] == ' ' || str[len-1] == '\t' || 
                      str[len-1] == '\n' || str[len-1] == '\r')) {
        str[--len] = 0;
    }
    
    // Trim leading whitespace
    char *start = str;
    while(*start && (*start == ' ' || *start == '\t')) {
        start++;
    }
    
    if(start != str) {
        memmove(str, start, strlen(start) + 1);
    }
}

// Get current working directory
void
update_cwd(void)
{
    if(getcwd(shell.cwd, MAX_PATH) < 0) {
        strcpy(shell.cwd, "/");
    }
}

void
print_prompt(void)
{
    if(!shell.interactive)
        return;
    
    printf("[%d]-[%d]-[%s]$ ", shell.last_exit_status, 
           shell.cmd_counter, shell.cwd);
}

// Add command to history
void
add_to_history(char *cmd, uint64 duration)
{
    int idx = shell.history_count % MAX_HISTORY;
    
    strcpy(shell.history[idx].cmd, cmd);
    shell.history[idx].cmd_num = shell.cmd_counter;
    shell.history[idx].duration_ms = duration;
    
    shell.history_count++;
}

// Get history entry by command number
char*
get_history_entry(int cmd_num)
{
    int start = shell.history_count >= MAX_HISTORY ? 
                shell.history_count - MAX_HISTORY : 0;
    
    for(int i = 0; i < MAX_HISTORY && i < shell.history_count; i++) {
        int idx = (start + i) % MAX_HISTORY;
        if(shell.history[idx].cmd_num == cmd_num) {
            return shell.history[idx].cmd;
        }
    }
    return 0;
}

// Find last command starting with prefix
int
find_history_prefix(char *prefix)
{
    int start = shell.history_count >= MAX_HISTORY ? 
                shell.history_count - MAX_HISTORY : 0;
    
    // Search backwards
    for(int i = shell.history_count - 1; i >= start; i--) {
        int idx = i % MAX_HISTORY;
        int plen = strlen(prefix);
        // Check if command starts with prefix
        int match = 1;
        for(int j = 0; j < plen; j++) {
            if(shell.history[idx].cmd[j] != prefix[j]) {
                match = 0;
                break;
            }
        }
        if(match) {
            return shell.history[idx].cmd_num;
        }
    }
    return -1;
}

// Handle history execution (!!, !n, !prefix)
void
handle_history_execution(char *line, char *expanded)
{
    if(line[0] != '!') {
        strcpy(expanded, line);
        return;
    }
    
    if(line[1] == '!') {
        // !! - last command
        if(shell.history_count == 0) {
            printf("crash: !!: no previous command\n");
            expanded[0] = 0;
            return;
        }
        int idx = (shell.history_count - 1) % MAX_HISTORY;
        strcpy(expanded, shell.history[idx].cmd);
        if(shell.interactive)
            printf("%s\n", expanded);
        return;
    }
    
    if(line[1] >= '0' && line[1] <= '9') {
        // !n - command number
        int num = atoi(line + 1);
        char *cmd = get_history_entry(num);
        if(cmd == 0) {
            printf("crash: !%d: event not found\n", num);
            expanded[0] = 0;
            return;
        }
        strcpy(expanded, cmd);
        if(shell.interactive)
            printf("%s\n", expanded);
        return;
    }
    
    // !prefix - last command starting with prefix
    int cmd_num = find_history_prefix(line + 1);
    if(cmd_num < 0) {
        printf("crash: !%s: event not found\n", line + 1);
        expanded[0] = 0;
        return;
    }
    
    char *cmd = get_history_entry(cmd_num);
    strcpy(expanded, cmd);
    if(shell.interactive)
        printf("%s\n", expanded);
}

// Built-in command: cd
int
builtin_cd(char **argv)
{
    if(argv[1] == 0) {
        printf("cd: missing argument\n");
        return 1;
    }
    
    if(chdir(argv[1]) < 0) {
        printf("chdir: no such file or directory: %s\n", argv[1]);
        return 1;
    }
    
    update_cwd();
    return 0;
}

// Built-in command: history
int
builtin_history(char **argv)
{
    int show_time = 0;
    if(argv[1] && strcmp(argv[1], "-t") == 0) {
        show_time = 1;
    }
    
    // Build the command string
    char hist_cmd[MAX_LINE];
    if(show_time) {
        strcpy(hist_cmd, "history -t");
    } else {
        strcpy(hist_cmd, "history");
    }
    
    uint64 start_time = get_time_ms();

    // Display all EXISTING history entries FIRST (before adding new one)
    int start = shell.history_count >= MAX_HISTORY ? shell.history_count - MAX_HISTORY : 0;
    int count = shell.history_count < MAX_HISTORY ? shell.history_count : MAX_HISTORY;
    for(int i = 0; i < count; i++) {
        int idx2 = (start + i) % MAX_HISTORY;
        if(show_time) {
            int ms = shell.history[idx2].duration_ms;
            printf("[%d|%dms] %s\n", shell.history[idx2].cmd_num, ms, shell.history[idx2].cmd);
        } else {
            printf("%d %s\n", shell.history[idx2].cmd_num, shell.history[idx2].cmd);
        }
    }

    // Calculate duration now
    uint64 end_time = get_time_ms();
    int duration = end_time - start_time;

    // NOW add this history command to history (after displaying old ones)
    int idx = shell.history_count % MAX_HISTORY;
    strcpy(shell.history[idx].cmd, hist_cmd);
    shell.history[idx].cmd_num = shell.cmd_counter;
    shell.history[idx].duration_ms = duration;
    shell.history_count++;

    // Now display the current history command with actual timing
    if(show_time) {
        printf("[%d|%dms] %s\n", shell.cmd_counter, duration, hist_cmd);
    } else {
        printf("%d %s\n", shell.cmd_counter, hist_cmd);
    }
    
    return 1;  // Return 1 to signal we handled our own history addition
}

// Check if command is built-in and execute it
int
builtin_command(struct command *cmd)
{
    if(cmd->argc == 0)
        return 0;
    
    char *name = cmd->argv[0];
    
    if(strcmp(name, "exit") == 0) {
        printf("\n=== MEMORY LEAK CHECK ===\n");
        if (malloc_leaks()) {
            printf("WARNING: Memory leaks detected!\n");
            malloc_print();
        } else {
            printf("SUCCESS: No memory leaks detected.\n");
        }
        exit(0);
    }
    
    if(strcmp(name, "cd") == 0) {
        return builtin_cd(cmd->argv);
    }
    
    if(strcmp(name, "history") == 0) {
        return builtin_history(cmd->argv);
    }

    if(strcmp(name, "clear") == 0) {
        printf("\033[2J\033[H");  // ANSI escape codes
        return 0;
    }
    
    return -1;  // Not a built-in
}

// execvp: search for executable in path
int
my_execvp(char *file, char **argv)
{
    // If it contains a /, it's a path - execute directly
    if(strchr(file, '/') != 0) {
        exec(file, argv);
        return -1;
    }
    
    // Try /file first (root directory)
    char path[MAX_PATH];
    path[0] = '/';
    strcpy(path + 1, file);
    exec(path, argv);
    
    // If that failed, try ./file (current directory)
    path[0] = '.';
    path[1] = '/';
    strcpy(path + 2, file);
    exec(path, argv);
    
    return -1;
}

// Execute a single command
void
execute_command(struct command *cmd)
{
    if(cmd->argc == 0)
        return;
    
    // Handle input redirection
    if(cmd->input_file) {
        int fd = open(cmd->input_file, O_RDONLY);
        if(fd < 0) {
            printf("crash: cannot open %s\n", cmd->input_file);
            exit(1);
        }
        close(0);
        dup(fd);
        close(fd);
    }
    
    // Handle output redirection
    if(cmd->output_file) {
        int flags = O_CREATE | O_WRONLY;
        if(cmd->append)
            flags |= O_APPEND;
        else
            flags |= O_TRUNC;
        
        int fd = open(cmd->output_file, flags);
        if(fd < 0) {
            printf("crash: cannot create %s\n", cmd->output_file);
            exit(1);
        }
        close(1);
        dup(fd);
        close(fd);
    }
    
    // Execute
    my_execvp(cmd->argv[0], cmd->argv);
    printf("exec %s failed\n", cmd->argv[0]);
    exit(1);
}

// Execute a pipeline of commands
void
execute_pipeline(struct command *cmds, int num_cmds)
{
    if(num_cmds == 0)
        return;
    
    // Check for built-in command (only works for single commands, not in pipes)
    if(num_cmds == 1 && !cmds[0].background) {
        int ret = builtin_command(&cmds[0]);
        if(ret >= 0) {
            shell.last_exit_status = ret;
            return;
        }
    }
    
    int pipes[MAX_PIPES][2];
    int pids[MAX_PIPES];
    
    // Create all pipes
    for(int i = 0; i < num_cmds - 1; i++) {
        if(pipe(pipes[i]) < 0) {
            printf("pipe failed\n");
            return;
        }
    }
    
    // Fork and execute each command
    for(int i = 0; i < num_cmds; i++) {
        pids[i] = fork();
        
        if(pids[i] < 0) {
            printf("fork failed\n");
            return;
        }
        
        if(pids[i] == 0) {
            // Child process
            
            // *** NEW: For background processes, fork again (double-fork technique) ***
            // This makes the grandchild an orphan, adopted by init, which prevents zombies
            if(cmds[0].background) {
                int pid2 = fork();
                if(pid2 < 0) {
                    printf("second fork failed\n");
                    exit(1);
                }
                if(pid2 > 0) {
                    // First child exits immediately
                    exit(0);
                }
                // Grandchild continues execution below
            }
            
            // If not first command, redirect stdin from previous pipe
            if(i > 0) {
                close(0);
                dup(pipes[i-1][0]);
            }
            
            // If not last command, redirect stdout to next pipe
            if(i < num_cmds - 1) {
                close(1);
                dup(pipes[i][1]);
            }
            
            // Close all pipe fds
            for(int j = 0; j < num_cmds - 1; j++) {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }
            
            execute_command(&cmds[i]);
            exit(1);  // Should not reach here
        }
    }
    
    // Parent closes all pipes
    for(int i = 0; i < num_cmds - 1; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }
    
    // *** UPDATED: Wait for all children ***
    if(!cmds[0].background) {
        // Foreground: wait normally and track exit status
        int last_status = 0;
        for(int i = 0; i < num_cmds; i++) {
            int status;
            int pid = wait(&status);
            
            // Save status only if this is the last command's PID
            if(pid == pids[num_cmds - 1]) {
                last_status = status;
            }
        }
        shell.last_exit_status = last_status;
    } else {
        // *** NEW: Background - wait for immediate children to prevent zombies ***
        // (they exit immediately after double-fork, grandchildren run in background)
        for(int i = 0; i < num_cmds; i++) {
            wait(0);
        }
        printf("[Background job started]\n");
        shell.last_exit_status = 0;
    }
}

// Parse a single command (split by spaces, handle quotes)
int
parse_command(char *line, struct command *cmd)
{
    cmd->argc = 0;
    cmd->input_file = 0;
    cmd->output_file = 0;
    cmd->append = 0;
    cmd->background = 0;
    
    char *p = line;
    
    while(*p && cmd->argc < MAX_ARGS - 1) {
        // Skip whitespace
        while(*p == ' ' || *p == '\t')
            p++;
        
        if(*p == 0)
            break;
        
        // Check for special characters
        if(*p == '>') {
            p++;
            if(*p == '>') {
                cmd->append = 1;
                p++;
            }
            while(*p == ' ' || *p == '\t')
                p++;
            cmd->output_file = p;
            while(*p && *p != ' ' && *p != '\t' && *p != '|')
                p++;
            if(*p) *p++ = 0;
            continue;
        }
        
        if(*p == '<') {
            p++;
            while(*p == ' ' || *p == '\t')
                p++;
            cmd->input_file = p;
            while(*p && *p != ' ' && *p != '\t' && *p != '|')
                p++;
            if(*p) *p++ = 0;
            continue;
        }
        
        if(*p == '&') {
            cmd->background = 1;
            p++;
            continue;
        }
        
        // Handle quoted strings
        if(*p == '"' || *p == '\'') {
            char quote = *p;
            p++;  // Skip opening quote
            cmd->argv[cmd->argc++] = p;
            
            // Find closing quote
            while(*p && *p != quote)
                p++;
            
            if(*p == quote) {
                *p++ = 0;  // Replace closing quote with null
            }
            continue;
        }
        
        // Regular argument
        cmd->argv[cmd->argc++] = p;
        while(*p && *p != ' ' && *p != '\t' && *p != '|' && 
              *p != '>' && *p != '<' && *p != '&' && *p != '"' && *p != '\'')
            p++;
        
        if(*p) {
            if(*p != '|')
                *p++ = 0;
            else
                break;
        }
    }
    
    cmd->argv[cmd->argc] = 0;
    return cmd->argc;
}

// Parse line into commands (split by pipes)
int
parse_line(char *line, struct command *cmds, int *num_cmds)
{
    *num_cmds = 0;
    char *p = line;
    char *cmd_start = line;
    
    while(*p) {
        if(*p == '|') {
            *p = 0;
            parse_command(cmd_start, &cmds[*num_cmds]);
            (*num_cmds)++;
            cmd_start = p + 1;
        }
        p++;
    }
    
    // Parse last command
    parse_command(cmd_start, &cmds[*num_cmds]);
    if(cmds[*num_cmds].argc > 0)
        (*num_cmds)++;
    
    return *num_cmds;
}

// Execute a line of input
void
execute_line(char *line)
{
    trim(line);
    
    // Empty line
    if(line[0] == 0)
        return;
    
    // Save a copy of the ORIGINAL command (with comments)
    char cmd_copy[MAX_LINE];
    strcpy(cmd_copy, line);
    int is_history_expansion = (line[0] == '!');
    
    // Strip inline comments
    char *comment = strchr(line, '#');
    if(comment) {
        *comment = 0;
        trim(line);
    }
    
    if(line[0] == 0)
        return;
    
    // START TIMING HERE
    uint64 start_time = get_time_ms();
    
    // History expansion
    char expanded[MAX_LINE];
    handle_history_execution(line, expanded);
    if(expanded[0] == 0) {
        return;  // Don't add failed history expansions
    }
    
    // Parse and execute
    struct command cmds[MAX_PIPES];
    int num_cmds;
    parse_line(expanded, cmds, &num_cmds);
    int skip_history = 0;  // Flag for commands that handle their own history
    
    if(num_cmds > 0) {
        // Check if builtin returned 1 (meaning it handled history itself)
        if(num_cmds == 1 && !cmds[0].background) {
            int ret = builtin_command(&cmds[0]);
            if(ret == 1) {
                skip_history = 1;  // Builtin handled its own history
                shell.last_exit_status = 0;
            } else if(ret >= 0) {
                shell.last_exit_status = ret;
            } else {
                // Not a builtin, execute normally
                execute_pipeline(cmds, num_cmds);
            }
        } else {
            execute_pipeline(cmds, num_cmds);
        }
    }
    
    // END TIMING HERE
    uint64 end_time = get_time_ms();
    uint64 duration = end_time - start_time;
    
    // For history expansion (!13, !!, !ls), store the expanded command
    // For regular commands, store the original (with comments)
    // Skip if builtin already handled its own history
    if(!skip_history) {
        if(is_history_expansion) {
            add_to_history(expanded, duration);
        } else {
            add_to_history(cmd_copy, duration);
        }
    }
    shell.cmd_counter++;
}

void
run_shell(int fd)
{
    char line[MAX_LINE];
    int n;
    
    while(1) {
        print_prompt();
        
        // Read line
        n = 0;
        while(n < MAX_LINE - 1) {
            int r = read(fd, line + n, 1);
            if(r <= 0) {
                if(n > 0) {
                    line[n] = 0;
                    execute_line(line);
                }
                return;
            }
            
            if(line[n] == '\n') {
                line[n] = 0;
                break;
            }
            n++;
        }
        line[n] = 0;
        
        execute_line(line);
    }
}

int
main(int argc, char *argv[])
{
    // Initialize shell
    shell.history_count = 0;
    shell.cmd_counter = 1;
    shell.last_exit_status = 0;
    shell.interactive = 1;
    update_cwd();
    
    int fd = 0;  // stdin by default
    
    // Check if script file provided
    if(argc > 1) {
        fd = open(argv[1], O_RDONLY);
        if(fd < 0) {
            printf("crash: cannot open %s\n", argv[1]);
            exit(1);
        }
        shell.interactive = 0;
    }
    
    run_shell(fd);
    
    if(fd != 0)
        close(fd);
    exit(0);
}

