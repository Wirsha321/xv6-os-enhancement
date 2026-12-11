// Physical memory allocator, for user processes,
// kernel stacks, page-table pages,
// and pipe buffers. Allocates whole 4096-byte pages.

#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"

void freerange(void *pa_start, void *pa_end);

extern char end[]; // first address after kernel.
                   // defined by kernel.ld.

struct run {
  struct run *next;
};

struct {
  struct spinlock lock;
  struct run *freelist;
} kmem;

// Copy-on-Write reference counting.
#define NPAGE ((PHYSTOP - KERNBASE) / PGSIZE)

static int refcnt[NPAGE];

static struct {
  struct spinlock lock;
} ref;

void
kinit()
{
  initlock(&kmem.lock, "kmem");
  initlock(&ref.lock, "ref");
  freerange(end, (void *)PHYSTOP);
}

void
freerange(void *pa_start, void *pa_end)
{
  char *p;
  p = (char *)PGROUNDUP((uint64)pa_start);
  for (; p + PGSIZE <= (char *)pa_end; p += PGSIZE) {
    refcnt[((uint64)p - KERNBASE) / PGSIZE] = 1;
    kfree(p);
  }
}

// Increase the reference count of a shared physical page.
void
krefinc(uint64 pa)
{
  if (pa % PGSIZE != 0 || pa < KERNBASE || pa >= PHYSTOP)
    panic("krefinc");

  uint index = (pa - KERNBASE) / PGSIZE;

  acquire(&ref.lock);
  if (refcnt[index] < 1)
    panic("krefinc ref");
  refcnt[index]++;
  release(&ref.lock);
}

// Free the page of physical memory pointed at by pa,
// which normally should have been returned by a
// call to kalloc().  (The exception is when
// initializing the allocator; see kinit above.)
void
kfree(void *pa)
{
  struct run *r;

  if (((uint64)pa % PGSIZE) != 0 || (char *)pa < end || (uint64)pa >= PHYSTOP)
    panic("kfree");

  uint index = ((uint64)pa - KERNBASE) / PGSIZE;

  acquire(&ref.lock);
  if (refcnt[index] < 1)
    panic("kfree ref");
  refcnt[index]--;
  if (refcnt[index] > 0) {
    release(&ref.lock);
    return;
  }
  release(&ref.lock);

  // Fill with junk only when the page is truly free.
  memset(pa, 1, PGSIZE);

  r = (struct run *)pa;

  acquire(&kmem.lock);
  r->next = kmem.freelist;
  kmem.freelist = r;
  release(&kmem.lock);
}

// Allocate one 4096-byte page of physical memory.
// Returns a pointer that the kernel can use.
// Returns 0 if the memory cannot be allocated.
void *
kalloc(void)
{
  struct run *r;

  acquire(&kmem.lock);
  r = kmem.freelist;
  if (r)
    kmem.freelist = r->next;
  release(&kmem.lock);

  if (r) {
    uint index = ((uint64)r - KERNBASE) / PGSIZE;
    acquire(&ref.lock);
    refcnt[index] = 1;
    release(&ref.lock);

    memset((char *)r, 5, PGSIZE); // fill with junk
  }
  return (void *)r;
}

// Return the amount of free physical memory in bytes.
uint64
freemem(void)
{
  struct run *r;
  uint64 pages = 0;

  acquire(&kmem.lock);
  for (r = kmem.freelist; r != 0; r = r->next)
    pages++;
  release(&kmem.lock);

  return pages * PGSIZE;
}
