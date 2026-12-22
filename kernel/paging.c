// Nexus OS paging - Lordgrim Labs
// Two address spaces at last. The kernel
// directory identity-maps the first 16 MB
// supervisor-only. The user directory is a
// clone where only the program pages at
// 0x10000-0x40000 are ring 3 accessible:
// heap, VGA and disk buffers stay ring 0.
// run switches CR3 to the user directory;
// exit and page faults switch back.

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

extern void print(const char *s);
extern void put_char(char c);
extern void print_int(int n);
extern void user_fault_exit(void);

struct registers {
    u32 gs, fs, es, ds;
    u32 edi, esi, ebp, esp;
    u32 ebx, edx, ecx, eax;
    u32 int_no, err_code;
    u32 eip, cs, eflags;
    u32 useresp, ss;
};

#define PAGE_PRESENT 0x1
#define PAGE_WRITE   0x2
#define PAGE_USER    0x4
#define MAP_MB       16
#define USER_LOW     0x10000
#define USER_HIGH    0x40000

static u32 kernel_dir[1024]
    __attribute__((aligned(4096)));
static u32 kernel_tables[4][1024]
    __attribute__((aligned(4096)));
static u32 user_dir[1024]
    __attribute__((aligned(4096)));
static u32 user_tables[4][1024]
    __attribute__((aligned(4096)));

static void print_hex(u32 v)
{
    const char *digits =
        "0123456789abcdef";
    int shift;
    print("0x");
    for (shift = 28; shift >= 0;
         shift -= 4)
        put_char(digits[(v >> shift)
                        & 0xF]);
}

// Build one identity-mapped directory.
// user_low marks the program pages ring 3
// in the user directory only.
static void build_dir(u32 *dir,
                      u32 tables[4][1024],
                      int user_low)
{
    int t, i;
    for (i = 0; i < 1024; i++)
        dir[i] = 0;
    for (t = 0; t < MAP_MB / 4; t++) {
        u32 flags = PAGE_PRESENT |
                    PAGE_WRITE;
        if (user_low && t == 0)
            flags |= PAGE_USER;
        dir[t] = (u32)tables[t] | flags;
        for (i = 0; i < 1024; i++) {
            u32 addr = t * 0x400000 +
                       i * 0x1000;
            u32 f = PAGE_PRESENT |
                    PAGE_WRITE;
            if (user_low &&
                addr >= USER_LOW &&
                addr < USER_HIGH)
                f |= PAGE_USER;
            tables[t][i] = addr | f;
        }
    }
}

static void load_dir(u32 *dir)
{
    __asm__ volatile ("mov %0, %%cr3"
                      : : "r"((u32)dir)
                      : "memory");
}

void paging_init(void)
{
    u32 cr0;
    build_dir(kernel_dir,
              kernel_tables, 0);
    build_dir(user_dir,
              user_tables, 1);
    load_dir(kernel_dir);
    __asm__ volatile ("mov %%cr0, %0"
                      : "=r"(cr0));
    cr0 |= 0x80010000;
    __asm__ volatile ("mov %0, %%cr0"
                      : : "r"(cr0)
                      : "memory");
    print("Paging on. 16 MB identity,");
    print(" kernel supervisor.\n");
    print("User space: separate CR3,\n");
    print("only program pages ring 3.\n");
}

void paging_switch_user(void)
{
    load_dir(user_dir);
}

void paging_switch_kernel(void)
{
    load_dir(kernel_dir);
}

// Exception 14. CR2 holds the address
// that faulted, err_code says why:
// bit0 present, bit1 write, bit2 user.
void page_fault_handler(
    struct registers *r)
{
    u32 cr2;
    __asm__ volatile ("mov %%cr2, %0"
                      : "=r"(cr2));
    print("\nPAGE FAULT cr2=");
    print_hex(cr2);
    print(" err=");
    print_int((int)r->err_code);
    print(r->err_code & 1 ?
          " protection" :
          " not-present");
    print(r->err_code & 2 ?
          " write" : " read");
    print(r->err_code & 4 ?
          " user\n" : " kernel\n");
    if (r->err_code & 4) {
        print("Ring 3 touched ring 0 " );
        print("memory. Killing it.\n");
        paging_switch_kernel();
        user_fault_exit();
    }
    print("Kernel fault. Halted.\n");
    for (;;)
        __asm__ volatile ("cli; hlt");
}
