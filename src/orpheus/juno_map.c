#include <math.h>
#include "orpheus/juno_map.h"
#include "orpheus/orp_map.h"

/* Fit to recorded Juno @F4 and @FC vowels; @F8 is the held-out check. */
#define JUNO_PITCH_BASE_HZ 25.6490638296705
#define JUNO_PITCH_LOG_STEP 0.042483451168427666
#define JUNO_MIN_PITCH_HZ 25.0
#define JUNO_MAX_PITCH_HZ 400.0
#define JUNO_MARK_SPACE_PERCENT 82
#define JUNO_NOISE_LOW_CUT 3      /* dB codes off p8, the 3.2-3.8 kHz cascade */
#define JUNO_NOISE_HIGH_CUT 20    /* and off p9, the 4.0-4.6 kHz one */
#define JUNO_NOISE_POLE_SCALE 0.9

static double filter_response(const orp_filter *f, double omega)
{
    double nr = 1 + f->d * cos(omega), ni = -f->d * sin(omega);
    double dr = 1 - f->b * cos(omega) - f->c * cos(2 * omega);
    double di = f->b * sin(omega) + f->c * sin(2 * omega);
    return sqrt((nr * nr + ni * ni) / (dr * dr + di * di));
}

void juno_init(orp_synth *s)
{
    orp_init(s);
    for (int cascade = 0; cascade < 2; cascade++) {
        double gain = 1;
        for (int section = 0; section < 3; section++) {
            orp_filter *f = &s->fix[cascade * 3 + section];
            double radius = sqrt(-f->c);
            double omega = acos(f->b / (2 * radius));
            double before = filter_response(f, omega);
            f->b = 2 * radius * cos(omega * JUNO_NOISE_POLE_SCALE);
            gain *= before / filter_response(f, omega * JUNO_NOISE_POLE_SCALE);
        }
        s->fix[cascade * 3 + 1].a *= gain;   /* the renderer overwrites section zero's gain */
    }
}

static int16_t cut(int16_t level, int by)
{
    return (int16_t)(level > by ? level - by : 0);
}

void juno_map_frame(const uint8_t frame[SYNTH_FRAME_BYTES], int16_t params[ORP_PARAMS])
{
    orp_map_frame(frame, 0.0f, params);
    params[8] = cut(params[8], JUNO_NOISE_LOW_CUT);
    params[9] = cut(params[9], JUNO_NOISE_HIGH_CUT);
    double hz = JUNO_PITCH_BASE_HZ * exp(JUNO_PITCH_LOG_STEP * frame[10]);
    hz = fmax(JUNO_MIN_PITCH_HZ, fmin(JUNO_MAX_PITCH_HZ, hz));
    int pitch = (int)floor(hz + 0.5);
    int pulse = 2 * pitch - ((2 * pitch - (pitch >> 1)) * JUNO_MARK_SPACE_PERCENT) / 100;
    params[13] = (int16_t)pitch;
    params[14] = (int16_t)(pulse * 100 / 60);
}
