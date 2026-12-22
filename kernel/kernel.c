/* Nexus OS kernel - Lordgrim Labs */
/* Freestanding C. No libc, no runtime, no mercy. */
/* The boot sector loads us and jumps here. */

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

#define VGA_WIDTH 80
#define VGA_HEIGHT 25
#define VGA_MEMORY 0xB8000

static u16 *vga = (u16 *)VGA_MEMORY;
static int cursor_x = 0;
static int cursor_y = 0;
static u8 colour = 0x0F;

static inline void outb(u16 port, u8 value)
{
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline u8 inb(u16 port)
{
    u8 result;
    __asm__ volatile ("inb %1, %0" : "=a"(result) : "Nd"(port));
    return result;
}

void move_cursor(void)
{
    u16 pos = cursor_y * VGA_WIDTH + cursor_x;
    outb(0x3D4, 14);
    outb(0x3D5, pos >> 8);
    outb(0x3D4, 15);
    outb(0x3D5, pos & 0xFF);
}

void scroll(void)
{
    int i;
    if (cursor_y < VGA_HEIGHT) return;
    for (i = 0; i < (VGA_HEIGHT - 1) * VGA_WIDTH; i++)
        vga[i] = vga[i + VGA_WIDTH];
    for (i = (VGA_HEIGHT - 1) * VGA_WIDTH;
         i < VGA_HEIGHT * VGA_WIDTH; i++)
        vga[i] = (colour << 8) | ' ';
    cursor_y = VGA_HEIGHT - 1;
}

void put_char(char c)
{
    if (c == '\n') {
        cursor_x = 0;
        cursor_y++;
    } else if (c == '\r') {
        cursor_x = 0;
    } else if (c == '\b') {
        if (cursor_x > 0) cursor_x--;
        vga[cursor_y * VGA_WIDTH + cursor_x] =
            (colour << 8) | ' ';
    } else if (c >= ' ') {
        vga[cursor_y * VGA_WIDTH + cursor_x] =
            (colour << 8) | c;
        cursor_x++;
    }
    if (cursor_x >= VGA_WIDTH) {
        cursor_x = 0;
        cursor_y++;
    }
    scroll();
    move_cursor();
}

void print(const char *s)
{
    while (*s) put_char(*s++);
}

void clear_screen(void)
{
    int i;
    for (i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++)
        vga[i] = (colour << 8) | ' ';
    cursor_x = 0;
    cursor_y = 0;
    move_cursor();
}

int str_len(const char *s)
{
    int n = 0;
    while (s[n]) n++;
    return n;
}

int str_cmp(const char *a, const char *b)
{
    while (*a && *a == *b) { a++; b++; }
    return (u8)*a - (u8)*b;
}

void print_int(int n)
{
    char buf[16];
    int i = 0;
    if (n == 0) { put_char('0'); return; }
    if (n < 0) { put_char('-'); n = -n; }
    while (n > 0) {
        buf[i++] = '0' + (n % 10);
        n /= 10;
    }
    while (i > 0) put_char(buf[--i]);
}

extern void gdt_install(void);
extern void idt_install(void);
extern void irq_install(void);
extern void keyboard_install(void);
extern void shell_init(void);
extern void timer_install(void);
extern void memory_init(void);
extern void fs_init(void);
extern void ata_init(void);
extern void user_install(void);
extern void paging_init(void);

void kernel_main(void)
{
    clear_screen();
    print("Nexus OS\n");
    print("Lordgrim Labs\n\n");
    print("Kernel alive. VGA text mode ready.\n");
    gdt_install();
    idt_install();
    irq_install();
    user_install();
    timer_install();
    memory_init();
    paging_init();
    ata_init();
    fs_init();
    keyboard_install();
    shell_init();
    for (;;) {
        __asm__ volatile ("hlt");
    }
}
