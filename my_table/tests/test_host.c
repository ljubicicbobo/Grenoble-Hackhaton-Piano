/* test_host.c - Tests sur PC du signal.c par défaut du gabarit MEMS (fenêtres continues).
 * Si vous modifiez Core/Src/signal.c, adaptez ce fichier : il décrit le comportement attendu. */
#include <stdio.h>
#include <string.h>
#include "signal.h"

static int fails, checks;
static void check(int cond, const char *msg)
{
    checks++;
    if (!cond) {
        fails++;
        printf("  ECHEC : %s\n", msg);
    }
}

static imu_sample_t sample(int32_t ax, int32_t ay, int32_t az)
{
    imu_sample_t s = {ax, ay, az, 0, 0, 0};
    return s;
}

int main(void)
{
    uint16_t o[SIGNAL_LEN];

    /* Mise à l'échelle : 500 = zéro, SIGNAL_ACC_MG_PER_UNIT mg par unité, écrêtée */
    check(signal_scale_acc(0) == SIGNAL_VALUE_MAX / 2, "0 mg -> 500");
    check(signal_scale_acc(1000) == SIGNAL_VALUE_MAX / 2 + 1000 / SIGNAL_ACC_MG_PER_UNIT, "1 g -> 500 + 1000 / (mg par unite)");
    check(signal_scale_acc(-1000) == SIGNAL_VALUE_MAX / 2 - 1000 / SIGNAL_ACC_MG_PER_UNIT, "-1 g -> 500 - 1000 / (mg par unite)");
    check(signal_scale_acc(100000) == SIGNAL_VALUE_MAX, "hors echelle haute : ecrete a SIGNAL_VALUE_MAX");
    check(signal_scale_acc(-100000) == 0, "hors echelle basse : ecrete a 0");
    check(signal_scale_gyro(0) == SIGNAL_VALUE_MAX / 2, "0 dps -> 500");

    /* Fenêtres continues : un signal toutes les SIGNAL_SAMPLES échantillons, sans déclenchement */
    signal_init();
    check(signal_armed() == 1 && signal_status() == NULL, "en continu : toujours pret, pas de message d'attente");
    int ready = 0, first = -1;
    for (int i = 0; i < 3 * SIGNAL_SAMPLES; i++) {
        imu_sample_t s = sample(i, -i, 1000);
        if (signal_push(&s) == 1) {
            ready++;
            if (first < 0) first = i;
        }
    }
    check(ready == 3, "3 x SIGNAL_SAMPLES echantillons -> 3 signaux");
    check(first == SIGNAL_SAMPLES - 1, "le premier signal est pret au SIGNAL_SAMPLES-ieme echantillon");

    /* Contenu : axes entrelacés, dans l'ordre d'arrivée */
    signal_init();
    for (int i = 0; i < SIGNAL_SAMPLES; i++) {
        imu_sample_t s = sample(8 * i, -8 * i, 1000);
        signal_push(&s);
    }
    signal_get(o);
    check(o[0] == 500 && o[1] == 500, "1er echantillon : ax = ay = 0 -> 500");
    check(o[2] == signal_scale_acc(1000), "1er echantillon : az = 1 g");
    check(o[SIGNAL_AXES] == signal_scale_acc(8) && o[SIGNAL_AXES + 1] == signal_scale_acc(-8), "2e echantillon : axes entrelaces");

    /* Échantillons perdus : la fenêtre en cours recommence */
    signal_init();
    for (int i = 0; i < SIGNAL_SAMPLES / 2; i++) {
        imu_sample_t s = sample(0, 0, 1000);
        signal_push(&s);
    }
    signal_lost();
    int n = 0;
    for (; n < 2 * SIGNAL_SAMPLES; n++) {
        imu_sample_t s = sample(0, 0, 1000);
        if (signal_push(&s) == 1) break;
    }
    check(n == SIGNAL_SAMPLES - 1, "apres signal_lost(), il faut de nouveau SIGNAL_SAMPLES echantillons");

    printf("TOUS LES TESTS PASSENT (%d verification(s), %d echec(s))\n", checks, fails);
    return fails ? 1 : 0;
}
