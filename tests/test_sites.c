/* Maps a real engine file (never executed) and resolves every site the mod uses.
   usage: test_sites.exe <cnc3game.dat> [more engine files...] */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../source/sites.h"
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)

static BYTE *map(const char *path, IMAGE_NT_HEADERS32 **headers) {
 FILE *f = fopen(path, "rb"); if (!f) return NULL;
 fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f);
 BYTE *raw = malloc((size_t)n); if (!raw || fread(raw, 1, (size_t)n, f) != (size_t)n) { fclose(f); return NULL; }
 fclose(f);
 IMAGE_NT_HEADERS32 *nt = (void *)(raw + ((IMAGE_DOS_HEADER *)raw)->e_lfanew);
 BYTE *image = VirtualAlloc(NULL, nt->OptionalHeader.SizeOfImage, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
 if (!image) return NULL;
 memcpy(image, raw, nt->OptionalHeader.SizeOfHeaders);
 IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
 for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++)
  if (s[i].PointerToRawData + s[i].SizeOfRawData <= (unsigned long)n && s[i].VirtualAddress + s[i].SizeOfRawData <= nt->OptionalHeader.SizeOfImage)
   memcpy(image + s[i].VirtualAddress, raw + s[i].PointerToRawData, s[i].SizeOfRawData);
 free(raw);
 *headers = (void *)(image + ((IMAGE_DOS_HEADER *)image)->e_lfanew);
 return image;
}

typedef struct { DWORD stamp; uintptr_t corners, display, manager, radar_update, viewbox, slot, parse, call0, gadget, get_number, set_variable; } Known;
/* RVAs, from the static analysis of each build (the gadget vtable is a preferred-base address). */
static const Known known[] = {
 {0x501755e8, 0xa5f8f, 0x8090d0, 0x8129dc, 0x5b1eb1, 0x5c768b, 0x7005c8, 0x5c1879, 0x5c19fb, 0xaff914, 0x5a6105, 0x452829}, /* 1.9 */
 {0x67b6063a, 0x46a596, 0x7eabc8, 0x7f97ac, 0x38f18e, 0x3a4d47, 0x6bf004, 0x39eaab, 0x39ec2d, 0xabe34c, 0x3833ea, 0x4ccea1}, /* 1.10 */
};

int main(int argc, char **argv) {
 setvbuf(stdout, NULL, _IONBF, 0);
 CHECK(argc >= 2);
 int checked = 0;
 for (int a = 1; a < argc; a++) {
  IMAGE_NT_HEADERS32 *nt; BYTE *image = map(argv[a], &nt); CHECK(image != NULL);
  const char *why = "";
  int ok = mr_sites_resolve(image, &why);
  DWORD stamp = nt->FileHeader.TimeDateStamp;
  const Known *k = NULL;
  for (unsigned i = 0; i < sizeof(known) / sizeof(*known); i++) if (known[i].stamp == stamp) k = &known[i];
  printf("%s (stamp %08lx): %s\n", argv[a], (unsigned long)stamp, ok ? "all sites resolved" : why);
  if (!k) { CHECK(!ok || mr_sites.corners); VirtualFree(image, 0, MEM_RELEASE); continue; }
  CHECK(ok);
  MRSites copy = mr_sites; const MRSites *s = &copy; /* a refused resolve zeroes mr_sites */
#define RVA(p) ((uintptr_t)((BYTE *)(p) - image))
  CHECK(RVA(s->corners) == k->corners && RVA(s->display) == k->display && RVA(s->manager) == k->manager);
  CHECK(RVA(s->radar_update) == k->radar_update && RVA(s->viewbox) == k->viewbox && RVA(s->viewbox_slot) == k->slot);
  CHECK(RVA(s->parse) == k->parse && RVA(s->parse_calls[0]) == k->call0 && s->gadget_vtable == k->gadget);
  CHECK(RVA(s->get_number) == k->get_number && RVA(s->set_variable) == k->set_variable);
  for (unsigned i = 0; i < 6; i++) CHECK(s->parse_calls[i][0] == 0xe8);
  /* A changed instruction in a signature: refuse, and say which site. */
  BYTE *corners = s->corners;
  corners[6] ^= 0xff;
  CHECK(!mr_sites_resolve(image, &why) && strstr(why, "projection") && mr_sites.corners == NULL);
  corners[6] ^= 0xff;
  /* A second copy of a signature makes it ambiguous: refuse. */
  BYTE *parse = s->parse, saved[64], *spare = parse - 0x2000;
  memcpy(saved, spare, 64); memcpy(spare, parse, 64);
  CHECK(!mr_sites_resolve(image, &why) && strstr(why, "parser"));
  memcpy(spare, saved, 64);
  /* A seventh caller of the parser: refuse. */
  BYTE call[5] = {0xe8}; int32_t rel = (int32_t)(parse - (spare + 5)); memcpy(call + 1, &rel, 4);
  memcpy(saved, spare, 5); memcpy(spare, call, 5);
  CHECK(!mr_sites_resolve(image, &why) && strstr(why, "six"));
  memcpy(spare, saved, 5);
  CHECK(mr_sites_resolve(image, &why));
  checked++;
  VirtualFree(image, 0, MEM_RELEASE);
 }
 CHECK(checked > 0);
 printf("PASS: every engine site resolved by its instructions in %d known build(s); a changed instruction, an ambiguous match and an extra caller are refused. No game used.\n", checked);
 return 0;
}
