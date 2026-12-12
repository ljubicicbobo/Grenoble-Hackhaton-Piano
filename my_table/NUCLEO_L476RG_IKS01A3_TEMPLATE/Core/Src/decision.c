/**
 * decision.c - Ce que fait la carte d'un résultat NanoEdge (voir decision.h)   ** À ADAPTER **
 *
 * Par défaut :
 *   RESULTAT cercle 87%   (cercle 87% zigzag 10% autre 3%)
 *   RESULTAT ? pas reconnu (zigzag 45%)   (…)            sous DECISION_MIN_CONFIDENCE
 *   RESULTAT - (autre)   (…)                              la classe DECISION_REJECT_CLASS
 * Le format « RESULTAT nom N% » est lu par l'outil générique ST_Phelma_Hackathon_tools.
 * LED LD2 : allumée quand la carte est prête (signal_armed), un clignotement après un résultat.
 * Touches : [h] menu, [r] cadence mesurée.
 */
#include "decision.h"
#include <string.h>
#include "app.h"
#include "app_config.h"
#include "mems_ai.h"
#include "signal.h"
#include "stm32l4xx_nucleo.h"
#include "uart_io.h"

static uint32_t blink_until;
static uint32_t now_ms;

static void print_menu(void)
{
    uart_puts("# Classes de la librairie :");
    for (int k = 0; k < mems_ai_class_count(); k++) {
        uart_puts(" ");
        uart_puts(mems_ai_class_name(k));
    }
    uart_puts("\r\n# [h] menu   [r] cadence mesuree\r\n");
}

void decision_init(void)
{
    print_menu();
}

void decision_on_result(int best, const float *probs, int n)
{
    if (best < 0) {
        uart_puts("# Erreur de classification NanoEdge\r\n");
        return;
    }
    const char *name = mems_ai_class_name(best);
    uart_puts("RESULTAT ");
    if (strcmp(name, DECISION_REJECT_CLASS) == 0) {
        uart_puts("- (");
        uart_puts(name);
        uart_puts(")");
    } else if (probs[best] < DECISION_MIN_CONFIDENCE) {
        uart_puts("? pas reconnu (");
        uart_puts(name);
        uart_puts(" ");
        uart_put_pct(probs[best]);
        uart_puts(")");
    } else {
        uart_puts(name);
        uart_puts(" ");
        uart_put_pct(probs[best]);
        blink_until = now_ms + 500u;
    }
    uart_puts("   (");
    for (int k = 0; k < n; k++) {
        uart_puts(k ? " " : "");
        uart_puts(mems_ai_class_name(k));
        uart_puts(" ");
        uart_put_pct(probs[k]);
    }
    uart_puts(")\r\n");
}

void decision_on_sample(const imu_sample_t *s)
{
    (void)s;                             /* rien par défaut */
}

void decision_loop(uint32_t now)
{
    now_ms = now;
    /* LED : clignote après un résultat reconnu, sinon allumée quand la carte est prête. */
    if ((int32_t)(blink_until - now) > 0) {
        if (((blink_until - now) / 100u) & 1u) BSP_LED_On(LED2); else BSP_LED_Off(LED2);
    } else if (signal_armed()) {
        BSP_LED_On(LED2);
    } else {
        BSP_LED_Off(LED2);
    }
}

void decision_on_key(int c)
{
    if (c == 'h' || c == 'H' || c == '?' || c == 'B') {
        print_menu();
    } else if (c == 'r' || c == 'R') {
        uart_puts("# Cadence mesuree : ");
        uart_put_int((int32_t)app_sample_rate());
        uart_puts(" ech/s (attendu ");
        uart_put_int(IMU_ODR_HZ);
        uart_puts(")\r\n");
    }
}
