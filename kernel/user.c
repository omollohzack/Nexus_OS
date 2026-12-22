// Nexus OS user mode - Lordgrim Labs
// Ring 3 at last. A TSS gives the CPU a
// kernel stack to land on, int 0x80 is
// the door back in: write, exit, uptime.
// The shell run command drops into ring 3;
// exit climbs back to the shell prompt.

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

extern void print(const char *s);
extern void put_char(char c);
extern void print_int(int n);
extern u32 uptime_seconds(void);
extern void paging_switch_user(void);
extern void paging_switch_kernel(void);
extern void gdt_set_gate(int num, u32 base,
                         u32 limit, u8 access,
                         u8 gran);

struct registers {
    u32 gs, fs, es, ds;
    u32 edi, esi, ebp, esp;
    u32 ebx, edx, ecx, eax;
    u32 int_no, err_code;
    u32 eip, cs, eflags;
    u32 useresp, ss;
};

// Task State Segment: only ss0/esp0 matter
// to us, the rest stays zero. 104 bytes.
struct tss {
    u32 prev, esp0, ss0, esp1, ss1;
    u32 esp2, ss2, cr3, eip, eflags;
    u32 eax, ecx, edx, ebx, esp, ebp;
    u32 esi, edi, es, cs, ss, ds, fs, gs;
    u32 ldt;
    u16 trap, iomap;
} __attribute__((packed));

static struct tss tss;
static u8 kernel_stack[8192];
static u8 user_stack[4096];

// Where exit returns to: the shell frame
// user_run saved before dropping to ring 3.
static volatile u32 saved_esp;
static volatile u32 saved_ebp;
static volatile u32 saved_eip;
static volatile int fault_armed = 0;

void user_install(void)
{
    int i;
    u8 *p = (u8 *)&tss;
    for (i = 0; i < (int)sizeof(tss); i++)
        p[i] = 0;
    tss.ss0 = 0x10;
    tss.esp0 = (u32)kernel_stack +
               sizeof(kernel_stack);
    tss.iomap = sizeof(tss);
    // GDT gate 5: available 32-bit TSS.
    gdt_set_gate(5, (u32)&tss,
                 sizeof(tss) - 1, 0x89, 0x00);
    __asm__ volatile ("ltr %%ax"
                      : : "a"(0x28));
    print("TSS loaded. Ring 3 ready.\n");
    print("Syscalls: int 0x80 write/exit/");
    print("uptime. Shell: run\n");
}

// The dispatcher. eax picks the call,
// ebx/ecx carry arguments, eax returns.
void syscall_handler(struct registers *r)
{
    if (r->eax == 1) {
        // write: ebx = text, ecx = length
        // (0 means null-terminated).
        const char *s = (const char *)r->ebx;
        u32 n = 0;
        if (r->ecx == 0) {
            print(s);
            while (s[n]) n++;
        } else {
            while (n < r->ecx) {
                put_char(s[n]);
                n++;
            }
        }
        r->eax = n;
    } else if (r->eax == 2) {
        // exit: ebx = code. Abandon the
        // interrupt frames, restore the
        // shell stack user_run saved.
        print("User program exited, code ");
        print_int((int)r->ebx);
        print(". Back in ring 0.\n");
        paging_switch_kernel();
        __asm__ volatile (
            "mov %0, %%esp\n"
            "mov %1, %%ebp\n"
            "jmp *%2\n"
            : : "m"(saved_esp),
                "m"(saved_ebp),
                "m"(saved_eip));
    } else if (r->eax == 3) {
        r->eax = uptime_seconds();
    } else {
        print("Unknown syscall ");
        print_int((int)r->eax);
        print("\n");
        r->eax = (u32)-1;
    }
}

// The first user program. Ring 3 code:
// no kernel calls, only int 0x80.
static void user_main(void)
{
    const char *msg =
        "Hello from ring 3. I can only "
        "talk through syscalls.\n";
    u32 up, n = 0;
    char buf[16];
    {
        int num = 1;
        __asm__ volatile (
            "int $0x80"
            : "+a"(num) : "b"(msg), "c"(0) : "memory");
    }
    __asm__ volatile (
        "int $0x80"
        : "=a"(up) : "a"(3));
    if (up == 0)
        buf[n++] = '0';
    while (up > 0) {
        buf[n++] = '0' + (up % 10);
        up /= 10;
    }
    {
        const char *pre = "Uptime via syscall: ";
        char rev[16];
        u32 i;
        for (i = 0; i < n; i++)
            rev[i] = buf[n - 1 - i];
        rev[n++] = 's';
        rev[n++] = '\n';
        {
            int num = 1;
            __asm__ volatile (
                "int $0x80"
                : "+a"(num) : "b"(pre), "c"(0) : "memory");
            num = 1;
            __asm__ volatile (
                "int $0x80"
                : "+a"(num) : "b"(rev), "c"(n) : "memory");
        }
    }
    if (fault_armed) {
        volatile u8 *vga =
            (volatile u8 *)0xB8000;
        u8 c = *vga;
        (void)c;
    }
    __asm__ volatile (
        "int $0x80"
        : : "a"(2), "b"(0));
    for (;;) { }
}

// Drop to ring 3 with an iret frame:
// user data 0x23, user code 0x1B.
void user_run(void)
{
    print("Entering ring 3...\n");
    paging_switch_user();
    __asm__ volatile (
        "push %%ebx\n"
        "push %%esi\n"
        "push %%edi\n"
        "mov %%esp, %0\n"
        "lea 1f, %%eax\n"
        "mov %%eax, %1\n"
        "mov %%ebp, %2\n"
        "mov $0x23, %%ax\n"
        "mov %%ax, %%ds\n"
        "mov %%ax, %%es\n"
        "mov %%ax, %%fs\n"
        "mov %%ax, %%gs\n"
        "pushl $0x23\n"
        "pushl %3\n"
        "pushf\n"
        "popl %%eax\n"
        "orl $0x200, %%eax\n"
        "pushl %%eax\n"
        "pushl $0x1B\n"
        "pushl %4\n"
        "iret\n"
        "1:\n"
        "pop %%edi\n"
        "pop %%esi\n"
        "pop %%ebx\n"
        : "=m"(saved_esp),
          "=m"(saved_eip),
          "=m"(saved_ebp)
        : "r"((u32)user_stack +
              sizeof(user_stack)),
          "r"((u32)user_main)
        : "eax", "memory");
    print("Shell resumed.\n");
}

// Page fault in ring 3: paging.c already
// switched back to the kernel directory.
// Abandon the fault frame, resume shell.
void user_fault_exit(void)
{
    print("User program killed. ");
    print("Back in ring 0.\n");
    __asm__ volatile (
        "mov %0, %%esp\n"
        "mov %1, %%ebp\n"
        "jmp *%2\n"
        : : "m"(saved_esp),
            "m"(saved_ebp),
            "m"(saved_eip));
}

// Shell fault command: run the user program
// armed to touch VGA memory it must not.
void user_run_fault(void)
{
    fault_armed = 1;
    user_run();
    fault_armed = 0;
}
