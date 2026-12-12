/**
 * signal.h - Construction du signal NanoEdge à partir des échantillons du capteur   ** À ADAPTER **
 *
 * C'est ici que chaque projet décide CE QUE VOIT L'IA. Par défaut (comme l'exemple DataLogTerminal de ST,
 * qui envoie les mesures en continu) : des fenêtres de SIGNAL_SAMPLES échantillons consécutifs, l'une
 * après l'autre, sans déclenchement. Exemples d'adaptation (voir ../../README.md) :
 *   - Baguette magique : un signal par geste, aligné sur son début (déclenchement sur le mouvement,
 *     pré-déclenchement, attente du calme), 6 axes ;
 *   - Table qui écoute : un signal par tape, à 1667 Hz par la FIFO, gravité retirée.
 *
 * Code portable (aucune dépendance au matériel) : testé sur PC par ../../tests/test_host.c.
 */
#ifndef SIGNAL_H
#define SIGNAL_H

#include <stdint.h>
#include "imu_sample.h"

void signal_init(void);

/* Ajoute un échantillon. Retourne 1 quand un signal complet est prêt (à lire avec signal_get), 0 sinon. */
int signal_push(const imu_sample_t *s);

/* Copie le dernier signal prêt : SIGNAL_LEN entiers 0..SIGNAL_VALUE_MAX, axes entrelacés
 * (ax, ay, az[, gx, gy, gz] du 1er échantillon, puis du 2e…). */
void signal_get(uint16_t out[SIGNAL_LEN]);

/* Des échantillons ont été perdus (FIFO pleine, long envoi sur l'UART) : abandonner un signal en cours. */
void signal_lost(void);

/* 1 si la carte est prête à capter un signal (LED allumée en reconnaissance). */
int signal_armed(void);

/* Ce qu'on attend, pour le message « # En attente : … » de la collecte (NULL : pas de message). */
const char *signal_status(void);

/* Outils : mise à l'échelle 0..SIGNAL_VALUE_MAX (SIGNAL_VALUE_MAX / 2 = zéro), écrêtée. */
uint16_t signal_scale_acc(int32_t mg);
uint16_t signal_scale_gyro(int32_t mdps);

#endif /* SIGNAL_H */
