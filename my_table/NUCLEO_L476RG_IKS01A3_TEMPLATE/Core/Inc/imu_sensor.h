/**
 * imu_sensor.h - Lecture du capteur (LSM6DSL de la X-NUCLEO-IKS01A2 ou LSM6DSO de la X-NUCLEO-IKS01A3)
 *
 * Même interface pour les deux cartes et les deux modes de lecture (IMU_READ_FIFO, Inc/app_config.h) ;
 * seul Core/Src/imu_sensor.c diffère d'un projet à l'autre.
 */
#ifndef IMU_SENSOR_H
#define IMU_SENSOR_H

#include "imu_sample.h"

extern const char *imu_name;           /* "LSM6DSO"... (connu après imu_init) pour les messages */
extern const char *imu_board;          /* "X-NUCLEO-IKS01A3"... */
extern uint32_t imu_odr_hz;            /* cadence réellement utilisée (Hz), connue après imu_init */

/* Initialise le capteur à IMU_ODR_HZ, IMU_ACC_FS_G (et IMU_GYRO_FS_DPS en interrogation).
 * Retourne 0 si OK, sinon un code d'erreur négatif (étape qui a échoué). */
int imu_init(void);

/* Les NOUVEAUX échantillons, dans l'ordre d'arrivée, au plus max : retourne leur nombre (0 si rien de
 * nouveau), ou -1 en cas d'erreur. C'est le capteur qui fixe la cadence. À appeler aussi souvent que
 * possible : en interrogation, un échantillon qui n'est pas lu à temps est perdu.                */
int imu_read(imu_sample_t *buf, int max);

/* Jette les échantillons en attente (après un long envoi sur l'UART). 0 si OK. */
int imu_flush(void);

/* 1 si des échantillons ont été perdus depuis le dernier appel (FIFO pleine), puis remet à zéro. */
int imu_overrun(void);

#endif /* IMU_SENSOR_H */
