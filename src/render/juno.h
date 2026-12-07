#ifndef RENDER_JUNO_H
#define RENDER_JUNO_H
/* The Juno voice's firmware profile (apollo2 --synth juno), measured against a Dolphin Juno (2.02) by Andre Louis for
   Apollo II for NVDA (apolloJuno 1.2, nvda/native/apollo_host.c and juno_pronunciation.h). Not a recovered Juno ROM:
   a private copy of the converted image with the Juno's rate limits and four pronunciation fixes, and the prosody
   parameters set directly. The recovered image is never changed. */
#include "board/board.h"

/* A native_watch on_idle: at the first input idle, switch the board to the Juno image and set the prosody parameters.
   Aborts if the pronunciation fixes no longer fit the converted data (a programming error, not an input one). */
void juno_on_idle(void *user, board *b);

#endif
