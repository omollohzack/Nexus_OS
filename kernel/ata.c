// Nexus OS ATA disk - Lordgrim Labs
// IDE PIO, primary master, LBA28.
// Sector read/write, polled, no DMA.
// The persistent filesystem sits on top.

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

extern void print(const char *s);

#define ATA_DATA 0x1F0
#define ATA_ERR  0x1F1
#define ATA_SEC  0x1F2
#define ATA_LBA0 0x1F3
#define ATA_LBA1 0x1F4
#define ATA_LBA2 0x1F5
#define ATA_DRV  0x1F6
#define ATA_CMD  0x1F7
#define ATA_CTL  0x3F6

static inline void outb(u16 p, u8 v)
{
    __asm__ volatile ("outb %0, %1"
        : : "a"(v), "Nd"(p));
}
static inline u8 inb(u16 p)
{
    u8 r;
    __asm__ volatile ("inb %1, %0"
        : "=a"(r) : "Nd"(p));
    return r;
}
static inline void outw(u16 p, u16 v)
{
    __asm__ volatile ("outw %0, %1"
        : : "a"(v), "Nd"(p));
}
static inline u16 inw(u16 p)
{
    u16 r;
    __asm__ volatile ("inw %1, %0"
        : "=a"(r) : "Nd"(p));
    return r;
}

static int ata_wait(int drq)
{
    int i;
    for (i = 0; i < 1000000; i++) {
        u8 s = inb(ATA_CMD);
        if (s & 0x01) return 0;
        if (!(s & 0x80) &&
            (!drq || (s & 0x08)))
            return 1;
    }
    return 0;
}

static void ata_setup(u32 lba, int n)
{
    outb(ATA_DRV,
        0xE0 | ((lba >> 24) & 0x0F));
    outb(ATA_ERR, 0);
    outb(ATA_SEC, (u8)n);
    outb(ATA_LBA0, (u8)lba);
    outb(ATA_LBA1, (u8)(lba >> 8));
    outb(ATA_LBA2, (u8)(lba >> 16));
}

int ata_read(u32 lba, void *buf, int n)
{
    u16 *w = (u16 *)buf;
    int s, i;
    if (!ata_wait(0)) return 0;
    ata_setup(lba, n);
    outb(ATA_CMD, 0x20);
    for (s = 0; s < n; s++) {
        if (!ata_wait(1)) return 0;
        for (i = 0; i < 256; i++)
            *w++ = inw(ATA_DATA);
    }
    return 1;
}

int ata_write(u32 lba, void *buf, int n)
{
    u16 *w = (u16 *)buf;
    int s, i;
    if (!ata_wait(0)) return 0;
    ata_setup(lba, n);
    outb(ATA_CMD, 0x30);
    for (s = 0; s < n; s++) {
        if (!ata_wait(1)) return 0;
        for (i = 0; i < 256; i++)
            outw(ATA_DATA, *w++);
    }
    outb(ATA_CMD, 0xE7);
    return ata_wait(0);
}

void ata_init(void)
{
    outb(ATA_CTL, 0x02);
    outb(ATA_DRV, 0xE0);
    if (inb(ATA_CMD) == 0xFF)
        print("ATA: no disk.\n");
    else
        print("ATA disk live (PIO).\n");
}
