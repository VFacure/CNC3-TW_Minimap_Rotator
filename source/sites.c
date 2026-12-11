#include <windows.h>
#include <stdint.h>
#include <string.h>
#include "sites.h"

MRSites mr_sites;

/* Patterns taken from Tiberium Wars 1.9. ANY marks the bytes of operands that hold an absolute
   address or a call target, which move between builds. Each was checked to match exactly once
   in the 1.9 and the 1.10 code, at functions identical apart from those operands. */
#define ANY 0x100
/* corners: 1.9 RVA 0xa5f8f, 1.10 RVA 0x46a596; display global operand at +0x2f */
static const unsigned short sig_corners[] = {0x55,0x8b,0xec,0x83,0xec,0x20,0x57,0x33,0xff,0x39,0x7d,0x08,ANY,ANY,ANY,ANY,0x00,0x00,0x39,0x7d,0x0c,ANY,ANY,ANY,ANY,0x00,0x00,0x39,0x7d,0x14,ANY,ANY,ANY,ANY,0x00,0x00,0x39,0x7d,0x10,ANY,ANY,ANY,ANY,0x00,0x00,0x8b,0x0d,ANY};
/* The camera-manager loader that follows the helper: its first byte sits 0x229 bytes after the helper in
   TW 1.9/1.10 and KW 1.2/1.3, 0x246 in TW 1.7/1.8 and 0x24f in TW 1.3 to 1.6 and KW 1.1 (the helper's length
   differs). The camera-manager operand is at +0x15. */
static const unsigned short sig_corners_tail[] = {0x6a,0x32,0xb9,ANY,ANY,ANY,ANY,0xc6,0x05,ANY,ANY,ANY,ANY,0x01,0xe8,ANY,ANY,ANY,ANY,0x8b,0x0d,ANY,ANY,ANY,ANY,0x68,ANY,ANY,ANY,ANY,0xe8,ANY,ANY,ANY,ANY,0xc3};
/* radar_update: 1.9 RVA 0x5b1eb1, 1.10 RVA 0x38f18e */
static const unsigned short sig_radar_update[] = {0x55,0x8b,0xec,0x83,0xec,0x0c,0x56,0x8b,0xf1,0x57,0x8d,0x4e,0x48,0xe8,ANY,ANY,ANY,ANY,0x8b,0x0d,ANY,ANY,ANY,ANY,0xe8,ANY,ANY,ANY,ANY,0x8b,0xf8,0x85,0xff,0x0f,0x84,0x29,0x01,0x00,0x00,0x53,0x8d,0x45,0xff,0x50,0x8b,0xcf,0xe8,ANY};
/* viewbox: 1.9 RVA 0x5c768b, 1.10 RVA 0x3a4d47 */
static const unsigned short sig_viewbox[] = {0x55,0x8b,0xec,ANY,ANY,ANY,ANY,0x00,0x00,0x56,0x8b,0xf1,0x83,0x7e,0x0c,0x00,0x89,0x75,0xf8,0x75,0x35,0x6a,0x00,0x8d,0x45,0xcc,0x68,ANY,ANY,ANY,ANY,0x50,0xe8,ANY,ANY,ANY,ANY,0x8b,0x0d,ANY,ANY,ANY,ANY,0x83,0xc4,0x0c,0x50,0xe8};
/* parse: 1.9 RVA 0x5c1879, 1.10 RVA 0x39eaab */
static const unsigned short sig_parse[] = {0x55,0x8b,0xec,0x51,0x0f,0x57,0xc0,0x83,0x65,0xfc,0x00,0x57,0x8d,0x45,0xfc,0x50,0x68,ANY,ANY,ANY,ANY,0xff,0x75,0x08,0xf3,0x0f,0x11,0x06,0xf3,0x0f,0x11,0x46,0x04,0xe8,ANY,ANY,ANY,ANY,0x83,0xc4,0x0c,0x84,0xc0,0xbf,ANY,ANY,ANY,ANY};
/* get_number: 1.9 RVA 0x5a6105, 1.10 RVA 0x3833ea */
static const unsigned short sig_get_number[] = {0x8b,0x0d,ANY,ANY,ANY,ANY,0x85,0xc9,0x74,0x26,0x8b,0x44,0x24,0x04,0x8b,0x50,0x04,0x85,0xd2,0x75,0x05,0xba,ANY,ANY,ANY,ANY,0xff,0x74,0x24,0x08,0x8b,0x00};
/* set_variable: 1.9 RVA 0x452829, 1.10 RVA 0x4ccea1 */
static const unsigned short sig_set_variable[] = {0x55,0x8b,0xec,0x83,0xec,0x0c,0x33,0xc0,0x40,0x74,0x02,0xeb,0x05,0xe8,ANY,ANY,ANY,ANY,0x68,ANY,ANY,ANY,ANY,0xe8,ANY,ANY,ANY,ANY,0x59,0x89,0x45,0xfc};
/* gadget constructor: 1.9 RVA 0x5c13d5, 1.10 RVA 0x39e607; stores the vtable, imm32 at +13 */
static const unsigned short sig_gadget_ctor[] = {0x53,0x56,0x8b,0xf1,0x57,0x8d,0x8e,0x14,0x01,0x00,0x00,0xc7,0x06,ANY,ANY,ANY,ANY};
#define N(a) (sizeof(a) / sizeof(*(a)))

typedef struct { BYTE *start; SIZE_T size; } Range;

/* A range counts as readable when every memory region it spans is committed and readable. A running
   game's sections are not one region each: written .data pages turn from copy-on-write into private
   pages, and other hook DLLs re-protect code pages, so a section is many regions with mixed protections. */
static int readable(const void *p, SIZE_T n) {
 if (!p) return 0;
 uintptr_t a = (uintptr_t)p, end = a + n;
 if (end < a) return 0;
 do {
  MEMORY_BASIC_INFORMATION m;
  if (VirtualQuery((const void *)a, &m, sizeof(m)) != sizeof(m) || m.State != MEM_COMMIT) return 0;
  if ((m.Protect & (PAGE_GUARD | PAGE_NOACCESS)) || !(m.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY))) return 0;
  uintptr_t e = (uintptr_t)m.BaseAddress + m.RegionSize;
  if (e <= a) return 0;
  a = e;
 } while (a < end);
 return 1;
}
static int section(BYTE *base, IMAGE_NT_HEADERS32 *nt, const char *name, Range *out) {
 IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
 for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++) {
  if (strncmp((const char *)s[i].Name, name, IMAGE_SIZEOF_SHORT_NAME)) continue;
  SIZE_T size = s[i].Misc.VirtualSize ? s[i].Misc.VirtualSize : s[i].SizeOfRawData;
  if (s[i].VirtualAddress + size > nt->OptionalHeader.SizeOfImage) return 0;
  out->start = base + s[i].VirtualAddress; out->size = size;
  return readable(out->start, size);
 }
 return 0;
}
static int inside(const Range *r, const void *p, SIZE_T n) {
 return (const BYTE *)p >= r->start && n <= r->size && (SIZE_T)((const BYTE *)p - r->start) <= r->size - n;
}
static int match(const BYTE *at, const unsigned short *pattern, SIZE_T n) {
 for (SIZE_T i = 0; i < n; i++) if (pattern[i] < 0x100 && at[i] != pattern[i]) return 0;
 return 1;
}
/* The one place in .text where the pattern matches, or NULL if none or several. */
static BYTE *unique(const Range *text, const unsigned short *pattern, SIZE_T n) {
 BYTE *found = NULL;
 for (BYTE *p = text->start; p + n <= text->start + text->size; p++) {
  if (*p != pattern[0] || !match(p, pattern, n)) continue;
  if (found) return NULL;
  found = p;
 }
 return found;
}
static uintptr_t u32(const BYTE *p) { uintptr_t v; memcpy(&v, p, 4); return v; }

int mr_sites_resolve(BYTE *base, const char **why) {
 static const char *unused; if (!why) why = &unused;
 MRSites s; memset(&s, 0, sizeof(s)); memset(&mr_sites, 0, sizeof(mr_sites));
 *why = "unrecognised executable header (a patch before 1.9?)";
 /* The NT headers may sit anywhere in the first 64 KiB: the SecuROM-wrapped retail builds put them
    past 0xd00, the unwrapped ones at 0x120. */
 if (!readable(base, sizeof(IMAGE_DOS_HEADER))) return 0;
 IMAGE_DOS_HEADER *dos = (void *)base;
 if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew < 64 || dos->e_lfanew > 0x10000) return 0;
 IMAGE_NT_HEADERS32 *nt = (void *)(base + dos->e_lfanew);
 if (!readable(nt, sizeof(*nt)) ||
     !readable(IMAGE_FIRST_SECTION(nt), nt->FileHeader.NumberOfSections * sizeof(IMAGE_SECTION_HEADER))) return 0;
 if (nt->Signature != IMAGE_NT_SIGNATURE || nt->FileHeader.Machine != IMAGE_FILE_MACHINE_I386 ||
     nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC) return 0;
 uintptr_t delta = (uintptr_t)base - nt->OptionalHeader.ImageBase;
 Range text, rdata, data;
 *why = "missing .text, .rdata or .data";
 if (!section(base, nt, ".text", &text) || !section(base, nt, ".rdata", &rdata) || !section(base, nt, ".data", &data)) return 0;

 *why = "camera projection helper not found";
 if (!(s.corners = unique(&text, sig_corners, N(sig_corners))) || !inside(&text, s.corners, 0x33)) return 0;
 BYTE *loader = NULL;
 for (SIZE_T o = 0x100; o <= 0x400; o++) {
  BYTE *at = s.corners + o;
  if (!inside(&text, at, N(sig_corners_tail)) || !match(at, sig_corners_tail, N(sig_corners_tail))) continue;
  if (loader) return 0; /* ambiguous */
  loader = at;
 }
 if (!loader) return 0;
 s.display = (void **)(u32(s.corners + 0x2f) + delta);
 s.manager = (BYTE **)(u32(loader + 0x15) + delta);
 *why = "camera globals outside .data";
 if (!inside(&data, s.display, 4) || !inside(&data, s.manager, 4)) return 0;

 *why = "radar update not found";
 if (!(s.radar_update = unique(&text, sig_radar_update, N(sig_radar_update)))) return 0;
 *why = "radar view-box renderer not found";
 if (!(s.viewbox = unique(&text, sig_viewbox, N(sig_viewbox)))) return 0;
 uintptr_t want = (uintptr_t)s.viewbox - delta;
 for (uintptr_t *p = (uintptr_t *)rdata.start; (BYTE *)(p + 1) <= rdata.start + rdata.size; p++) {
  if (*p != want) continue;
  *why = "radar view-box renderer has several vtable slots";
  if (s.viewbox_slot) return 0;
  s.viewbox_slot = p;
 }
 *why = "radar view-box vtable slot not found";
 if (!s.viewbox_slot) return 0;

 *why = "radar coordinate parser not found";
 if (!(s.parse = unique(&text, sig_parse, N(sig_parse)))) return 0;
 unsigned calls = 0;
 for (BYTE *p = text.start; p + 5 <= text.start + text.size; p++) {
  if (*p != 0xe8) continue;
  int32_t rel; memcpy(&rel, p + 1, 4);
  if (p + 5 + rel != s.parse) continue;
  *why = "radar coordinate parser has more than six callers";
  if (calls == 6) return 0;
  s.parse_calls[calls++] = p;
 }
 *why = "radar coordinate parser does not have six callers in one function";
 if (calls != 6 || s.parse_calls[5] - s.parse_calls[0] > 0x400) return 0;

 *why = "radar gadget vtable not found";
 BYTE *ctor = unique(&text, sig_gadget_ctor, N(sig_gadget_ctor));
 if (!ctor) return 0;
 s.gadget_vtable = u32(ctor + 13);
 if (!inside(&rdata, (BYTE *)(s.gadget_vtable + delta), 4)) return 0;

 *why = "APT number getter not found";
 if (!(s.get_number = unique(&text, sig_get_number, N(sig_get_number)))) return 0;
 *why = "APT variable setter not found";
 if (!(s.set_variable = unique(&text, sig_set_variable, N(sig_set_variable)))) return 0;
 mr_sites = s; *why = "ok";
 return 1;
}
