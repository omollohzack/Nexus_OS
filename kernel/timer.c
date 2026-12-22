// Nexus OS timer - Lordgrim Labs
// PIT channel 0 at 100 Hz on IRQ0.
// One tick every 10 ms. Uptime is
// just ticks counted since boot.

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

extern void print(const char *s);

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

#define TIMER_HZ 100
static volatile u32 ticks = 0;

void timer_tick(void)
{
    ticks++;
}

u32 timer_ticks(void)
{
    return ticks;
}

u32 uptime_seconds(void)
{
    return ticks / TIMER_HZ;
}

void timer_sleep(u32 ms)
{
    u32 end = ticks + ms / 10;
    while (ticks < end)
        __asm__ volatile ("hlt");
}

void timer_install(void)
{
    u32 divisor = 1193180 / TIMER_HZ;
    outb(0x43, 0x36);
    outb(0x40, divisor & 0xFF);
    outb(0x40, (divisor >> 8) & 0xFF);
    outb(0x21, inb(0x21) & ~0x01);
    print("Timer live: PIT 100 Hz on IRQ0.\n");
}
