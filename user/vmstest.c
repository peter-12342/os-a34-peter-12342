
#include "kernel/types.h"
#include "kernel/riscv.h"
#include "kernel/vmstat.h"
#include "user/user.h"

static void
printstats(struct vmstat *st)
{
  printf("sz:        %lu bytes\n", st->sz);
  printf("resident:  %lu pages\n", st->resident);
  printf("lazy:      %lu pages\n", st->lazy);
  printf("ptpages:   %lu pages\n", st->ptpages);
  printf("freepages: %lu pages\n", st->freepages);
}

int
main(void)
{
  struct vmstat before, after, touched;
  volatile char *mem;

  if(vmstat(&before) < 0){
    printf("vmstat failed\n");
    exit(1);
  }

  printf("Initial statistics:\n");
  printstats(&before);

  if(before.resident + before.lazy !=
     PGROUNDUP(before.sz) / PGSIZE){
    printf("FAIL: page count mismatch\n");
    exit(1);
  }

  mem = (volatile char *)sbrklazy(2 * PGSIZE);
  if((char *)mem == SBRK_ERROR){
    printf("FAIL: sbrklazy\n");
    exit(1);
  }

  if(vmstat(&after) < 0){
    printf("FAIL: second vmstat\n");
    exit(1);
  }

  printf("\nAfter lazy allocation:\n");
  printstats(&after);

  if(after.resident + after.lazy !=
     PGROUNDUP(after.sz) / PGSIZE){
    printf("FAIL: page count mismatch\n");
    exit(1);
  }

  mem[PGSIZE] = 42;

  if(vmstat(&touched) < 0){
    printf("FAIL: third vmstat\n");
    exit(1);
  }

  printf("\nAfter touching a lazy page:\n");
  printstats(&touched);

  if(touched.resident + touched.lazy !=
     PGROUNDUP(touched.sz) / PGSIZE){
    printf("FAIL: page count mismatch\n");
    exit(1);
  }

  if(vmstat((struct vmstat *)-1) != -1){
    printf("FAIL: invalid pointer accepted\n");
    exit(1);
  }

  printf("\nAll basic vmstat tests passed\n");
  exit(0);
}

