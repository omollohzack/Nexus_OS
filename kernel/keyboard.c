// Nexus OS keyboard - Lordgrim Labs
// PS/2 keyboard on IRQ1. Scancodes in,
// characters out to the shell. Shift and
// caps lock tracked, releases ignored.

typedef unsigned char u8;
typedef unsigned short u16;

extern void print(const char *s);
extern void shell_key(char c);

static inline void outb(u16 port, u8 value)
{
    __asm__ volatile ("outb %0, %1"
                      : : "a"(value), "Nd"(port));
}

static inline u8 inb(u16 port)
{
    u8 result;
    __asm__ volatile ("inb %1, %0"
                      : "=a"(result) : "Nd"(port));
    return result;
}

static int shift_down = 0;
static int caps_lock = 0;
static int extended = 0;

static char translate(u8 code)
{
    int up = shift_down ^ caps_lock;
    if (code >= 2 && code <= 13)
        return (shift_down ? "!@#$%^&*()_+"
                           : "1234567890-=")[code - 2];
    if (code >= 16 && code <= 27)
        return (up ? "QWERTYUIOP{}"
                   : "qwertyuiop[]")[code - 16];
    if (code >= 30 && code <= 41)
        return (up ? "ASDFGHJKL:\"~"
                   : "asdfghjkl;'`")[code - 30];
    if (code >= 44 && code <= 53)
        return (shift_down ? "ZXCVBNM<>?"
                           : "zxcvbnm,./")[code - 44];
    if (code == 14) return '\b';
    if (code == 15) return '\t';
    if (code == 28) return '\n';
    if (code == 43)
        return shift_down ? '|' : '\\';
    if (code == 57) return ' ';
    return 0;
}

void keyboard_handler(void)
{
    u8 code = inb(0x60);
    char c;
    if (code == 0xE0) {
        extended = 1;
        return;
    }
    if (extended) {
        extended = 0;
        return;
    }
    if (code == 42 || code == 54) {
        shift_down = 1;
        return;
    }
    if (code == 170 || code == 182) {
        shift_down = 0;
        return;
    }
    if (code == 58) {
        caps_lock = !caps_lock;
        return;
    }
    if (code & 0x80)
        return;
    c = translate(code);
    if (c)
        shell_key(c);
}

void keyboard_install(void)
{
    u8 mask = inb(0x21);
    outb(0x21, mask & ~0x02);
    print("Keyboard live on IRQ1.\n");
}
