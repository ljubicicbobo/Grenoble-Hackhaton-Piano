/**
 * signal.c - Construction du signal NanoEdge : version BAGUETTE MAGIQUE (PARCOURS_BAGUETTE.md, étape 5)
 *
 * Un signal = UN GESTE, aligné sur son début :
 *   1. ATTENTE DU CALME : la baguette doit rester presque immobile WAND_REST_MS avant qu'on attende un
 *      geste (pas de geste à cheval sur deux fenêtres) ;
 *   2. DÉCLENCHEMENT : le geste commence quand la baguette bouge franchement (gyroscope au-dessus de
 *      WAND_TRIGGER_DPS, ou accélération qui s'écarte de 1 g de plus de WAND_TRIGGER_MG) ;
 *   3. PRÉ-DÉCLENCHEMENT : un tampon circulaire garde en permanence les WAND_PRETRIGGER derniers
 *      échantillons ; la fenêtre commence avec eux, le début du geste n'est pas perdu ;
 *   4. FENÊTRE FIXE : SIGNAL_SAMPLES échantillons x 6 axes, mis à l'échelle 0..1000 (500 = zéro).
 * Tous les gestes commencent ainsi au même endroit de la fenêtre : NanoEdge les compare bien mieux.
 */
#include "signal.h"
#include <string.h>

#define REST_SAMPLES  ((uint16_t)((WAND_REST_MS * IMU_ODR_HZ + 999) / 1000))

typedef enum {
    ARMING = 0,      /* attend un moment de calme                    */
    ARMED,           /* prêt : attend le début d'un geste            */
    RECORDING,       /* geste en cours d'enregistrement              */
    READY            /* fenêtre complète                             */
} state_t;

static imu_sample_t ring[WAND_PRETRIGGER];      /* les derniers échantillons, avant le geste */
static uint16_t     ring_head, ring_count;
static imu_sample_t win[SIGNAL_SAMPLES];        /* la fenêtre du geste */
static uint16_t     win_count;
static uint16_t     calm_count;                 /* échantillons calmes consécutifs */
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

static int64_t sq(int32_t v)
{
    return (int64_t)v * (int64_t)v;
}

/* Norme² de l'accélération comparée à (1 g ± marge)² : pas de racine carrée. */
static int acc_far_from_1g(const imu_sample_t *s, int32_t margin_mg)
{
    int64_t a2 = sq(s->ax) + sq(s->ay) + sq(s->az);
    int64_t hi = sq(1000 + margin_mg);
    int64_t lo = (margin_mg < 1000) ? sq(1000 - margin_mg) : 0;
    return a2 > hi || a2 < lo;
}

static int64_t gyro_norm2(const imu_sample_t *s)
{
    return sq(s->gx) + sq(s->gy) + sq(s->gz);
}

static int is_moving(const imu_sample_t *s)      /* assez de mouvement pour déclencher */
{
    return gyro_norm2(s) > sq(WAND_TRIGGER_DPS * 1000) || acc_far_from_1g(s, WAND_TRIGGER_MG);
}

static int is_calm(const imu_sample_t *s)        /* baguette presque immobile */
{
    return gyro_norm2(s) < sq(WAND_CALM_DPS * 1000) && !acc_far_from_1g(s, WAND_CALM_MG);
}

static void ring_put(const imu_sample_t *s)
{
    ring[ring_head] = *s;
    ring_head = (uint16_t)((ring_head + 1u) % WAND_PRETRIGGER);
    if (ring_count < WAND_PRETRIGGER) {
        ring_count++;
    }
}

/* Démarre la fenêtre avec le contenu du tampon circulaire, du plus ancien au plus récent. */
static void start_window(void)
{
    uint16_t first = (uint16_t)((ring_head + WAND_PRETRIGGER - ring_count) % WAND_PRETRIGGER);
    win_count = 0;
    for (uint16_t i = 0; i < ring_count; i++) {
        win[win_count++] = ring[(first + i) % WAND_PRETRIGGER];
    }
    state = RECORDING;
}

static void rearm(void)
{
    win_count = ring_count = ring_head = calm_count = 0;
    state = ARMING;
}

void signal_init(void)
{
    memset(sig_ready, 0, sizeof(sig_ready));
    rearm();
}

int signal_push(const imu_sample_t *s)
{
    switch (state) {
    case ARMING:                                 /* 1. attendre le calme */
        calm_count = is_calm(s) ? (uint16_t)(calm_count + 1u) : 0u;
        ring_put(s);
        if (calm_count >= REST_SAMPLES) {
            state = ARMED;
        }
        return 0;

    case ARMED:                                  /* 2. attendre le mouvement */
        if (is_moving(s)) {
            start_window();                      /* 3. pré-déclenchement ... */
            win[win_count++] = *s;               /* ... puis l'échantillon qui a déclenché */
            break;
        }
        ring_put(s);
        return 0;

    case RECORDING:                              /* 4. remplir la fenêtre */
        win[win_count++] = *s;
        break;

    default:
        return 0;
    }
    if (win_count < SIGNAL_SAMPLES) {
        return 0;
    }
    for (int i = 0; i < SIGNAL_SAMPLES; i++) {   /* mise à l'échelle, axes entrelacés */
        uint16_t *o = &sig_ready[i * SIGNAL_AXES];
        o[0] = signal_scale_acc(win[i].ax);
        o[1] = signal_scale_acc(win[i].ay);
        o[2] = signal_scale_acc(win[i].az);
        o[3] = signal_scale_gyro(win[i].gx);
        o[4] = signal_scale_gyro(win[i].gy);
        o[5] = signal_scale_gyro(win[i].gz);
    }
    rearm();                                     /* le geste suivant attendra le calme */
    return 1;
}

void signal_get(uint16_t out[SIGNAL_LEN])
{
    memcpy(out, sig_ready, sizeof(sig_ready));
}

void signal_lost(void)
{
    if (state == RECORDING) {
        rearm();                                 /* un geste troué : on l'abandonne */
    }
}

int signal_armed(void)
{
    return state == ARMED;
}

const char *signal_status(void)
{
    if (state == ARMING) return "immobilise la baguette un instant";
    if (state == ARMED) return "baguette prete, fais un geste";
    return NULL;
}
