#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
  return 0;  // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return kfork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return kwait2(p, 0);
}

uint64
sys_wait2(void)
{
    uint64 status_addr;
    uint64 syscall_count_addr;

    argaddr(0, &status_addr);
    argaddr(1, &syscall_count_addr);

    return wait2(status_addr, syscall_count_addr);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int t;
  int n;

  argint(0, &n);
  argint(1, &t);
  addr = myproc()->sz;

  if(t == SBRK_EAGER || n < 0) {
    if(growproc(n) < 0) {
      return -1;
    }
  } else {
    // Lazily allocate memory for this process: increase its memory
    // size but don't allocate memory. If the processes uses the
    // memory, vmfault() will allocate it.
    if(addr + n < addr)
      return -1;
    myproc()->sz += n;
  }
  return addr;
}

uint64
sys_pause(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  if(n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(killed(myproc())){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kkill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

uint64
sys_mycall(void)
{
  printf("you have called upon my system call\n");
  return 0;
}

uint64
sys_shutdown(void)
{
  volatile uint32 *test_dev = (uint32 *) VIRT_TEST;
  *test_dev = 0x5555;  
  return 0;
}

uint64
sys_reboot(void)
{
    volatile uint32 *test_dev = (uint32 *) VIRT_TEST;
    *test_dev = 0x7777;
    return 0;
}

uint64
sys_gettime(void)
{
    volatile uint32 *rtc = (uint32 *) GOLDFISH_RTC;

    // read two 32 bit halds of the 64 bit timestamp
    uint32 firstHalf = rtc[0];
    uint32 secondHalf = rtc[1];

    uint64 timestamp = ((uint64) secondHalf << 32) | firstHalf;

    return timestamp / 1000000; // convert nanoseconds to MILLISECONDS
}

uint64
sys_tracer(void)
{
  struct proc *p = myproc();  // current process
  p->trace = 1;      // enabled on call

  return 0;
}


uint64
sys_setnice(void)
{
  int nice;
  argint(0, &nice);
  
  // Clamp to valid range [0, 3]
  if (nice < 0) nice = 0;
  if (nice > 3) nice = 3;
  
  struct proc *p = myproc();
  acquire(&p->lock);
  p->nice = nice;
  p->priority = 3 - nice;  // Inverse: nice 0 = priority 3
  release(&p->lock);
  
  return 0;
}

uint64
sys_freemem(void)
{
  return freemem();
}

uint64
sys_mmap(void)
{
  struct proc *p = myproc();

  // Ensure mmap base is initialized (in case this process was
  // created before exec had a chance to set it).
  if(p->mmap == 0)
    p->mmap = TRAPFRAME - USERSTACK*PGSIZE;

  // Allocate a new physical page.
  void *pa = kalloc();
  if(pa == 0)
    return -1;

  // Place the mapping just below the current mmap base and move
  // the base down for the next mapping.
  uint64 va = p->mmap - PGSIZE;

  if(mappages(p->pagetable, va, PGSIZE, (uint64)pa, PTE_R | PTE_W | PTE_U) < 0){
    kfree(pa);
    return -1;
  }

  uint64 check = walkaddr(p->pagetable, va);
  if(check != (uint64)pa){
    panic("invalid mmap");
  }

  // Record lowest mapped address for this process.
  p->mmap = va;
  return va;
}
