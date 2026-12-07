/* apollo2 for the browser: the exports a page calls (rommix0.github.io/apollo2), around render_text_native as
   apps/apollo2.c uses it. Built by src/web/build.sh. */
#include <string.h>
#include "render/render_native.h"

#define WEB_EXPORT(name) __attribute__((export_name(#name)))
#define WEB_MAX_TEXT 1500   /* apollo2.c's APOLLO2_MAX_TEXT: inside the native engine's speaking budget */

void web_heap_reset(void);   /* libc/libc.c */

static native_engine g_engine;
static render_result g_result;
static char g_text[WEB_MAX_TEXT + 1];

/* where the page writes the text: at most WEB_MAX_TEXT bytes and a NUL */
WEB_EXPORT(web_text) char *web_text(void)
{
    return g_text;
}

/* Speaks web_text() with voice 0 = a, 1 = b; synth 0 = orpheus, 1 = holmes, 2 = juno; prosody 0-7. Returns the
   samples made (web_pcm, 10 kHz, valid until the next call), or -1 for bad arguments or an empty or too long text,
   -2 for a firmware fault, -3 for the cycle limit. */
WEB_EXPORT(web_speak) int web_speak(int voice, int synth, int prosody)
{
    static const render_synth synths[] = { RENDER_SYNTH_ORPHEUS, RENDER_SYNTH_HOLMES, RENDER_SYNTH_JUNO };
    web_heap_reset();   /* frees the last run's samples */
    memset(&g_result, 0, sizeof g_result);
    size_t n = 0;
    while (n <= WEB_MAX_TEXT && g_text[n])
        n++;
    if (n == 0 || n > WEB_MAX_TEXT || voice < 0 || voice > 1 || synth < 0 || synth > 2 || prosody < 0 ||
        prosody > 7)
        return -1;
    render_options opt;
    render_default_options(&opt);
    opt.voice = voice ? 'b' : 'a';
    opt.synth_kind = synths[synth];
    opt.prosody = prosody;
    engine_status st = render_text_native(&g_engine, g_text, &opt, &g_result);
    return st == ENGINE_FAULT ? -2 : st == ENGINE_CYCLE_LIMIT ? -3 : (int)g_result.count;
}

WEB_EXPORT(web_pcm) const int16_t *web_pcm(void)
{
    return g_result.samples;
}

/* the board logged accesses it does not model (apollo2's exit code 5): the speech is made, but worth a warning */
WEB_EXPORT(web_unmodelled) int web_unmodelled(void)
{
    return g_engine.b.unmodelled_count || g_engine.b.unmodelled_dropped;
}
