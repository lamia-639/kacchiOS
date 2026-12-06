/* HOST TEST ONLY: timer + entry point replacing boot.S / arch.c */
#include "arch.h"
#include "scheduler.h"
#include "kprintf.h"

static int sys(int n,int a,int b,int c){int r;__asm__ volatile("int $0x80":"=a"(r):"a"(n),"b"(a),"c"(b),"d"(c):"memory");return r;}
static int sys4(int n,int a,int b,int c,int d){int r;__asm__ volatile("int $0x80":"=a"(r):"a"(n),"b"(a),"c"(b),"d"(c),"S"(d):"memory");return r;}

char __kernel_end[6*1024*1024 + 8192] __attribute__((aligned(4096)));
static volatile uint32_t ticks;
volatile uint32_t host_lost_ticks;
uint32_t timer_ticks(void){ return ticks; }

void timer_isr(void){ ticks++; sched_tick(ticks); }

void exception_handler(uint32_t v, uint32_t e, uint32_t eip){ (void)v;(void)e;(void)eip; }

/* SIGALRM handler = timer interrupt. Interrupted context's EFLAGS at ucontext+84 */
static void on_alarm(int sig, void* info, void* uc){
    (void)sig;(void)info;
    uint32_t efl = *(uint32_t*)((char*)uc + 84);
    if (efl & ID_BIT) { host_lost_ticks++; return; }  /* interrupts were disabled */
    irq_disable();                                     /* interrupt gate clears IF */
    timer_isr();
    irq_enable();   /* = iret restoring IF (Linux sigreturn does not restore EFLAGS.ID) */
}

extern void host_restorer(void);
__asm__(".global host_restorer\nhost_restorer:\n movl $173,%eax\n int $0x80\n");

struct ksigaction { void* handler; uint32_t flags; void* restorer; uint32_t mask[2]; };

void arch_init(void){
    struct ksigaction sa = { (void*)on_alarm, 0x04000000u|0x40000000u|0x4u|0x10000000u, (void*)host_restorer, {0,0} };
    /* SA_RESTORER | SA_NODEFER | SA_SIGINFO | SA_RESTART */
    sys4(174, 14, (int)&sa, 0, 8);            /* rt_sigaction(SIGALRM) */
    struct { int is, iu, vs, vu; } it = { 0, 10000, 0, 10000 };
    sys(104, 0, (int)&it, 0);             /* setitimer(ITIMER_REAL, 10 ms) */
}

void host_halt(void){
    /* hlt: wait for the next "interrupt". */
    struct { int s; int ns; } ts = { 0, 2000000 };
    sys(162, (int)&ts, 0, 0);             /* nanosleep 2ms, interrupted by SIGALRM */
}

extern void kmain(void);
void host_exit(int code){ sys(1, code, 0, 0); }
__asm__(".global _start\n_start:\n andl $-16,%esp\n call kmain\n movl $1,%eax\n xorl %ebx,%ebx\n int $0x80\n");
