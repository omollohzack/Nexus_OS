// Nexus OS shell - Lordgrim Labs
// First user interface: a prompt, a line
// buffer, and commands. Keyboard feeds us
// one character at a time via shell_key.

extern void print(const char *s);
extern void put_char(char c);
extern void clear_screen(void);
extern int str_cmp(const char *a,
                   const char *b);
extern int str_len(const char *s);
extern void print_int(int n);
extern unsigned int uptime_seconds(void);
extern unsigned int timer_ticks(void);
extern void memory_report(void);
extern void fs_ls(void);
extern void fs_cat(const char *name);
extern void fs_rm(const char *name);
extern int fs_sync(void);
extern void user_run(void);
extern void user_run_fault(void);
extern int fs_write(const char *name,
                    const char *text);

#define LINE_MAX 128
static char line[LINE_MAX];
static int line_len = 0;

static void prompt(void)
{
    print("nexus> ");
}

static int starts_with(const char *s,
                       const char *prefix)
{
    int i = 0;
    while (prefix[i]) {
        if (s[i] != prefix[i])
            return 0;
        i++;
    }
    return 1;
}

static void run_command(void)
{
    line[line_len] = 0;
    if (line_len == 0) {
        prompt();
        return;
    }
    if (str_cmp(line, "help") == 0) {
        print("Commands: help, about, clear,\n");
        print("echo <text>, version,\n");
        print("uptime, mem, ls,\n");
        print("cat <file>, rm <file>,\n");
        print("write <file> <text>, sync,\n");
        print("run (ring 3 user program),\n");
        print("fault (ring 3 touches VGA)\n");
    } else if (str_cmp(line, "about") == 0) {
        print("Nexus OS by Lordgrim Labs.\n");
        print("Built from scratch: boot sector,\n");
        print("kernel, GDT, IDT, PIC, keyboard,\n");
        print("timer, memory, shell, disk fs.\n");
    } else if (str_cmp(line, "clear") == 0) {
        clear_screen();
    } else if (str_cmp(line, "version") == 0) {
        print("Nexus OS 0.7 - auto-sync fs\n");
    } else if (str_cmp(line, "uptime") == 0) {
        print("Uptime: ");
        print_int((int)uptime_seconds());
        print("s (");
        print_int((int)timer_ticks());
        print(" ticks at 100 Hz)\n");
    } else if (str_cmp(line, "mem") == 0) {
        memory_report();
    } else if (str_cmp(line, "sync") == 0) {
        if (fs_sync())
            print("Synced to disk.\n");
        else
            print("Sync failed.\n");
    } else if (str_cmp(line, "run") == 0) {
        user_run();
    } else if (str_cmp(line, "fault") == 0) {
        user_run_fault();
    } else if (str_cmp(line, "ls") == 0) {
        fs_ls();
    } else if (starts_with(line, "cat ")) {
        fs_cat(line + 4);
    } else if (starts_with(line, "rm ")) {
        fs_rm(line + 3);
    } else if (starts_with(line, "write ")) {
        char *name = line + 6;
        char *text = name;
        while (*text && *text != ' ') text++;
        if (*text == ' ') {
            *text = 0;
            text++;
            if (fs_write(name, text))
                print("Written.\n");
            else
                print("Ramdisk full.\n");
        } else {
            print("Usage: write <file> <text>\n");
        }
    } else if (starts_with(line, "echo ")) {
        print(line + 5);
        print("\n");
    } else if (str_cmp(line, "echo") == 0) {
        print("\n");
    } else {
        print("Unknown command: ");
        print(line);
        print("\nType help.\n");
    }
    line_len = 0;
    prompt();
}

void shell_key(char c)
{
    if (c == '\n') {
        put_char('\n');
        run_command();
    } else if (c == '\b') {
        if (line_len > 0) {
            line_len--;
            put_char('\b');
        }
    } else if (c == '\t') {
        return;
    } else if (line_len < LINE_MAX - 1) {
        line[line_len++] = c;
        put_char(c);
    }
}

void shell_init(void)
{
    line_len = 0;
    print("\nNexus shell ready. Type help.\n");
    prompt();
}
