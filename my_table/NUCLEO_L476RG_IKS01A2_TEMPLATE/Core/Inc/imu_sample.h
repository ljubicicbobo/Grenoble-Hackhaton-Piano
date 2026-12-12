/**
 * imu_sample.h - Un échantillon du capteur, dans les unités du BSP de ST
 *
 * Accélération en mg (1 g = 1000 mg ; immobile, la gravité donne environ 1000 mg vers le haut),
 * vitesse angulaire en mdps (millidegrés par seconde). Avec la lecture par FIFO (IMU_READ_FIFO 1),
 * le gyroscope n'est pas lu : gx, gy, gz valent 0.
 */
#ifndef IMU_SAMPLE_H
#define IMU_SAMPLE_H

#include <stdint.h>
#include "app_config.h"

typedef struct {
    int32_t ax, ay, az;
    int32_t gx, gy, gz;
} imu_sample_t;

#endif /* IMU_SAMPLE_H */
