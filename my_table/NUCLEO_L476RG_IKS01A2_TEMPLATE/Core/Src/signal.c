/**
 * signal.c - Construction du signal NanoEdge : version TABLE QUI ÉCOUTE (PARCOURS_TABLE.md, étape 5)
 *
 * Un signal = UNE TAPE, alignée sur son début, la gravité retirée :
 *   1. LE REPOS : une moyenne glissante suit l'accélération au repos (la gravité, la carte étant immobile
 *      sous la table, et les dérives lentes) ;
 *   2. ATTENTE DU CALME : l'écart au repos doit rester sous TAP_CALM_MG pendant TAP_REST_MS avant qu'on
 *      attende une tape (les rebonds de la tape précédente sont passés) ;
 *   3. DÉCLENCHEMENT : une tape commence quand un axe s'écarte du repos de plus de TAP_TRIGGER_MG ;
 *   4. PRÉ-DÉCLENCHEMENT : un tampon circulaire garde les TAP_PRETRIGGER derniers échantillons ; la fenêtre
 *      commence avec eux ;
 *   5. FENÊTRE FIXE : SIGNAL_SAMPLES échantillons x 3 axes, le repos du moment retiré, mis à l'échelle
 *      0..1000 (500 = repos). Le signal ne dépend plus de l'inclinaison de la carte.
 */
#include "signal.h"
#include <string.h>

#define REST_SAMPLES_MS  ((uint16_t)((TAP_REST_MS * IMU_ODR_HZ + 999) / 1000))
/* au moins TAP_PRETRIGGER échantillons calmes : sinon la fenêtre commencerait sans son pré-déclenchement */
#define REST_SAMPLES  ((REST_SAMPLES_MS < TAP_PRETRIGGER) ? (uint16_t)TAP_PRETRIGGER : REST_SAMPLES_MS)

typedef enum {
    ARMING = 0,      /* attend un moment de calme                    */
    ARMED,           /* prêt : attend une tape                       */
    RECORDING        /* tape en cours d'enregistrement               */
} state_t;

static imu_sample_t ring[TAP_PRETRIGGER];       /* les derniers échantillons, avant la tape */
static uint16_t     ring_head, ring_count;
static imu_sample_t win[SIGNAL_SAMPLES];        /* la fenêtre de la tape */
static uint16_t     win_count;
static uint16_t     calm_count;                 /* échantillons calmes consécutifs */
static int32_t      rest[3];                    /* le repos, en mg << TAP_REST_SHIFT */
static int32_t      base[3];                    /* le repos figé au déclenchement, retiré de la fenêtre */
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
    for (int k = 0; k < 3; k++) {
        base[k] = rest_mg(k);
    }
    win_count = 0;
    for (uint16_t i = 0; i < ring_count; i++) {
        win[win_count++] = ring[(first + i) % TAP_PRETRIGGER];
    }
    state = RECORDING;
}

static void rearm(void)
{
    win_count = ring_count = ring_head = calm_count = 0;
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
    case ARMING:                                 /* attendre le calme */
        if (!rest_valid) {
            rest_update(s);
        }
        calm_count = (deviation(s) < TAP_CALM_MG) ? (uint16_t)(calm_count + 1u) : 0u;
        rest_update(s);
        ring_put(s);
        if (calm_count >= REST_SAMPLES) {
            state = ARMED;
        }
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
    for (int i = 0; i < SIGNAL_SAMPLES; i++) {   /* repos retiré, mise à l'échelle, axes entrelacés */
        uint16_t *o = &sig_ready[i * SIGNAL_AXES];
        o[0] = signal_scale_acc(win[i].ax - base[0]);
        o[1] = signal_scale_acc(win[i].ay - base[1]);
        o[2] = signal_scale_acc(win[i].az - base[2]);
    }
    rearm();                                     /* la tape suivante attendra le calme */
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
    if (state == ARMING) return "table encore agitee";
    if (state == ARMED) return "pret, attente d'une tape";
    return NULL;
}
