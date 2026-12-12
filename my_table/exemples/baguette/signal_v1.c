/**
 * signal_v1.c - Étape intermédiaire du parcours Baguette (PARCOURS_BAGUETTE.md, étape 4) :
 * un signal = SIGNAL_SAMPLES échantillons x 6 axes, à partir du moment où la baguette bouge franchement.
 * Pas encore de pré-déclenchement (le début du geste, avant le seuil, est perdu) ni d'attente du calme
 * (la fin d'un geste peut en redéclencher un autre). C'est ce que corrige la version finale (signal.c).
 * À copier sous le nom Core/Src/signal.c.
 */
#include "signal.h"
#include <string.h>

static uint16_t sig_buf[SIGNAL_LEN];
static uint16_t sig_ready[SIGNAL_LEN];
static int      samples;                         /* 0 = on attend un mouvement */

static uint16_t scale(int32_t v, int32_t per_unit)
{
    int32_t u = SIGNAL_VALUE_MAX / 2 + v / per_unit;
    if (u < 0) u = 0;
    if (u > SIGNAL_VALUE_MAX) u = SIGNAL_VALUE_MAX;
    return (uint16_t)u;
}

uint16_t signal_scale_acc(int32_t mg)
{
    return scale(mg, SIGNAL_ACC_MG_PER_UNIT);
}

uint16_t signal_scale_gyro(int32_t mdps)
{
    return scale(mdps, SIGNAL_GYRO_MDPS_PER_UNIT);
}

static int64_t sq(int32_t v)
{
    return (int64_t)v * (int64_t)v;
}

/* Mouvement franc : gyroscope au-dessus de WAND_TRIGGER_DPS, ou accélération loin de 1 g. */
static int is_moving(const imu_sample_t *s)
{
    int64_t g2 = sq(s->gx) + sq(s->gy) + sq(s->gz);
    int64_t a2 = sq(s->ax) + sq(s->ay) + sq(s->az);
    return g2 > sq(WAND_TRIGGER_DPS * 1000) || a2 > sq(1000 + WAND_TRIGGER_MG) || a2 < sq(1000 - WAND_TRIGGER_MG);
}

void signal_init(void)
{
    memset(sig_buf, 0, sizeof(sig_buf));
    memset(sig_ready, 0, sizeof(sig_ready));
    samples = 0;
}

int signal_push(const imu_sample_t *s)
{
    if (samples == 0 && !is_moving(s)) {
        return 0;                                /* on attend le mouvement */
    }
    uint16_t *o = &sig_buf[samples * SIGNAL_AXES];
    o[0] = signal_scale_acc(s->ax);
    o[1] = signal_scale_acc(s->ay);
    o[2] = signal_scale_acc(s->az);
    o[3] = signal_scale_gyro(s->gx);
    o[4] = signal_scale_gyro(s->gy);
    o[5] = signal_scale_gyro(s->gz);
    if (++samples < SIGNAL_SAMPLES) {
        return 0;
    }
    memcpy(sig_ready, sig_buf, sizeof(sig_ready));
    samples = 0;
    return 1;
}

void signal_get(uint16_t out[SIGNAL_LEN])
{
    memcpy(out, sig_ready, sizeof(sig_ready));
}

void signal_lost(void)
{
    samples = 0;
}

int signal_armed(void)
{
    return samples == 0;
}

const char *signal_status(void)
{
    return samples == 0 ? "fais un geste" : NULL;
}
