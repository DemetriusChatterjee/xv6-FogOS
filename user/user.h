#define SBRK_ERROR ((char *)-1)

struct stat;

// system calls
int fork(void);
int exit(int status) __attribute__((noreturn));
int wait(int *status);
int wait2(int *status, int *syscall_addr);
int pipe(int *pipefd);
int write(int fd, const void *buf, int count);
int read(int fd, void *buf, int count);
int close(int fd);
int kill(int pid);
int exec(const char *path, char **argv);
int open(const char /*str*/ *path, int omode);
int mknod(const char *path, short major, short minor);
int unlink(const char *path);
int fstat(int fd, struct stat *st);
int link(const char *old, const char *new);
int mkdir(const char *path);
int chdir(const char *path);
int dup(int fd);
int getpid(void);
char* sys_sbrk(int increment_bytes,int alloc_policy);
int pause(int n);
int uptime(void);
int mycall(void);
int shutdown(void);
int reboot(void);
int gettime(void);
int tracer(void);
int getcwd(char* buf, int size);
int setnice(int nice_level);
uint64 freemem(void);
uint64 mmap(void);

// ulib.c
int stat(const char*, struct stat*);
char* strcpy(char*, const char*);
void *memmove(void*, const void*, int);
char* strchr(const char*, char c);
int strcmp(const char*, const char*);
char* gets(char*, int max);
uint strlen(const char*);
void* memset(void*, int, uint);
int atoi(const char*);
int memcmp(const void *, const void *, uint);
void *memcpy(void *, const void *, uint);
char* sbrk(int);
char* sbrklazy(int);
int fgets(char *buf, unsigned int max, int fd);
int getline(char **buf, uint *size, int fd);

// printf.c
void fprintf(int, const char*, ...) __attribute__ ((format (printf, 2, 3)));
void printf(const char*, ...) __attribute__ ((format (printf, 1, 2)));

// umalloc.c
void* malloc(uint);
void free(void*);

// Memory allocation functions
void* calloc(uint, uint);
void* realloc(void*, uint);
void malloc_setfsm(int);
void malloc_print(void);
int malloc_leaks(void);
void malloc_scribble(int);
void malloc_name(void*, char*);
