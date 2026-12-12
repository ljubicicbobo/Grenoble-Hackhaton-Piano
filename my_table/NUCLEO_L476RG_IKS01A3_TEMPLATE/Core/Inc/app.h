/**
 * app.h - Gabarit MEMS : point d'entrée de l'application
 *
 * Appelées depuis MEMS/App/app_mems.c (zones USER CODE, conservées par CubeMX) à la place de
 * l'exemple DataLogTerminal de ST : app_init() une fois, app_loop() en boucle.
 */
#ifndef APP_H
#define APP_H

#include <stdint.h>

void app_init(void);
void app_loop(void);

/* Cadence mesurée : échantillons reçus par seconde (à comparer à IMU_ODR_HZ), mise à jour chaque seconde. */
uint32_t app_sample_rate(void);

#endif /* APP_H */
