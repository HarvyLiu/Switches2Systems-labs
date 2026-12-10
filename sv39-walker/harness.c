/*
 * harness.c: runs your sv39_walk (walk.c) on a test file (given code). It is
 * Part 22's harness with Sv39's sizes: 8-byte PTEs, 64-bit VAs, 56-bit PAs
 * and three levels.
 *
 *   ./walker FILE.sv39             print one line per access
 *   ./walker FILE.sv39 FILE.out    compare those lines with FILE.out
 *
 * A .sv39 file (text; '#' starts a comment; numbers are hex without 0x):
 *   sv39 1                        the format's version
 *   satp 8000000000087fff         MODE 8 (Sv39), ASID 0, root table PPN 0x87fff
 *   mode S sum 0 mxr 0 ad hw      the privilege (U or S), SUM, MXR, and the
 *                                 A/D scheme: hw (the walk sets them) or svade
 *   ram 00000080000000 00000008000000
 *                                 (optional) the memory the tables may be in:
 *                                 a PTE read outside it fails (step 2)
 *   dword 00000087fff7f8 0000000021fe6c01
 *                                 one 8-byte PTE of memory; others read 0
 *   access X 0000003ffffff000     one access: R load, W store, X fetch
 *
 * The line for an access is one of
 *   X 0000003ffffff000 ok 00000080006000 L0           a 4 KiB page (level 0)
 *   R 0000000080200000 ok 00000080200000 L1 mega      a 2 MiB megapage
 *   R 0000000040000000 ok 00000080000000 L2 giga      a 1 GiB gigapage
 *   R 0000000000001234 ok 00000000001234 bare         satp MODE = 0
 *   X 0000003ffffff000 ok 00000080006000 L0 ad 00000087f9aff8 000000002000180b>000000002000184b
 *                                                     and the A/D write: where, old>new
 *   W 0000003ffffff000 fault 15 step8 W               the cause, the step, the reason
 * The PA has 14 hex digits (56 bits). The harness works out the level from
 * how many PTEs your walk read (one: a gigapage at level 2; two: a megapage
 * at level 1; three: level 0; none: Bare), and the ad part from your
 * pte_write calls. The writes stay in memory, so later accesses see them,
 * as on hardware.
 *
 * Comparing, a line counts as right when everything but the reason word
 * matches: the cause, the step, the PA, the level and the A/D write are
 * graded, and a different reason only gets a note. The exit status is 0 if
 * every line is right, 1 if not, 2 if a file cannot be read.
 */
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "walk.h"

#define MAX_DWORDS 4096
#define MAX_ACCESSES 1024
#define MAX_LINE 256
#define PA_LIMIT (1ull << 56) /* a PA has 56 bits */

/* ---------------------------------------------------------------- memory */

static struct {
  uint64_t addr;
  uint64_t value;
} dwords[MAX_DWORDS];
static int ndwords;
static bool has_ram;
static uint64_t ram_base, ram_size;

/* What the walk of one access did, for its output line. */
static int reads;
static int writes;
static uint64_t write_addr;
static uint64_t write_old, write_new;
static int fault_step;
static char fault_reason[32];
static bool faulted;

static int find_dword(uint64_t addr) {
  for (int i = 0; i < ndwords; i++)
    if (dwords[i].addr == addr) return i;
  return -1;
}

static bool in_ram(uint64_t pa) {
  return !has_ram || (pa >= ram_base && pa - ram_base < ram_size && ram_size - (pa - ram_base) >= 8);
}

bool pte_read(uint64_t pa, uint64_t *pte) {
  reads++;
  if (pa % 8 != 0 || pa >= PA_LIMIT) {
    fprintf(stderr, "walker: pte_read(0x%014" PRIx64 "): a PTE address is a multiple of 8 below 2^56\n", pa);
    exit(2);
  }
  if (!in_ram(pa)) return false;
  int i = find_dword(pa);
  *pte = i >= 0 ? dwords[i].value : 0;
  return true;
}

void pte_write(uint64_t pa, uint64_t pte) {
  uint64_t old = 0;
  if (!pte_read(pa, &old)) {
    fprintf(stderr, "walker: pte_write(0x%014" PRIx64 "): outside the memory\n", pa);
    exit(2);
  }
  reads--; /* that read was the harness's own, not the walk's */
  int i = find_dword(pa);
  if (i < 0) {
    if (ndwords == MAX_DWORDS) {
      fprintf(stderr, "walker: too many dwords\n");
      exit(2);
    }
    i = ndwords++;
    dwords[i].addr = pa;
  }
  dwords[i].value = pte;
  writes++;
  write_addr = pa;
  write_old = old;
  write_new = pte;
}

int walk_fault(int cause, int step, const char *reason) {
  faulted = true;
  fault_step = step;
  snprintf(fault_reason, sizeof fault_reason, "%s", reason != NULL ? reason : "?");
  return cause;
}

/* ---------------------------------------------------------------- the file */

static struct walk_in in;
static struct {
  char access;
  uint64_t va;
} accesses[MAX_ACCESSES];
static int naccesses;

static int bad_line(const char *file, int n, const char *why) {
  fprintf(stderr, "walker: %s line %d: %s\n", file, n, why);
  return -1;
}

/* A hex number (at most 16 digits) at most max into *v; -1 if it is not one. */
static int parse_hex(const char *s, uint64_t max, uint64_t *v) {
  if (s == NULL || *s == '\0' || strlen(s) > 16) return -1;
  for (const char *p = s; *p; p++)
    if (!strchr("0123456789abcdefABCDEF", *p)) return -1;
  *v = strtoull(s, NULL, 16);
  return *v <= max ? 0 : -1;
}

static int read_case(const char *file) {
  FILE *f = fopen(file, "r");
  if (f == NULL) {
    perror(file);
    return -1;
  }
  char line[MAX_LINE];
  int n = 0, version = 0, satp = 0, rc = 0;
  while (rc == 0 && fgets(line, sizeof line, f) != NULL) {
    n++;
    char *hash = strchr(line, '#');
    if (hash != NULL) *hash = '\0';
    char *tok[8];
    int nt = 0;
    for (char *t = strtok(line, " \t\r\n"); t != NULL && nt < 8; t = strtok(NULL, " \t\r\n")) tok[nt++] = t;
    if (nt == 0) continue;
    uint64_t a = 0, b = 0;
    if (strcmp(tok[0], "sv39") == 0) {
      if (nt != 2 || strcmp(tok[1], "1") != 0) rc = bad_line(file, n, "only format version 1 is known");
      version = 1;
    } else if (strcmp(tok[0], "satp") == 0) {
      if (nt != 2 || parse_hex(tok[1], UINT64_MAX, &a) != 0) rc = bad_line(file, n, "satp needs one 64-bit hex number");
      else if ((a >> 60) != 0 && (a >> 60) != 8) rc = bad_line(file, n, "satp MODE must be 0 (Bare) or 8 (Sv39)");
      in.satp = a;
      satp = 1;
    } else if (strcmp(tok[0], "mode") == 0) {
      if (nt < 2 || (strcmp(tok[1], "U") != 0 && strcmp(tok[1], "S") != 0)) {
        rc = bad_line(file, n, "mode must be U or S");
        break;
      }
      in.priv = tok[1][0];
      for (int k = 2; k < nt && rc == 0; k += 2) {
        if (k + 1 >= nt) rc = bad_line(file, n, "a mode field without a value");
        else if (strcmp(tok[k], "sum") == 0) in.sum = strcmp(tok[k + 1], "1") == 0;
        else if (strcmp(tok[k], "mxr") == 0) in.mxr = strcmp(tok[k + 1], "1") == 0;
        else if (strcmp(tok[k], "ad") == 0 && strcmp(tok[k + 1], "hw") == 0) in.ad_hw = true;
        else if (strcmp(tok[k], "ad") == 0 && strcmp(tok[k + 1], "svade") == 0) in.ad_hw = false;
        else rc = bad_line(file, n, "unknown mode field");
      }
    } else if (strcmp(tok[0], "ram") == 0) {
      if (nt != 3 || parse_hex(tok[1], PA_LIMIT - 1, &a) != 0 || parse_hex(tok[2], PA_LIMIT, &b) != 0)
        rc = bad_line(file, n, "ram needs a base and a size");
      has_ram = true;
      ram_base = a;
      ram_size = b;
    } else if (strcmp(tok[0], "dword") == 0) {
      if (nt != 3 || parse_hex(tok[1], PA_LIMIT - 1, &a) != 0 || a % 8 != 0 || parse_hex(tok[2], UINT64_MAX, &b) != 0)
        rc = bad_line(file, n, "dword needs an address (a multiple of 8) and a 64-bit value");
      else if (ndwords == MAX_DWORDS) rc = bad_line(file, n, "too many dwords");
      else {
        dwords[ndwords].addr = a;
        dwords[ndwords].value = b;
        ndwords++;
      }
    } else if (strcmp(tok[0], "access") == 0) {
      if (nt != 3 || strlen(tok[1]) != 1 || !strchr("RWX", tok[1][0]) || parse_hex(tok[2], UINT64_MAX, &a) != 0)
        rc = bad_line(file, n, "access needs R, W or X and a 64-bit VA");
      else if (naccesses == MAX_ACCESSES) rc = bad_line(file, n, "too many accesses");
      else {
        accesses[naccesses].access = tok[1][0];
        accesses[naccesses].va = a;
        naccesses++;
      }
    } else {
      rc = bad_line(file, n, "unknown directive");
    }
  }
  fclose(f);
  if (rc == 0 && !version) rc = bad_line(file, n, "no \"sv39 1\" line");
  if (rc == 0 && !satp) rc = bad_line(file, n, "no satp line");
  return rc;
}

/* ---------------------------------------------------------------- running */

/* Run access i through sv39_walk, and write its line into out. */
static void run_access(int i, char *out, size_t size) {
  reads = writes = 0;
  faulted = false;
  uint64_t pa = 0xdeadbeefull;
  char access = accesses[i].access;
  uint64_t va = accesses[i].va;
  int cause = sv39_walk(&in, va, access, &pa);
  int k = snprintf(out, size, "%c %016" PRIx64 " ", access, va);
  if (cause != 0) {
    if (!faulted) snprintf(out + k, size - (size_t)k, "fault %d step? ?", cause);
    else snprintf(out + k, size - (size_t)k, "fault %d step%d %s", cause, fault_step, fault_reason);
    return;
  }
  const char *level = reads == 0 ? "bare" : reads == 1 ? "L2 giga" : reads == 2 ? "L1 mega" : reads == 3 ? "L0" : "L?";
  k += snprintf(out + k, size - (size_t)k, "ok %014" PRIx64 " %s", pa, level);
  if (writes == 1)
    snprintf(out + k, size - (size_t)k, " ad %014" PRIx64 " %016" PRIx64 ">%016" PRIx64, write_addr, write_old, write_new);
  else if (writes > 1)
    snprintf(out + k, size - (size_t)k, " ad (%d writes)", writes);
}

/* The line without its last word if it is a fault: what is graded. */
static void graded(const char *line, char *out, size_t size) {
  snprintf(out, size, "%s", line);
  if (strstr(out, " fault ") != NULL) {
    char *sp = strrchr(out, ' ');
    if (sp != NULL) *sp = '\0';
  }
}

int main(int argc, char *argv[]) {
  if (argc != 2 && argc != 3) {
    fprintf(stderr, "usage: ./walker FILE.sv39 [FILE.out]\n");
    return 2;
  }
  in.ad_hw = true;
  in.priv = 'U';
  if (read_case(argv[1]) != 0) return 2;

  if (argc == 2) {
    char got[MAX_LINE];
    for (int i = 0; i < naccesses; i++) {
      run_access(i, got, sizeof got);
      printf("%s\n", got);
    }
    return 0;
  }

  FILE *f = fopen(argv[2], "r");
  if (f == NULL) {
    perror(argv[2]);
    return 2;
  }
  int wrong = 0, notes = 0;
  char want[MAX_LINE], got[MAX_LINE], gw[MAX_LINE], gg[MAX_LINE];
  for (int i = 0; i < naccesses; i++) {
    if (fgets(want, sizeof want, f) == NULL) {
      fprintf(stderr, "walker: %s has fewer lines than %s has accesses\n", argv[2], argv[1]);
      fclose(f);
      return 2;
    }
    want[strcspn(want, "\r\n")] = '\0';
    run_access(i, got, sizeof got);
    if (strcmp(got, want) == 0) continue;
    graded(got, gg, sizeof gg);
    graded(want, gw, sizeof gw);
    if (strcmp(gg, gw) == 0) {
      if (notes++ < 3) printf("note: access %d of %d: the reason differs: got \"%s\", want \"%s\"\n", i + 1, naccesses, got, want);
      continue;
    }
    if (wrong++ < 5) printf("access %d of %d: got \"%s\", want \"%s\"\n", i + 1, naccesses, got, want);
  }
  fclose(f);
  if (wrong > 5) printf("(and %d more)\n", wrong - 5);
  if (wrong == 0) printf("all %d accesses right\n", naccesses);
  return wrong == 0 ? 0 : 1;
}
