/* kprintf.c - Minimal formatted output */
#include "kprintf.h"
#include "serial.h"
#include "arch.h"

typedef struct {
    char*  buf;
    size_t size;
    size_t len;
} outbuf_t;

static void out_char(outbuf_t* o, char c) {
    if (o->len + 1 < o->size) o->buf[o->len] = c;
    o->len++;
}

static void out_padded(outbuf_t* o, const char* s, int len, int width,
                       int left, char pad) {
    int fill = width > len ? width - len : 0;
    if (!left) while (fill-- > 0) out_char(o, pad);
    for (int i = 0; i < len; i++) out_char(o, s[i]);
    if (left) while (fill-- > 0) out_char(o, ' ');
}

static int vformat(char* buf, size_t size, const char* fmt, va_list ap) {
    outbuf_t o = { buf, size, 0 };
    char tmp[16];

    for (; *fmt; fmt++) {
        if (*fmt != '%') { out_char(&o, *fmt); continue; }
        fmt++;

        int left = 0, width = 0;
        char pad = ' ';
        if (*fmt == '-') { left = 1; fmt++; }
        if (*fmt == '0') { pad = '0'; fmt++; }
        while (*fmt >= '0' && *fmt <= '9') width = width * 10 + (*fmt++ - '0');

        switch (*fmt) {
        case 'd': case 'i': {
            int v = va_arg(ap, int);
            uint32_t u = v < 0 ? (uint32_t)(-(v + 1)) + 1 : (uint32_t)v;
            int n = 0;
            do { tmp[n++] = '0' + (u % 10); u /= 10; } while (u);
            if (v < 0) tmp[n++] = '-';
            char r[16];
            for (int i = 0; i < n; i++) r[i] = tmp[n - 1 - i];
            out_padded(&o, r, n, width, left, pad);
            break;
        }
        case 'u': case 'x': case 'X': case 'p': {
            uint32_t u = va_arg(ap, uint32_t);
            uint32_t base = (*fmt == 'u') ? 10 : 16;
            const char* digits = (*fmt == 'X') ? "0123456789ABCDEF"
                                               : "0123456789abcdef";
            int n = 0;
            do { tmp[n++] = digits[u % base]; u /= base; } while (u);
            if (*fmt == 'p') { while (n < 8) tmp[n++] = '0'; tmp[n++] = 'x'; tmp[n++] = '0'; }
            char r[16];
            for (int i = 0; i < n; i++) r[i] = tmp[n - 1 - i];
            out_padded(&o, r, n, width, left, pad);
            break;
        }
        case 's': {
            const char* s = va_arg(ap, const char*);
            if (!s) s = "(null)";
            int n = 0;
            while (s[n]) n++;
            out_padded(&o, s, n, width, left, ' ');
            break;
        }
        case 'c': {
            char c = (char)va_arg(ap, int);
            out_padded(&o, &c, 1, width, left, ' ');
            break;
        }
        case '%': out_char(&o, '%'); break;
        case '\0': fmt--; break;
        default:  out_char(&o, '%'); out_char(&o, *fmt); break;
        }
    }
    if (size) buf[o.len < size ? o.len : size - 1] = '\0';
    return (int)o.len;
}

int ksnprintf(char* buf, size_t size, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int n = vformat(buf, size, fmt, ap);
    va_end(ap);
    return n;
}

int kprintf(const char* fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    int n = vformat(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    uint32_t flags = irq_save();      /* keep the whole line together */
    serial_puts(buf);
    irq_restore(flags);
    return n;
}
