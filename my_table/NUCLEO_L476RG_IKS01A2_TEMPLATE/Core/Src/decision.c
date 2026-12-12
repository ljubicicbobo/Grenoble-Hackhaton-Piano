/**
 * decision.c - Ce que fait la carte : version TABLE QUI ÉCOUTE (PARCOURS_TABLE.md, étape 7)
 *
 * Une ligne par tape, lue par l'humain (et par le piano, piano.py) :
 *   TAPE zone3 95%   (zone1 2% zone2 1% zone3 95% zone4 1% autre 1%)
 *   TAPE ? pas reconnue (zone2 48%)   (…)          sous DECISION_MIN_CONFIDENCE
 *   TAPE - (autre chose)   (…)                 la classe DECISION_REJECT_CLASS (« autre »)
 * LED LD2 : allumée quand la carte est prête (signal_armed), clignote après un tape reconnu.
 * Touches : [h] menu, [r] cadence mesurée.
 */
#include "decision.h"
#include "imu_sensor.h"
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
    uart_puts("  LA TABLE QUI ECOUTE - reconnaissance\r\n");
    uart_puts("=====================================\r\n");
    uart_puts("  Classes de la librairie : ");
    for (int k = 0; k < mems_ai_class_count(); k++) {
        uart_puts(k ? ", " : "");
        uart_puts(mems_ai_class_name(k));
    }
    uart_puts("\r\n  Table au calme (LED allumee = prete), puis une tape franche sur une zone.\r\n");
    uart_puts("  [h] menu   [r] cadence mesuree\r\n\r\n");
}

void decision_init(void)
{
    print_menu();
}

static uint16_t tap_sig[SIGNAL_LEN];

/* Force de la tape : le plus grand écart au repos (mg) dans la fenêtre. */
static int32_t tap_peak_mg(void)
{
    signal_get(tap_sig);                 /* la fenêtre qui vient d'être classée */
    int32_t peak = 0;
    for (int i = 0; i < SIGNAL_LEN; i++) {
        int32_t d = (int32_t)tap_sig[i] - SIGNAL_VALUE_MAX / 2;   /* 500 = repos */
        if (d < 0) d = -d;
        if (d > peak) peak = d;
    }
    return peak * SIGNAL_ACC_MG_PER_UNIT;   /* 1 unité = 8 mg */
}

void decision_on_result(int best, const float *probs, int n)
{
    if (best < 0) {
        uart_puts("# ERREUR : classification NanoEdge\r\n");
        return;
    }
    const char *name = mems_ai_class_name(best);
    float conf = probs[best];
    uart_puts("TAPE ");
    if (strcmp(name, DECISION_REJECT_CLASS) == 0) {
        uart_puts("- (autre chose)");                /* « autre » : jamais annoncé */
    } else if (conf < DECISION_MIN_CONFIDENCE) {
        uart_puts("? pas reconnue (");
        uart_puts(name);
        uart_puts(" ");
        uart_put_pct(conf);
        uart_puts(")");
    } else {
        uart_puts(name);
        uart_puts(" ");
        uart_put_pct(conf);
        blink_until = now_ms + 400u;
    }
    uart_puts(" F=");
    uart_put_int(tap_peak_mg());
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
    /* LED : clignote après un tape reconnu, sinon allumée quand la carte est prête. */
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
    } else if (c == 'r' || c == 'R') {
        uart_puts("# Cadence mesuree : ");
        uart_put_int((int32_t)app_sample_rate());
        uart_puts(" ech/s (attendu ");
        uart_put_int((int32_t)imu_odr_hz);
        uart_puts(")\r\n");
    }
}
