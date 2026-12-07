#ifndef ORPHEUS_JUNO_MAP_H
#define ORPHEUS_JUNO_MAP_H
/* The Juno voice's side of the Orpheus back end (apollo2 --synth juno): a pitch fit, noise levels and pulse shape
   measured against a Dolphin Juno by Andre Louis for Apollo II for NVDA (apolloJuno 1.2, juno_map.c and
   nvda/native/apollo_host.c). An approximation, not a recovered DSP table; orp_map_frame is unchanged. */
#include "orpheus/orp_synth.h"
#include "synth/synth.h"

/* orp_init, then the two fixed noise cascades' poles pulled down to 90% of their frequency, at the same peak gain. */
void juno_init(orp_synth *s);

/* orp_map_frame with no pitch widening, then the Juno's absolute pitch, quieter noise and a mark-space ratio of 82. */
void juno_map_frame(const uint8_t frame[SYNTH_FRAME_BYTES], int16_t params[ORP_PARAMS]);

#endif
