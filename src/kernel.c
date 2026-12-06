/* kernel.c - Kernel entry: initialise subsystems, start the shell,
 * then become the null process. */
#include "types.h"
#include "serial.h"
#include "string.h"
#include "kprintf.h"
#include "arch.h"
#include "memory.h"
#include "process.h"
#include "scheduler.h"
#include "shell.h"

void kmain(void) {
    serial_init();

    kprintf("\n");
    kprintf("========================================\n");
    kprintf("    kacchiOS - Minimal Baremetal OS\n");
    kprintf("========================================\n");

    arch_init();                /* GDT, IDT, PIC, PIT (interrupts still off) */
    kprintf("[boot] GDT/IDT ready, PIT timer at %d Hz\n", TIMER_HZ);

    mem_init();
    {
        mem_stats_t h, s;
        mem_heap_stats(&h);
        mem_stack_stats(&s);
        kprintf("[boot] memory manager: heap %u KB at %p, stacks %u KB\n",
                h.total / 1024, mem_heap_start(), s.total / 1024);
    }

    proc_init();                /* this context becomes pid 0, the null process */
    sched_init();
    kprintf("[boot] process table: %d slots; scheduler: quantum %d ticks, aging on\n",
            NPROC, DEFAULT_QUANTUM);

    if (proc_create(shell_main, NULL, 16384, SHELL_PRIO, "shell") < 0)
        kprintf("[boot] failed to start the shell!\n");

    /* We get here when the shell (and everything else) is blocked.
     * Null process: enable interrupts and halt until the next one. */
    for (;;) {
        irq_enable();
        cpu_halt();
    }
}
