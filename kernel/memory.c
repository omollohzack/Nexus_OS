// Nexus OS memory - Lordgrim Labs
// Physical frames tracked in a bitmap,
// plus a first-fit heap for kmalloc.
// Heap lives at 2 MB, frames above it.

typedef unsigned char u8;
typedef unsigned int u32;

extern void print(const char *s);
extern void print_int(int n);

#define FRAME_SIZE 4096
#define FRAME_COUNT 16384
#define HEAP_START 0x200000
#define HEAP_SIZE 0x100000

static u8 frame_bitmap[FRAME_COUNT / 8];
static u32 frames_used = 0;

static void frame_set(u32 frame)
{
    frame_bitmap[frame / 8] |=
        1 << (frame % 8);
}

static int frame_test(u32 frame)
{
    return frame_bitmap[frame / 8] &
        (1 << (frame % 8));
}

u32 frame_alloc(void)
{
    u32 i;
    for (i = 768; i < FRAME_COUNT; i++) {
        if (!frame_test(i)) {
            frame_set(i);
            frames_used++;
            return i * FRAME_SIZE;
        }
    }
    return 0;
}

struct block {
    u32 size;
    int free;
    struct block *next;
};

static struct block *heap_head = 0;
static u32 heap_used = 0;

void memory_init(void)
{
    u32 i;
    for (i = 0; i < FRAME_COUNT / 8; i++)
        frame_bitmap[i] = 0;
    for (i = 0; i < 768; i++)
        frame_set(i);
    frames_used = 768;
    heap_head = (struct block *)HEAP_START;
    heap_head->size = HEAP_SIZE -
        sizeof(struct block);
    heap_head->free = 1;
    heap_head->next = 0;
    heap_used = 0;
    print("Memory live: bitmap + heap.\n");
}

void *kmalloc(u32 size)
{
    struct block *b = heap_head;
    size = (size + 7) & ~7;
    while (b) {
        if (b->free && b->size >= size) {
            if (b->size > size + 32) {
                struct block *n =
                    (struct block *)
                    ((u8 *)b +
                     sizeof(struct block) +
                     size);
                n->size = b->size - size -
                    sizeof(struct block);
                n->free = 1;
                n->next = b->next;
                b->next = n;
                b->size = size;
            }
            b->free = 0;
            heap_used += b->size;
            return (u8 *)b +
                sizeof(struct block);
        }
        b = b->next;
    }
    return 0;
}

void kfree(void *ptr)
{
    struct block *b;
    if (!ptr) return;
    b = (struct block *)
        ((u8 *)ptr - sizeof(struct block));
    b->free = 1;
    heap_used -= b->size;
    if (b->next && b->next->free) {
        b->size += sizeof(struct block) +
            b->next->size;
        b->next = b->next->next;
    }
}

void memory_report(void)
{
    void *test = kmalloc(256);
    print("Frames used: ");
    print_int((int)frames_used);
    print(" / ");
    print_int(FRAME_COUNT);
    print(" (4K each)\n");
    print("Heap used: ");
    print_int((int)heap_used);
    print(" / ");
    print_int(HEAP_SIZE);
    print(" bytes\n");
    print("kmalloc test: ");
    print(test ? "ok\n" : "FAILED\n");
    kfree(test);
}
