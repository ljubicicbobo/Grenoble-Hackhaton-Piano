/**
 * signal.c - Construction du signal NanoEdge (voir signal.h)                   ** À ADAPTER **
 *
 * Comportement par défaut, comme l'exemple DataLogTerminal de ST : les mesures en continu, découpées en
 * fenêtres de SIGNAL_SAMPLES échantillons consécutifs, sans déclenchement. Chaque échantillon donne
 * SIGNAL_AXES valeurs : ax, ay, az (et gx, gy, gz avec SIGNAL_AXES 6), mises à l'échelle 0..1000.
 */
#include "signal.h"
#include <string.h>

static uint16_t sig_buf[SIGNAL_LEN];     /* signal en cours de construction */
static uint16_t sig_ready[SIGNAL_LEN];   /* dernier signal complet          */
static int      samples;                 /* échantillons déjà rangés        */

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

void signal_init(void)
{
    memset(sig_buf, 0, sizeof(sig_buf));
    memset(sig_ready, 0, sizeof(sig_ready));
    samples = 0;
}

int signal_push(const imu_sample_t *s)
{
    uint16_t *o = &sig_buf[samples * SIGNAL_AXES];
    o[0] = signal_scale_acc(s->ax);
    o[1] = signal_scale_acc(s->ay);
    o[2] = signal_scale_acc(s->az);
#if SIGNAL_AXES == 6
    o[3] = signal_scale_gyro(s->gx);
    o[4] = signal_scale_gyro(s->gy);
    o[5] = signal_scale_gyro(s->gz);
#endif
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
    samples = 0;                         /* la fenêtre en cours n'est plus continue : on la recommence */
}

int signal_armed(void)
{
    return 1;                            /* en continu : toujours prêt */
}

const char *signal_status(void)
{
    return NULL;                         /* en continu : un signal toutes les SIGNAL_SAMPLES échantillons */
}
