/**
 * decision.h - Ce que fait la carte d'un résultat NanoEdge                ** À ADAPTER **
 *
 * Par défaut : une ligne « RESULTAT classe 87%   (a 87% b 10% c 3%) » sur l'UART et un éclair de
 * la LED LD2. Exemples d'adaptation (voir ../../README.md) :
 *   - Baguette magique : « GESTE cercle 100% », la classe « autre » jamais annoncée ;
 *   - Table qui écoute : « TAPE zone3 95% », lue par le piano sur le PC.
 * Appelé seulement en mode NANOEDGE (APP_MODE 1).
 */
#ifndef DECISION_H
#define DECISION_H

#include <stdint.h>
#include "imu_sample.h"

void decision_init(void);

/* Un résultat : best = indice de la classe la plus probable (-1 si erreur NanoEdge),
 * probs[k] = probabilité de la classe k (0..1), n = nombre de classes (noms : mems_ai_class_name). */
void decision_on_result(int best, const float *probs, int n);

/* Appelée à chaque échantillon du capteur, après signal_push() : pour suivre le mouvement en continu
 * (inclinaison, LED…). Vide par défaut. Attention : jusqu'à 3333 fois par seconde avec la FIFO.    */
void decision_on_sample(const imu_sample_t *s);

/* Appelée à chaque tour de boucle (temporisations, animations, LED) ; now = HAL_GetTick() en ms. */
void decision_loop(uint32_t now);

/* Une touche reçue du terminal série, ou un appui sur le bouton bleu B1 (c = 'B'). */
void decision_on_key(int c);

#endif /* DECISION_H */
