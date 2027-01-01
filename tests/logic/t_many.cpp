// Logic test: folders with many files (the list used to stop at 300 items).
#include <stdio.h>
#include <strings.h>
#include <stdlib.h>
#define stricmp strcasecmp
#define main ec_main
#include "ec_check.cpp"
#undef main
#undef fopen
#undef remove
#undef mkdir
#undef rmdir

static u16 fakeVid[80*25];
static int failures = 0;
static void check(const char *what, int ok) { printf("%-64s %s\n", what, ok ? "ok" : "*** FAILED ***"); if (!ok) failures++; }

int main() {
  system("rm -rf /tmp/fakehost && mkdir -p /tmp/fakehost/DIRB /tmp/fakehost/DIRA");
  // 1500 files in a scrambled creation order, plus two folders
  system("for i in $(seq 1 1500); do : > /tmp/fakehost/F$(( (i * 7919) % 1500 + 1 )).TXT; done");
  Rx = (uint8_t *)malloc(RX_SIZE);
  Left.items = (Item *)malloc(MAX_ITEMS * sizeof(Item));
  Right.items = (Item *)malloc(MAX_ITEMS * sizeof(Item));
  TmpItems = (Item *)malloc(MAX_ITEMS * sizeof(Item));
  TreeBuf = (uint8_t *)malloc(TREE_BUF_SIZE);
  CrcBuf = (uint8_t *)malloc(4096);
  Vid = fakeVid;
  Sock = TcpSocketMgr::getSocket();
  Connected = 1;
  strcpy(HostName, "fake");

  Left.remote = 1;
  strcpy(Left.path, "\\");
  int rc = fetchRemoteList(Left.path, &Left);
  check("1502 entries are all listed (was cut at 300)", rc == 0 && Left.count == 1502 && !Left.truncated);
  int sorted = 1;
  for (int i = 1; i < Left.count; i++) if (!itemLess(&Left.items[i-1], &Left.items[i])) sorted = 0;
  check("sorted: folders first, then by name, no duplicates", sorted && Left.items[0].isDir && Left.items[1].isDir && !Left.items[2].isDir);
  check("first and last names", !strcmp(Left.items[0].name, "DIRA") && !strcmp(Left.items[Left.count-1].name, "F999.TXT"));

  // The limit itself: more than MAX_ITEMS is cut and says so
  system("for i in $(seq 1501 2100); do : > /tmp/fakehost/G$i.TXT; done");
  rc = fetchRemoteList(Left.path, &Left);
  check("2102 entries: the first 2000 are kept and 'truncated' is set", rc == 0 && Left.count == MAX_ITEMS && Left.truncated);
  int ok = 1;
  for (int i = 1; i < Left.count; i++) if (!itemLess(&Left.items[i-1], &Left.items[i])) ok = 0;
  check("the kept part is sorted too", ok);
  system("rm -rf /tmp/fakehost");
  printf("%d failure(s)\n", failures);
  return failures;
}
