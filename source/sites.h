#ifndef MR_SITES_H
#define MR_SITES_H
#include <windows.h>
#include <stdint.h>
/* The engine code and data the mod uses, found by instructions rather than fixed addresses.
   Tiberium Wars 1.9 and its 2025 update (1.10) hold the same code at different addresses.
   Every field is a pointer valid in the process that resolved it. */
typedef struct {
 BYTE *corners;          /* camera view-corner projection helper */
 void **display;         /* display global read by the helper */
 BYTE **manager;         /* camera-manager global */
 BYTE *radar_update;     /* radar gadget per-frame update */
 BYTE *viewbox;          /* radar view-box renderer */
 uintptr_t *viewbox_slot;/* the vtable slot that holds it */
 BYTE *parse;            /* radar click-coordinate parser */
 BYTE *parse_calls[6];   /* its six call sites */
 uintptr_t gadget_vtable;/* radar gadget vtable, as stored in objects */
 BYTE *get_number;       /* APT number getter */
 BYTE *set_variable;     /* APT variable setter */
} MRSites;
extern MRSites mr_sites;
/* Resolves every site in the image mapped at base. A stored absolute address is followed as
   (value - ImageBase + base), so a test can map the engine file anywhere. Returns 1 only when
   every site is found exactly once; on 0 the reason is in *why and mr_sites is left zeroed. */
int mr_sites_resolve(BYTE *base, const char **why);
#endif
