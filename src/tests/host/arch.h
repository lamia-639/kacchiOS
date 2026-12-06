/* HOST TEST ONLY: arch.h replacement for running kacchiOS as a 32-bit Linux process.
 * "Interrupts disabled" is modelled by the EFLAGS.ID bit (bit 21), which user code
 * can toggle with popf. ID=0 means enabled, so the 0x202 initial eflags that
 * process.c builds starts a process with interrupts enabled, like on hardware.
 * ctxsw.S saves/restores EFLAGS, so the flag is per-process exactly like IF. */
#ifndef ARCH_H
#define ARCH_H
#include "types.h"
#define TIMER_HZ 100
#define ID_BIT (1u << 21)
void arch_init(void);
uint32_t timer_ticks(void);
void host_halt(void);
static inline uint32_t read_eflags(void){uint32_t f;__asm__ volatile("pushfl; popl %0":"=r"(f)::"memory");return f;}
static inline void write_eflags(uint32_t f){__asm__ volatile("pushl %0; popfl"::"r"(f):"memory","cc");}
static inline void irq_disable(void){ write_eflags(read_eflags() | ID_BIT); }
static inline void irq_enable(void){ write_eflags(read_eflags() & ~ID_BIT); }
/* return value uses the real convention: bit 0x200 set == interrupts were enabled */
static inline uint32_t irq_save(void){ uint32_t f=read_eflags(); irq_disable(); return (f & ID_BIT) ? 0 : 0x200; }
static inline void irq_restore(uint32_t flags){ if (flags & 0x200) irq_enable(); }
static inline void cpu_halt(void){ host_halt(); }
#endif
