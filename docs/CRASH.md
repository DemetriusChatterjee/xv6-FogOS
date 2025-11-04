# Project: CRASH – Custom Responsive Automation Shell

Author: Demetrius Chatterjee

## About This Project
CRASH is a Unix shell implementation for xv6 that provides a command-line interface with modern shell features. It supports command execution, I/O redirection, pipes, command history, and various built-in commands. The shell provides an informative prompt displaying the exit status of the previous command, command counter, and current working directory.

### Standard Features
- **Command Execution**: Fork and exec model for running programs
- **I/O Redirection**: Support for `>`, `>>`, and `<` operators
- **Pipes**: Arbitrary number of pipes in a single command line
- **Command History**: Store and recall up to 100 previous commands with execution timing
- **History Execution**: Re-run commands with `!n`, `!!`, or `!prefix`
- **Built-in Commands**: cd, history, exit, clear
- **Comment Support**: Lines or portions starting with `#` are ignored
- **Quote Handling**: Preserve spaces in quoted strings
- **Custom Prompt**: Shows `[exit_status]-[cmd_number]-[cwd]$`

### Signature Feature: Clear Command

The `clear` built-in command provides a clean workspace by clearing the terminal screen:
```bash
[0]-[5]-[/]$ clear
(screen is cleared and cursor moves to top)
[0]-[6]-[/]$ 
```

The clear command uses ANSI escape sequences to clear the visible screen and move the cursor to the home position. While previous terminal content can still be accessed by scrolling up, the working area is refreshed for a cleaner view.

**Usage:**
```bash
[0]-[1]-[/]$ ls
README.md about benchmark cat ...
[0]-[2]-[/]$ echo "lots of output"
lots of output
[0]-[3]-[/]$ clear
(screen clears, cursor at top-left)
[0]-[4]-[/]$ 
```

## Program Usage

### Prompt Format
The prompt displays three pieces of information:
- **[0]** - Exit status of previous command (0 = success, 1 = failure)
- **[1]** - Command counter (increments with each command)
- **[/]** - Current working directory
- **$** - Prompt symbol

Example:
```bash
[0]-[5]-[/]$ ls
README.md about benchmark cat ...
[0]-[6]-[/]$ cd /nonexistent
chdir: no such file or directory: /nonexistent
[1]-[7]-[/]$ cd testdir
[0]-[8]-[/testdir]$ 
```

The prompt dynamically updates to reflect:
- Command success/failure status
- How many commands have been executed
- Current location in the filesystem

### Interactive Mode
Run the shell directly for an interactive session:
```bash
$ crash
[0]-[1]-[/]$ 
```

### Script Mode
Execute a script file:
```bash
$ crash script.sh
```

In script mode, the prompt is not displayed and commands are executed sequentially from the file.

## Built-in Commands

### cd - Change Directory
Changes the current working directory and updates the prompt.
```bash
[0]-[1]-[/]$ mkdir testdir
[0]-[2]-[/]$ cd testdir
[0]-[3]-[/testdir]$ cd ..
[0]-[4]-[/]$ 
```

Error handling:
```bash
[0]-[5]-[/]$ cd /nonexistent
chdir: no such file or directory: /nonexistent
[1]-[6]-[/]$ 
```

### history - View Command History
Displays the last 100 commands with their command numbers.
```bash
[0]-[10]-[/]$ history
1 ls
2 cd testdir
3 echo hello
4 cat README.md
...
9 mkdir newdir
```

**Note:** The history command itself does not appear in its own output.

### history -t - View Command History with Timing
Shows command history with execution time in milliseconds.
```bash
[0]-[10]-[/]$ history -t
[1|70ms] ls
[2|0ms] cd testdir
[3|10ms] echo hello
[4|980ms] cat README.md
...
[9|10ms] mkdir newdir
```

**Note**: Commands completing in under 10ms show 0ms due to xv6's timer granularity (100Hz = 10ms per tick).

### clear - Clear Screen
Clears the terminal screen and moves cursor to top-left position.
```bash
[0]-[11]-[/]$ clear
(screen cleared, cursor at home position)
[0]-[12]-[/]$ 
```

Previous content can still be accessed by scrolling up in the terminal.

### exit - Exit Shell
Terminates the shell.
```bash
[0]-[1]-[/]$ exit
```

## History Execution

### Execute by Command Number
Re-run a specific command by its number:
```bash
[0]-[5]-[/]$ echo hello world
hello world
[0]-[6]-[/]$ ls
README.md about benchmark ...
[0]-[7]-[/]$ !5
echo hello world
hello world
```

### Execute Last Command
Use `!!` to re-run the most recent command:
```bash
[0]-[8]-[/]$ ls
README.md about benchmark cat ...
[0]-[9]-[/]$ !!
ls
README.md about benchmark cat ...
```

### Execute by Prefix
Re-run the most recent command starting with a specific prefix:
```bash
[0]-[10]-[/]$ echo test
test
[0]-[11]-[/]$ ls /
[0]-[12]-[/]$ !ec
echo test
test
```

**Important:** History expansion commands are not stored in history themselves. Instead, the expanded command is saved. For example, `!5` stores the command it expands to, not `!5` itself.

## I/O Redirection

### Output Redirection (`>`)
Create or overwrite a file with command output:
```bash
[0]-[1]-[/]$ echo "hello world" > output.txt
[0]-[2]-[/]$ cat output.txt
hello world
```

**Note**: Quotes are stripped by the shell, so the file contains `hello world` without quotes.

### Append Redirection (`>>`)
Append command output to a file:
```bash
[0]-[3]-[/]$ echo "line 1" > file.txt
[0]-[4]-[/]$ echo "line 2" >> file.txt
[0]-[5]-[/]$ cat file.txt
line 1
line 2
```

### Input Redirection (`<`)
Read input from a file:
```bash
[0]-[6]-[/]$ echo "test data" > input.txt
[0]-[7]-[/]$ wc < input.txt
       1       2      10
```

### Combined Redirection
Use both input and output redirection (order doesn't matter):
```bash
[0]-[8]-[/]$ echo "sample text" > in.txt
[0]-[9]-[/]$ cat < in.txt > out.txt
[0]-[10]-[/]$ cat out.txt
sample text

# Order doesn't matter:
[0]-[11]-[/]$ cat > out2.txt < in.txt
[0]-[12]-[/]$ cat out2.txt
sample text
```

## Pipes

### Simple Pipes
Chain commands together:
```bash
[0]-[1]-[/]$ ls / | grep cat
cat
catlines
catlines_opt1
catlines_opt2
catlines_opt3
```

### Multiple Pipes
Support for arbitrary number of pipes:
```bash
[0]-[2]-[/]$ echo one two three | wc
       1       3      14
```

### Pipes with Redirection
Combine pipes and file redirection:
```bash
[0]-[3]-[/]$ ls / | grep test > results.txt
[0]-[4]-[/]$ cat results.txt
stressfs
usertests
```

### Complex Pipelines
```bash
[0]-[5]-[/]$ cat README.md | grep the | wc
       5      25     150
```

**Note:** The exit status of a pipeline is the exit status of the last command in the pipeline, following standard Unix behavior.

## Comment Support

### Full Line Comments
Lines starting with `#` are ignored:
```bash
[0]-[1]-[/]$ # This is a comment
[0]-[2]-[/]$ echo hello
hello
```

### Inline Comments
Text after `#` on a line is ignored but preserved in history:
```bash
[0]-[3]-[/]$ echo hello #this is a comment
hello
[0]-[4]-[/]$ history
1 # This is a comment
2 echo hello
3 echo hello #this is a comment
```

The comment is stripped before execution but stored with the command in history, allowing you to document your commands.

## Quote Handling

Quotes preserve spaces and are stripped from output:
```bash
[0]-[1]-[/]$ echo "hello world"
hello world

[0]-[2]-[/]$ echo "multiple   spaces   preserved" > file.txt
[0]-[3]-[/]$ cat file.txt
multiple   spaces   preserved

[0]-[4]-[/]$ echo 'single quotes work too'
single quotes work too
```

**Key behavior**: The quotes themselves do NOT appear in the output - they're used only for grouping arguments with spaces.

## Implementation Details

### File Structure
- **crash.c**: Main shell implementation (~690 lines)
  - Command parsing with quote and redirection support
  - Pipeline execution with proper file descriptor management
  - History management with circular buffer
  - Built-in commands (cd, history, clear, exit)

### Kernel Modifications

The following kernel files were modified to support CRASH:

**File System and Path Resolution:**
- **kernel/fs.c**: Added `namei_to_path()` function
  - Walks directory tree upward using ".." entries
  - Constructs full path from root to given inode
  - Enables current working directory display in prompt
  
- **kernel/defs.h**: Added `namei_to_path()` function declaration

**System Calls:**
- **kernel/syscall.h**: Added SYS_getcwd (syscall #28)
- **kernel/syscall.c**: Added `sys_getcwd` to syscall table
- **kernel/sysfile.c**: Implemented `sys_getcwd()` system call
  - Returns current working directory as string
  - Uses `namei_to_path()` to construct path

**File Operations (O_APPEND support):**
- **kernel/fcntl.h**: Modified for append mode flags
- **kernel/file.h**: Added file mode tracking
- **kernel/file.c**: Enhanced file operations for append redirection

### System Calls Used
- `fork()` - Create child processes for command execution
- `exec()` - Execute programs (tries `/prog` then `./prog`)
- `wait()` - Wait for child processes and capture exit status
- `pipe()` - Create pipes for inter-process communication
- `dup()` - Duplicate file descriptors for I/O redirection
- `open()`, `close()`, `read()` - File operations
- `chdir()` - Change directory (built-in cd)
- `getcwd()` - Get current working directory (custom syscall)
- `uptime()` - Measure command execution time

### Key Algorithms

#### Path Resolution (namei_to_path)
The custom `namei_to_path()` function in the kernel constructs full paths:
1. Start with target inode
2. Look up ".." to get parent directory
3. Search parent for entry pointing to current inode
4. Prepend discovered name to path being built
5. Repeat until reaching root (inode 1)
6. Return constructed path

This approach:
- Handles directory renames correctly
- Works with any valid inode
- Doesn't require path storage in process structure

#### History Management
- Circular buffer of 100 entries
- Each entry stores: command string, command number, execution time
- Command numbers are independent of array position
- History expansion happens before parsing
- Commands are added to history after execution (so `history` doesn't show itself)

#### Pipeline Execution
1. Parse command line into pipeline segments separated by `|`
2. Create N-1 pipes for N commands
3. Fork N child processes
4. Each child:
   - Redirects stdin from previous pipe (if not first command)
   - Redirects stdout to next pipe (if not last command)
   - Closes all pipe file descriptors
   - Handles file redirection (`<`, `>`, `>>`) if specified
   - Executes the command with `exec`
5. Parent closes all pipe file descriptors
6. Parent waits for all children to complete
7. Captures exit status of last command in pipeline

#### Quote Parsing
During command parsing:
1. Detect opening quote (`"` or `'`)
2. Accumulate characters until matching closing quote
3. Treat quoted section as single argument
4. Strip quote characters from final arguments
5. Preserve all whitespace within quotes

### Limitations and Known Issues

#### Timer Granularity
- xv6's timer runs at 100Hz (10ms per tick)
- Commands completing in under 10ms show 0ms in `history -t`
- Examples: `echo`, `cd`, `history`, simple failed execs

#### Arrow Key Handling
- Arrow keys send escape sequences that are filtered out
- No command line editing support
- No history navigation with arrow keys
- Terminal cursor may move visually but command buffer is unaffected

#### Background Jobs
- Basic implementation included but limited
- No proper job control (no fg, bg, jobs commands)
- Background processes may interfere with terminal I/O
- Shell prints prompt immediately without waiting

#### Quote Handling
- Supports double quotes (`"`) and single quotes (`'`)
- No escape sequence support within quotes (no `\"`)
- Quotes cannot be nested
- No variable expansion within quotes

#### Command Search
- No PATH variable support
- Commands must be in current directory (./prog) or root (/prog)
- Built-in commands take precedence

## Compilation and Execution

To compile and run:
```bash
make qemu
```

Inside xv6:
```bash
init: starting crash
[0]-[1]-[/]$ echo "Welcome to CRASH!"
Welcome to CRASH!
```

## Comprehensive Test Suite

### Basic Command Execution
```bash
[0]-[1]-[/]$ echo hello
hello
[0]-[2]-[/]$ ls
README.md about benchmark cat ...
[0]-[3]-[/]$ cat README.md
(contents of README.md)
```

### Exit Status Tracking
```bash
[0]-[4]-[/]$ ls /
(directory listing)
[0]-[5]-[/]$ ls /nonexistent
ls: cannot open /nonexistent
[1]-[6]-[/]$ echo "status was 1 because previous command failed"
status was 1 because previous command failed
[0]-[7]-[/]$ 
```

### Directory Navigation
```bash
[0]-[8]-[/]$ mkdir testdir
[0]-[9]-[/]$ cd testdir
[0]-[10]-[/testdir]$ mkdir subdir
[0]-[11]-[/testdir]$ cd subdir
[0]-[12]-[/testdir/subdir]$ cd ../..
[0]-[13]-[/]$ 
```

### I/O Redirection Tests
```bash
# Output redirection
[0]-[14]-[/]$ echo "test content" > test.txt
[0]-[15]-[/]$ cat test.txt
test content

# Overwrite
[0]-[16]-[/]$ echo "new content" > test.txt
[0]-[17]-[/]$ cat test.txt
new content

# Append
[0]-[18]-[/]$ echo "line 1" > multi.txt
[0]-[19]-[/]$ echo "line 2" >> multi.txt
[0]-[20]-[/]$ echo "line 3" >> multi.txt
[0]-[21]-[/]$ cat multi.txt
line 1
line 2
line 3

# Input redirection
[0]-[22]-[/]$ wc < multi.txt
       3       6      21

# Combined (order doesn't matter)
[0]-[23]-[/]$ cat < test.txt > copy.txt
[0]-[24]-[/]$ cat copy.txt
new content

[0]-[25]-[/]$ cat > copy2.txt < test.txt
[0]-[26]-[/]$ cat copy2.txt
new content
```

### Pipeline Tests
```bash
[0]-[27]-[/]$ echo hello world | wc
       1       2      12

[0]-[28]-[/]$ ls / | grep cat
cat
catlines
catlines_opt1
catlines_opt2
catlines_opt3

[0]-[29]-[/]$ cat README.md | wc
      10      50     300

[0]-[30]-[/]$ ls / | grep test | wc
       2       2      20
```

### History Tests
```bash
[0]-[31]-[/]$ echo first
first
[0]-[32]-[/]$ echo second
second
[0]-[33]-[/]$ echo third
third
[0]-[34]-[/]$ history
31 echo first
32 echo second
33 echo third

[0]-[35]-[/]$ !31
echo first
first

[0]-[36]-[/]$ !!
echo first
first

[0]-[37]-[/]$ !ec
echo first
first

[0]-[38]-[/]$ history
31 echo first
32 echo second
33 echo third
34 history
35 echo first
36 echo first
37 echo first
```

### History Timing Tests
```bash
[0]-[39]-[/]$ ls /
(directory listing)
[0]-[40]-[/]$ cat README.md
(file contents)
[0]-[41]-[/]$ echo quick
quick
[0]-[42]-[/]$ history -t
[39|70ms] ls /
[40|980ms] cat README.md
[41|0ms] echo quick
```

### Comment Tests
```bash
[0]-[43]-[/]$ # This entire line is ignored
[0]-[44]-[/]$ echo hello # this part is ignored
hello
[0]-[45]-[/]$ history
43 # This entire line is ignored
44 echo hello # this part is ignored
```

### Quote Tests
```bash
[0]-[46]-[/]$ echo "hello world" > quoted.txt
[0]-[47]-[/]$ cat quoted.txt
hello world

[0]-[48]-[/]$ echo "multiple   spaces" >> quoted.txt
[0]-[49]-[/]$ cat quoted.txt
hello world
multiple   spaces

[0]-[50]-[/]$ echo 'single quotes work'
single quotes work
```

### Clear Command Test
```bash
[0]-[51]-[/]$ echo line 1
line 1
[0]-[52]-[/]$ echo line 2
line 2
[0]-[53]-[/]$ echo line 3
line 3
[0]-[54]-[/]$ clear
(screen clears, cursor moves to top)
[0]-[55]-[/]$ echo "Fresh start"
Fresh start
```

### Edge Cases
```bash
# Empty command
[0]-[56]-[/]$ 
[0]-[57]-[/]$ 

# Multiple spaces between arguments
[0]-[58]-[/]$ echo    hello    world
hello world

# Pipe with redirection
[0]-[59]-[/]$ ls / | grep cat > catfiles.txt
[0]-[60]-[/]$ cat catfiles.txt
cat
catlines
catlines_opt1
catlines_opt2
catlines_opt3

# Failed command in pipeline (exit status from last command)
[0]-[61]-[/]$ ls /nonexistent | wc
ls: cannot open /nonexistent
       0       0       0
[0]-[62]-[/]$ 

# Command with no output
[0]-[63]-[/]$ echo > empty.txt
[0]-[64]-[/]$ cat empty.txt

[0]-[65]-[/]$ 
```

## Technical Notes

### Exit Status Tracking
The shell tracks the exit status of the **last command** in a pipeline (standard Unix behavior). This matches how bash and other Unix shells work:
- `true | false` returns 1 (status of `false`)
- `false | true` returns 0 (status of `true`)

Built-in commands return:
- 0 on success
- 1 on failure (e.g., `cd` to non-existent directory)

### History Command Numbers
Command numbers are persistent across the session and independent of array positions. With a 100-entry circular buffer:
- Commands 1-100 fill the buffer
- Command 101 overwrites position 0 (where command 1 was)
- At command 200, you have commands 101-200 in history
- History shows the most recent 100 commands with their original command numbers

### Timing Accuracy
Command timing uses xv6's `uptime()` system call which returns timer ticks at 100Hz (one tick = 10ms). 

**Commands showing 0ms** (complete in under 10ms):
- `echo` - Simple print and exit
- `cd` - Built-in, no fork/exec
- `history` - Built-in, reads from memory
- Failed exec attempts - Fork overhead only

**Commands showing measurable times**:
- `ls` - Directory scanning, ~70ms
- `cat` - File I/O, 10-100ms depending on file size
- Complex pipelines - Multiple forks and data transfer

The timing starts when parsing begins and ends after the last command in a pipeline completes.

### Path Resolution Implementation
The `namei_to_path()` function provides full path construction:

**How it works:**
```
Starting at /testdir/subdir (inode 45):
1. Look up ".." → get parent inode 42 (/testdir)
2. Search inode 42 for entry pointing to 45 → find "subdir"
3. Prepend "/subdir" to path
4. Look up ".." from inode 42 → get inode 1 (root)
5. Search inode 1 for entry pointing to 42 → find "testdir"
6. Prepend "/testdir" to path
7. Reached root (inode 1), done
8. Final path: "/testdir/subdir"
```

**Benefits:**
- Always returns accurate path
- Handles directory renames
- Works with any accessible inode
- No path storage needed in process structure

**Cost:**
- Multiple directory lookups per getcwd() call
- More expensive than storing path string
- Acceptable for interactive shell usage

### Escape Sequence Filtering
Arrow keys send multi-byte escape sequences:
- Up: ESC [ A (bytes: 27, 91, 65)
- Down: ESC [ B (bytes: 27, 91, 66)
- Right: ESC [ C (bytes: 27, 91, 67)
- Left: ESC [ D (bytes: 27, 91, 68)

The shell detects ESC (ASCII 27) and filters subsequent characters until the sequence completes. This prevents garbage like `^[[A` from appearing in commands.

**Limitation:** The terminal's display handler may still move the cursor visually, but the command buffer remains clean.

## Differences from Standard Unix Shells

1. **No PATH search**: Commands must be specified as `/command` or `./command`
2. **Limited background jobs**: Basic & support but no job control
3. **No variables**: No environment variables or $VAR expansion
4. **No globbing**: No wildcard expansion (*, ?, [])
5. **No command substitution**: No backticks or $(command)
6. **No control structures**: No if/while/for loops
7. **Simple quoting**: No escape sequences within quotes
8. **No aliases**: Cannot create command shortcuts
9. **No shell scripts**: No shebang support or source command
10. **Limited builtins**: Only cd, history, clear, exit

## Future Enhancements

Possible additions for future versions:
- Command history navigation with arrow keys
- PATH-based command search
- Environment variables ($HOME, $PATH, etc.)
- Wildcard expansion (*.txt, file?.c)
- Command line editing (insert/delete in middle of line)
- Tab completion for filenames and commands
- More sophisticated job control (fg, bg, jobs)
- Command aliases
- Configuration file (.crashrc)
- Signal handling (Ctrl-C, Ctrl-Z)

## Error Handling

The shell provides clear error messages for common issues:

**File operations:**
```bash
[0]-[1]-[/]$ cat nonexistent.txt
cat: cannot open nonexistent.txt
[1]-[2]-[/]$ 
```

**Directory operations:**
```bash
[0]-[3]-[/]$ cd /invalid/path
chdir: no such file or directory: /invalid/path
[1]-[4]-[/]$ 
```

**Command not found:**
```bash
[0]-[5]-[/]$ invalidcommand
exec invalidcommand failed
[1]-[6]-[/]$ 
```

**History errors:**
```bash
[0]-[7]-[/]$ !999
crash: !999: event not found
[0]-[8]-[/]$ !xyz
crash: !xyz: event not found
[0]-[9]-[/]$ !!
crash: !!: no previous command
[0]-[10]-[/]$ 
```

## Performance Characteristics

**Fast operations** (< 10ms):
- Built-in commands (cd, history, clear, exit)
- Simple echo commands
- Failed command execution (no exec overhead)

**Moderate operations** (10-100ms):
- File creation and redirection
- Reading small files
- Directory listings
- Simple pipelines

**Slower operations** (> 100ms):
- Large file processing
- Complex multi-stage pipelines
- Directory operations with many entries
- Multiple sequential commands

## Acknowledgments

This shell was developed as a project for an operating systems course, built on top of MIT's xv6 operating system (RISC-V version). The implementation demonstrates fundamental Unix concepts including:
- Process management (fork, exec, wait)
- File descriptors and I/O redirection
- Pipes and inter-process communication
- System calls and kernel modifications
- String parsing and command interpretation

Special thanks to the xv6 development team at MIT for providing an excellent educational operating system.

## License

This project is educational software developed for academic purposes.
