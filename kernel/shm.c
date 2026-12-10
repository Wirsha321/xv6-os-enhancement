#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"

#define NSHM 4

struct shm_segment {
  int used;
  int key;
  uint64 pa;
  int nattch;
  int ever_attached;
};

static struct {
  struct spinlock lock;
  struct shm_segment seg[NSHM];
} shm_table;

void
shminit(void)
{
  initlock(&shm_table.lock, "shm");
  memset(shm_table.seg, 0, sizeof(shm_table.seg));
}

int
kshmget(int key)
{
  int i;
  uint64 pa;

  acquire(&shm_table.lock);

  for (i = 0; i < NSHM; i++) {
    if (shm_table.seg[i].used && shm_table.seg[i].key == key) {
      release(&shm_table.lock);
      return i;
    }
  }

  for (i = 0; i < NSHM; i++) {
    if (!shm_table.seg[i].used)
      break;
  }

  if (i == NSHM) {
    release(&shm_table.lock);
    return -1;
  }

  pa = (uint64)kalloc();
  if (pa == 0) {
    release(&shm_table.lock);
    return -1;
  }

  memset((void *)pa, 0, PGSIZE);

  shm_table.seg[i].used = 1;
  shm_table.seg[i].key = key;
  shm_table.seg[i].pa = pa;
  shm_table.seg[i].nattch = 0;
  shm_table.seg[i].ever_attached = 0;

  release(&shm_table.lock);
  return i;
}

uint64
kshmat(int id)
{
  int i;
  uint64 va;
  struct proc *p = myproc();

  if (id < 0 || id >= NSHM)
    return (uint64)-1;

  acquire(&shm_table.lock);

  if (!shm_table.seg[id].used) {
    release(&shm_table.lock);
    return (uint64)-1;
  }

  if (p->nshm >= MAXSHM) {
    release(&shm_table.lock);
    return (uint64)-1;
  }

  for (i = 0; i < MAXSHM; i++) {
    va = SHMBASE + (uint64)i * PGSIZE;
    pte_t *pte = walk(p->pagetable, va, 0);
    if (pte == 0 || (*pte & PTE_V) == 0)
      break;
  }

  if (i == MAXSHM) {
    release(&shm_table.lock);
    return (uint64)-1;
  }

  va = SHMBASE + (uint64)i * PGSIZE;

  krefinc(shm_table.seg[id].pa);

  if (mappages(p->pagetable, va, PGSIZE,
               shm_table.seg[id].pa,
               PTE_U | PTE_R | PTE_W | PTE_SHM) != 0) {
    kfree((void *)shm_table.seg[id].pa);
    release(&shm_table.lock);
    return (uint64)-1;
  }

  p->shm[p->nshm].id = id;
  p->shm[p->nshm].va = va;
  p->nshm++;

  shm_table.seg[id].nattch++;
  shm_table.seg[id].ever_attached = 1;

  release(&shm_table.lock);
  return va;
}

int
kshmdt(uint64 addr)
{
  int i, id;
  struct proc *p = myproc();

  if (addr % PGSIZE != 0)
    return -1;

  acquire(&shm_table.lock);

  for (i = 0; i < p->nshm; i++) {
    if (p->shm[i].va == addr)
      break;
  }

  if (i == p->nshm) {
    release(&shm_table.lock);
    return -1;
  }

  id = p->shm[i].id;

  uvmunmap(p->pagetable, addr, 1, 1);

  if (id >= 0 && id < NSHM && shm_table.seg[id].used) {
    shm_table.seg[id].nattch--;

    if (shm_table.seg[id].nattch == 0 &&
        shm_table.seg[id].ever_attached) {
      kfree((void *)shm_table.seg[id].pa);
      memset(&shm_table.seg[id], 0,
             sizeof(shm_table.seg[id]));
    }
  }

  for (; i < p->nshm - 1; i++)
    p->shm[i] = p->shm[i + 1];

  p->nshm--;
  memset(&p->shm[p->nshm], 0, sizeof(p->shm[0]));

  release(&shm_table.lock);
  return 0;
}

void
shmcleanup(struct proc *p)
{
  int i, id;

  while (p->nshm > 0) {
    i = p->nshm - 1;
    id = p->shm[i].id;

    acquire(&shm_table.lock);

    uvmunmap(p->pagetable, p->shm[i].va, 1, 1);

    if (id >= 0 && id < NSHM && shm_table.seg[id].used) {
      shm_table.seg[id].nattch--;

      if (shm_table.seg[id].nattch == 0 &&
          shm_table.seg[id].ever_attached) {
        kfree((void *)shm_table.seg[id].pa);
        memset(&shm_table.seg[id], 0,
               sizeof(shm_table.seg[id]));
      }
    }

    memset(&p->shm[i], 0, sizeof(p->shm[i]));
    p->nshm--;

    release(&shm_table.lock);
  }
}

int
shmfork(struct proc *parent, struct proc *child)
{
  int i, id;
  uint64 va, pa;
  pte_t *pte;
  uint flags;

  for (i = 0; i < parent->nshm; i++) {
    id = parent->shm[i].id;
    va = parent->shm[i].va;

    acquire(&shm_table.lock);

    if (id < 0 || id >= NSHM || !shm_table.seg[id].used) {
      release(&shm_table.lock);
      shmcleanup(child);
      return -1;
    }

    pte = walk(parent->pagetable, va, 0);
    if (pte == 0 || (*pte & PTE_V) == 0) {
      release(&shm_table.lock);
      shmcleanup(child);
      return -1;
    }

    pa = PTE2PA(*pte);
    flags = PTE_FLAGS(*pte);

    krefinc(pa);

    if (mappages(child->pagetable, va, PGSIZE, pa, flags) != 0) {
      kfree((void *)pa);
      release(&shm_table.lock);
      shmcleanup(child);
      return -1;
    }

    child->shm[child->nshm].id = id;
    child->shm[child->nshm].va = va;
    child->nshm++;

    shm_table.seg[id].nattch++;

    release(&shm_table.lock);
  }

  return 0;
}
