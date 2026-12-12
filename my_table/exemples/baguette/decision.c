/**
 * decision.c - Ce que fait la carte : version BAGUETTE MAGIQUE (PARCOURS_BAGUETTE.md, étape 7)
 *
 * Une ligne par geste, lue par l'humain (et par un programme du PC) :
 *   GESTE cercle 100%   (zigzag 0% v 0% frappe 0% cercle 100% autre 0%)
 *   GESTE ? pas reconnu (cercle 52%)   (…)          sous DECISION_MIN_CONFIDENCE
 *   GESTE - (autre mouvement)   (…)                 la classe DECISION_REJECT_CLASS (« autre »)
 * LED LD2 : allumée quand la carte est prête (signal_armed), clignote après un geste reconnu.
 * Touches : [h] menu.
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
    uart_puts("\r\n=====================================\r\n");
    uart_puts("  BAGUETTE MAGIQUE - reconnaissance\r\n");
    uart_puts("=====================================\r\n");
    uart_puts("  Classes de la librairie : ");
    for (int k = 0; k < mems_ai_class_count(); k++) {
        uart_puts(k ? ", " : "");
        uart_puts(mems_ai_class_name(k));
    }
    uart_puts("\r\n  Baguette immobile (LED allumee = prete), puis un geste franc.\r\n");
    uart_puts("  [h] menu\r\n\r\n");
}

void decision_init(void)
{
    print_menu();
}

void decision_on_result(int best, const float *probs, int n)
{
    if (best < 0) {
        uart_puts("# ERREUR : classification NanoEdge\r\n");
        return;
    }
    const char *name = mems_ai_class_name(best);
    float conf = probs[best];
    uart_puts("GESTE ");
    if (strcmp(name, DECISION_REJECT_CLASS) == 0) {
        uart_puts("- (autre mouvement)");                /* « autre » : jamais annoncé */
    } else if (conf < DECISION_MIN_CONFIDENCE) {
        uart_puts("? pas reconnu (");
        uart_puts(name);
        uart_puts(" ");
        uart_put_pct(conf);
        uart_puts(")");
    } else {
        uart_puts(name);
        uart_puts(" ");
        uart_put_pct(conf);
        blink_until = now_ms + 600u;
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
    (void)s;
}

void decision_loop(uint32_t now)
{
    now_ms = now;
    /* LED : clignote après un geste reconnu, sinon allumée quand la carte est prête. */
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
    if (c == 'h' || c == 'H' || c == '?') {
        print_menu();
    }
}
