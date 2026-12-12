/**
 * app.c - Gabarit MEMS : boucle principale commune (LSM6DSL / LSM6DSO + NanoEdge AI)   NE PAS MODIFIER
 *
 * Ce fichier relie les briques ; ce qui est propre à votre projet se met dans :
 *   - Core/Src/signal.c   : ce que voit l'IA (construction du signal à partir des échantillons) ;
 *   - Core/Src/decision.c : ce que fait la carte d'un résultat (affichage, LED, commande du PC…) ;
 *   - Core/Inc/app_config.h : réglages.
 *
 * APP_MODE_DATALOG  : chaque signal prêt part en ligne CSV (collecte pour NanoEdge AI Studio).
 * APP_MODE_NANOEDGE : chaque signal prêt est classé par la librairie, puis decision_on_result().
 * Après chaque signal, l'envoi sur l'UART (ou le calcul) a fait manquer des échantillons : la FIFO est
 * vidée et signal_lost() est appelé. Il l'est aussi quand la FIFO a débordé.
 * Terminal série : port COM virtuel du ST-LINK (USART2), 115200 bauds, 8N1. Les lignes qui
 * commencent par '#' sont des messages pour l'humain.
 * LED LD2 : en collecte, change d'état à chaque signal ; en NanoEdge, gérée par decision.c.
 * Bouton bleu B1 et touches du terminal : transmis à decision_on_key() (B1 : c = 'B').
 */
#include "app.h"
#include "main.h"
#include "app_config.h"
#include "stm32l4xx_nucleo.h"
#include "imu_sensor.h"
#include "signal.h"
#include "decision.h"
#include "mems_ai.h"
#include "uart_io.h"

static imu_sample_t batch[IMU_FIFO_BATCH];
static uint16_t     sig[SIGNAL_LEN];
static uint32_t     read_errors;
static uint32_t     rate_count, rate_t0, rate_hz;   /* cadence mesurée */

/* Erreur bloquante : LED qui clignote vite et message répété toutes les 2 s. */
static void fatal(const char *msg, int code)
{
    for (int n = 0;; n++) {
        if (n % 20 == 0) {
            uart_puts("# ERREUR : ");
            uart_puts(msg);
            uart_puts(" (code ");
            uart_put_int(code);
            uart_puts(") - appuyer sur RESET (bouton noir) apres correction\r\n");
        }
        BSP_LED_Toggle(LED2);
        HAL_Delay(100);
    }
}

uint32_t app_sample_rate(void)
{
    return rate_hz;
}

static void rate_restart(void)
{
    rate_t0 = HAL_GetTick();
    rate_count = 0;
}

void app_init(void)
{
    BSP_LED_Init(LED2);
    BSP_PB_Init(BUTTON_KEY, BUTTON_MODE_GPIO);
    BSP_COM_Init(COM1);                 /* USART2, 115200 bauds */
#if APP_MODE == APP_MODE_DATALOG
    uart_puts("\r\n# Gabarit MEMS : mode COLLECTE (une ligne CSV par signal)\r\n");
#else
    uart_puts("\r\n# Gabarit MEMS : mode NANOEDGE\r\n");
#endif
    int err = imu_init();
    if (err) {
        uart_puts("# Capteur : ");
        uart_puts(imu_name);
        uart_puts(" de la ");
        uart_puts(imu_board);
        uart_puts("\r\n");
        fatal("init du capteur (carte d'extension bien enfichee ? X-NUCLEO-IKS01A1, A2 ou A3 ?)", err);
    }
#if APP_MODE == APP_MODE_NANOEDGE
    int n = mems_ai_init();
    if (n < 0) {
        fatal("init NanoEdge (librairie generee ? au moins 2 classes ?)", n);
    }
#endif
    signal_init();
#if APP_MODE == APP_MODE_NANOEDGE
    decision_init();
#endif
    uart_puts("# Pret. ");
    uart_puts(imu_name);
    uart_puts(" (");
    uart_puts(imu_board);
    uart_puts(")");
    uart_puts(IMU_READ_FIFO ? " lu par sa FIFO a " : " interroge a ");
    uart_put_int((int32_t)imu_odr_hz);
    uart_puts(" Hz. Un signal = ");
    uart_put_int(SIGNAL_SAMPLES);
    uart_puts(SIGNAL_AXES == 6 ? " echantillons x 6 axes (ax,ay,az,gx,gy,gz)" : " echantillons x 3 axes (ax,ay,az)");
    uart_puts(", valeurs 0..");
    uart_put_int(SIGNAL_VALUE_MAX);
    uart_puts(" (");
    uart_put_int(SIGNAL_VALUE_MAX / 2);
    uart_puts(" = zero)\r\n");
    rate_restart();
}

/* Lit le capteur ; retourne 1 quand un signal complet est disponible dans sig[]. */
static int next_signal(void)
{
    int n = imu_read(batch, IMU_FIFO_BATCH);
    if (n < 0) {
        if (++read_errors == 100u) {
            uart_puts("# ERREUR : lectures du capteur en echec (bus I2C ?)\r\n");
        }
        return 0;
    }
    if (imu_overrun()) {
        signal_lost();                   /* des échantillons ont été écrasés dans la FIFO */
    }
    rate_count += (uint32_t)n;
    for (int i = 0; i < n; i++) {
        int r = signal_push(&batch[i]);
#if APP_MODE == APP_MODE_NANOEDGE
        decision_on_sample(&batch[i]);
#endif
        if (r > 0) {
            signal_get(sig);
            return 1;                    /* le reste du paquet est jeté avec la FIFO, après l'envoi */
        }
    }
    return 0;
}

/* Après un signal : ce qui est arrivé pendant l'envoi ou le calcul est jeté. */
static void resync(void)
{
    imu_flush();
    imu_overrun();
    signal_lost();
    rate_restart();                      /* l'envoi fausserait la mesure de cadence */
}

void app_loop(void)
{
    static uint32_t last_msg;
    uint32_t now = HAL_GetTick();

    if (next_signal()) {
#if APP_MODE == APP_MODE_DATALOG
        uart_put_csv_u16(sig, SIGNAL_LEN);
        BSP_LED_Toggle(LED2);
#else
        int best = mems_ai_classify(sig);
        decision_on_result(best, mems_ai_probs(), mems_ai_class_count());
#endif
        resync();
        last_msg = HAL_GetTick();
        return;
    }

    if (now - rate_t0 >= 1000u) {       /* cadence mesurée, une fois par seconde */
        rate_hz = rate_count * 1000u / (now - rate_t0);
        rate_restart();
    }

#if APP_MODE == APP_MODE_NANOEDGE
    decision_loop(now);
    int c = uart_getc_nonblock();
    if (c >= 0) {
        decision_on_key(c);
    }
    static int b1_prev;
    int b1 = (int)BSP_PB_GetState(BUTTON_KEY);   /* 1 = appuyé */
    if (b1 && !b1_prev) {
        decision_on_key('B');
    }
    b1_prev = b1;
#else
    /* Rien n'est envoyé en attendant un signal : on donne des nouvelles chaque seconde
     * (l'outil de collecte remplace la ligne au lieu de l'empiler). */
    const char *st = signal_status();
    if (st && now - last_msg >= 1000u) {
        last_msg = now;
        uart_puts("# En attente : ");
        uart_puts(st);
        uart_puts(" (");
        uart_put_int((int32_t)rate_hz);
        uart_puts(" ech/s)\r\n");
    }
#endif
    (void)last_msg;
}
