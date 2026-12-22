// Nexus OS IRQ + faults - Lordgrim Labs
// PIC remap so hardware IRQs land at 32-47,
// clear of CPU exceptions 0-31. The C side
// of isr.asm: one handler for everything.

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

extern void print(const char *s);
extern void print_int(int n);
extern void idt_set_gate(int num, u32 base,
                         u16 selector, u8 flags);
extern void isr128(void);
extern void keyboard_handler(void);
extern void timer_tick(void);

// Register frame isr_common hands us.
struct registers {
    u32 gs, fs, es, ds;
    u32 edi, esi, ebp, esp;
    u32 ebx, edx, ecx, eax;
    u32 int_no, err_code;
    u32 eip, cs, eflags;
    u32 useresp, ss;
};

extern void syscall_handler(struct registers *r);
extern void page_fault_handler(struct registers *r);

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

static inline void io_wait(void)
{
    outb(0x80, 0);
}

#define PIC1_CMD  0x20
#define PIC1_DATA 0x21
#define PIC2_CMD  0xA0
#define PIC2_DATA 0xA1
#define PIC_EOI   0x20

static void pic_remap(void)
{
    u8 mask1 = inb(PIC1_DATA);
    u8 mask2 = inb(PIC2_DATA);
    outb(PIC1_CMD, 0x11); io_wait();
    outb(PIC2_CMD, 0x11); io_wait();
    outb(PIC1_DATA, 0x20); io_wait();
    outb(PIC2_DATA, 0x28); io_wait();
    outb(PIC1_DATA, 4); io_wait();
    outb(PIC2_DATA, 2); io_wait();
    outb(PIC1_DATA, 1); io_wait();
    outb(PIC2_DATA, 1); io_wait();
    outb(PIC1_DATA, mask1);
    outb(PIC2_DATA, mask2);
}

static const char *exceptions[32] = {
    "Divide by zero", "Debug",
    "Non-maskable interrupt", "Breakpoint",
    "Overflow", "Bound range exceeded",
    "Invalid opcode", "Device not available",
    "Double fault", "Coprocessor overrun",
    "Invalid TSS", "Segment not present",
    "Stack fault", "General protection",
    "Page fault", "Reserved",
    "x87 floating point", "Alignment check",
    "Machine check", "SIMD floating point",
    "Virtualization", "Control protection",
    "Reserved", "Reserved",
    "Reserved", "Reserved",
    "Reserved", "Reserved",
    "Reserved", "Reserved",
    "Reserved", "Reserved"
};

void fault_handler(struct registers *r)
{
    if (r->int_no >= 32 && r->int_no < 48) {
        if (r->int_no >= 40)
            outb(PIC2_CMD, PIC_EOI);
        outb(PIC1_CMD, PIC_EOI);
        if (r->int_no == 32)
            timer_tick();
        if (r->int_no == 33)
            keyboard_handler();
        return;
    }
    if (r->int_no == 14) {
        page_fault_handler(r);
        return;
    }
    if (r->int_no == 128) {
        syscall_handler(r);
        return;
    }
    print("\nEXCEPTION ");
    print_int((int)r->int_no);
    print(": ");
    if (r->int_no < 32)
        print(exceptions[r->int_no]);
    print(" err=");
    print_int((int)r->err_code);
    print("\nSystem halted.\n");
    for (;;)
        __asm__ volatile ("cli; hlt");
}

void irq_install(void)
{
    pic_remap();
    idt_set_gate(128, (u32)isr128, 0x08, 0xEE);
    print("PIC remapped. IRQs at 32-47.\n");
    __asm__ volatile ("sti");
}
