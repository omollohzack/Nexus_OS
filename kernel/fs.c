// Nexus OS ramdisk - Lordgrim Labs
// Files live in memory. No disk yet,
// but ls/cat/write/rm already work.
// Seeded with readme and about.

extern void print(const char *s);
extern void print_int(int n);
extern int str_cmp(const char *a,
                   const char *b);
extern int str_len(const char *s);

#define MAX_FILES 16
#define NAME_MAX 24
#define DATA_MAX 512

struct file {
    char name[NAME_MAX];
    char data[DATA_MAX];
    int used;
    int size;
};

static struct file files[MAX_FILES];
int fs_load(void); int fs_sync(void);
static int fs_ready = 0;

static void copy_str(char *dst,
                     const char *src,
                     int max)
{
    int i = 0;
    while (src[i] && i < max - 1) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = 0;
}

static struct file *find_file(
    const char *name)
{
    int i;
    for (i = 0; i < MAX_FILES; i++) {
        if (files[i].used &&
            str_cmp(files[i].name,
                    name) == 0)
            return &files[i];
    }
    return 0;
}

int fs_write(const char *name,
             const char *text)
{
    struct file *f = find_file(name);
    int i;
    if (!f) {
        for (i = 0; i < MAX_FILES; i++) {
            if (!files[i].used) {
                f = &files[i];
                break;
            }
        }
    }
    if (!f) return 0;
    copy_str(f->name, name, NAME_MAX);
    copy_str(f->data, text, DATA_MAX);
    f->used = 1;
    f->size = str_len(f->data); if (fs_ready) fs_sync();
    return 1;
}


void fs_init(void)
{
    int i;
    for (i = 0; i < MAX_FILES; i++)
        files[i].used = 0;
    if (fs_load()) { fs_ready = 1; return; }
    fs_write("readme.txt",
        "Welcome to Nexus OS.\n"
        "Try ls, cat readme.txt,\n"
        "write note.txt hello,\n"
        "cat note.txt, rm note.txt.\n");
    fs_write("about.txt",
        "Nexus OS by Lordgrim Labs.\n"
        "Boot, kernel, GDT, IDT, IRQ,\n"
        "keyboard, timer, memory,\n"
        "shell, ramdisk. From scratch.\n");
    fs_ready = 1; fs_sync(); print("Ramdisk live, auto-sync on.\n");
}

void fs_ls(void)
{
    int i, count = 0;
    for (i = 0; i < MAX_FILES; i++) {
        if (!files[i].used) continue;
        print(files[i].name);
        print("  ");
        print_int(files[i].size);
        print(" bytes\n");
        count++;
    }
    if (!count) print("(empty)\n");
}

void fs_cat(const char *name)
{
    struct file *f = find_file(name);
    if (!f) {
        print("No such file: ");
        print(name);
        print("\n");
        return;
    }
    print(f->data);
    if (f->size == 0 ||
        f->data[f->size - 1] != '\n')
        print("\n");
}

void fs_rm(const char *name)
{
    struct file *f = find_file(name);
    if (!f) {
        print("No such file: ");
        print(name);
        print("\n");
        return;
    }
    f->used = 0;
    f->size = 0; if (fs_ready) fs_sync();
    print("Removed ");
    print(name);
    print("\n");
}

// Persistent layer: pack ramdisk into
// 18 disk sectors, magic NXS1 header.
extern int ata_read(unsigned int lba,
    void *buf, int n);
extern int ata_write(unsigned int lba,
    void *buf, int n);
#define DISK_SECTORS 18
static unsigned char disk_buf[512 * 18];

int fs_sync(void)
{
    int i, j, off;
    for (i = 0; i < 512 * 18; i++)
        disk_buf[i] = 0;
    disk_buf[0] = 'N'; disk_buf[1] = 'X';
    disk_buf[2] = 'S'; disk_buf[3] = '1';
    for (i = 0; i < MAX_FILES; i++) {
        off = 512 + i * 544;
        if (!files[i].used) continue;
        disk_buf[off] = 1;
        disk_buf[off + 1] =
            (unsigned char)files[i].size;
        disk_buf[off + 2] =
            (unsigned char)(files[i].size >> 8);
        for (j = 0; j < NAME_MAX; j++)
            disk_buf[off + 8 + j] =
                files[i].name[j];
        for (j = 0; j < DATA_MAX; j++)
            disk_buf[off + 32 + j] =
                files[i].data[j];
    }
    return ata_write(0, disk_buf,
                     DISK_SECTORS);
}

int fs_load(void)
{
    int i, j, off, count = 0;
    if (!ata_read(0, disk_buf,
                  DISK_SECTORS))
        return 0;
    if (disk_buf[0] != 'N' ||
        disk_buf[1] != 'X' ||
        disk_buf[2] != 'S' ||
        disk_buf[3] != '1')
        return 0;
    for (i = 0; i < MAX_FILES; i++) {
        off = 512 + i * 544;
        files[i].used = disk_buf[off];
        files[i].size = disk_buf[off + 1] |
            (disk_buf[off + 2] << 8);
        for (j = 0; j < NAME_MAX; j++)
            files[i].name[j] =
                disk_buf[off + 8 + j];
        for (j = 0; j < DATA_MAX; j++)
            files[i].data[j] =
                disk_buf[off + 32 + j];
        if (files[i].used) count++;
    }
    print("Disk fs loaded: ");
    print_int(count);
    print(" files.\n");
    return 1;
}
