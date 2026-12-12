/**
 * signal_v1.c - Étape intermédiaire du parcours Table (PARCOURS_TABLE.md, étape 4) :
 * un signal = SIGNAL_SAMPLES échantillons x 3 axes à partir du moment où l'accélération s'écarte du repos,
 * avec le pré-déclenchement. Pas encore d'attente du calme (les rebonds d'une tape en redéclenchent une
 * autre), et la gravité n'est pas retirée (le signal dépend de l'inclinaison de la carte). C'est ce que
 * corrige la version finale (signal.c). À copier sous le nom Core/Src/signal.c.
 */
#include "signal.h"
#include <string.h>

typedef enum {
    ARMING = 0,      /* attend un moment de calme                    */
    ARMED,           /* prêt : attend une tape                       */
    RECORDING        /* tape en cours d'enregistrement               */
} state_t;

static imu_sample_t ring[TAP_PRETRIGGER];       /* les derniers échantillons, avant la tape */
static uint16_t     ring_head, ring_count;
static imu_sample_t win[SIGNAL_SAMPLES];        /* la fenêtre de la tape */
static uint16_t     win_count;
static int32_t      rest[3];                    /* le repos, en mg << TAP_REST_SHIFT */
static uint8_t      rest_valid;                 /* 0 tant que le repos n'a pas été initialisé */
static state_t      state;
static uint16_t     sig_ready[SIGNAL_LEN];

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

static int32_t absdiff(int32_t a, int32_t b)
{
    return (a > b) ? a - b : b - a;
}

static int32_t rest_mg(int k)
{
    return rest[k] >> TAP_REST_SHIFT;
}

/* Écart maximal (mg, sur un axe) de s au repos actuel. */
static int32_t deviation(const imu_sample_t *s)
{
    int32_t d = absdiff(s->ax, rest_mg(0));
    int32_t e = absdiff(s->ay, rest_mg(1));
    int32_t f = absdiff(s->az, rest_mg(2));
    if (e > d) d = e;
    if (f > d) d = f;
    return d;
}

/* Moyenne glissante exponentielle du repos (initialisée sur le premier échantillon). */
static void rest_update(const imu_sample_t *s)
{
    const int32_t v[3] = {s->ax, s->ay, s->az};
    for (int k = 0; k < 3; k++) {
        if (!rest_valid) {
            rest[k] = v[k] * (1 << TAP_REST_SHIFT);
        } else {
            rest[k] += v[k] - rest_mg(k);
        }
    }
    rest_valid = 1;
}

static void ring_put(const imu_sample_t *s)
{
    ring[ring_head] = *s;
    ring_head = (uint16_t)((ring_head + 1u) % TAP_PRETRIGGER);
    if (ring_count < TAP_PRETRIGGER) {
        ring_count++;
    }
}

/* Démarre la fenêtre avec le contenu du tampon circulaire, du plus ancien au plus récent. */
static void start_window(void)
{
    uint16_t first = (uint16_t)((ring_head + TAP_PRETRIGGER - ring_count) % TAP_PRETRIGGER);
    win_count = 0;
    for (uint16_t i = 0; i < ring_count; i++) {
        win[win_count++] = ring[(first + i) % TAP_PRETRIGGER];
    }
    state = RECORDING;
}

static void rearm(void)
{
    win_count = ring_count = ring_head = 0;
    state = ARMING;                              /* le repos, lui, est gardé */
}

void signal_init(void)
{
    memset(sig_ready, 0, sizeof(sig_ready));
    memset(rest, 0, sizeof(rest));
    rest_valid = 0;
    rearm();
}

int signal_push(const imu_sample_t *s)
{
    switch (state) {
    case ARMING:                                 /* version 1 : pas d'attente du calme */
        rest_update(s);
        ring_put(s);
        state = ARMED;
        return 0;

    case ARMED:                                  /* attendre une tape */
        if (deviation(s) > TAP_TRIGGER_MG) {
            start_window();                      /* pré-déclenchement ... */
            win[win_count++] = *s;               /* ... puis l'échantillon qui a déclenché */
            break;
        }
        rest_update(s);                          /* le repos suit les dérives lentes (pas les tapes) */
        ring_put(s);
        return 0;

    case RECORDING:                              /* remplir la fenêtre */
        win[win_count++] = *s;
        break;

    default:
        return 0;
    }
    if (win_count < SIGNAL_SAMPLES) {
        return 0;
    }
    for (int i = 0; i < SIGNAL_SAMPLES; i++) {   /* version 1 : valeurs brutes, gravité comprise */
        uint16_t *o = &sig_ready[i * SIGNAL_AXES];
        o[0] = signal_scale_acc(win[i].ax);
        o[1] = signal_scale_acc(win[i].ay);
        o[2] = signal_scale_acc(win[i].az);
    }
    rearm();
    return 1;
}

void signal_get(uint16_t out[SIGNAL_LEN])
{
    memcpy(out, sig_ready, sizeof(sig_ready));
}

void signal_lost(void)
{
    if (state == RECORDING) {
        rearm();                                 /* une tape trouée : on l'abandonne */
    }
}

int signal_armed(void)
{
    return state == ARMED;
}

const char *signal_status(void)
{
    if (state == ARMED) return "pret, attente d'une tape";
    return NULL;
}
