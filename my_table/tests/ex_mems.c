/* ex_mems.c - Le signal.c d'un parcours (exemples/baguette/ ou exemples/table/) sur le flux, appelé
 * comme le fait app.c : signal_lost() après chaque signal et quand des échantillons sont perdus. */
#include <stdio.h>
#include "signal.h"
typedef imu_sample_t S;
#define FLUX_GYRO_ZERO(s) ((s).gx = (s).gy = (s).gz = 0)
#include "flux_mems.h"

static int pousser(const S *s)
{
    uint16_t o[SIGNAL_LEN];
    if (signal_push(s) <= 0) return 0;
    signal_get(o);
    printf("signal :");
    for (int i = 0; i < SIGNAL_LEN; i++) printf(" %u", o[i]);
    printf("\n");
    return 1;
}
int main(void) { signal_init(); flux_jouer(pousser, signal_lost); return 0; }
