/**
 * imu_sensor.c - LSM6DSO de la X-NUCLEO-IKS01A3, par le BSP de ST (X-CUBE-MEMS1 11.2.0) (voir imu_sensor.h)
 *
 * IMU_READ_FIFO 0, INTERROGATION (code de la baguette) : on interroge le bit « donnée prête » (DRDY) du
 *   gyroscope ; à chaque nouvel échantillon, on lit le gyroscope et l'accéléromètre, qui tournent à la même
 *   cadence. Rien n'est mis en mémoire par le capteur : un échantillon pas lu à temps est perdu.
 * IMU_READ_FIFO 1, FIFO (code de la table qui écoute) : le capteur range lui-même ses mesures dans sa FIFO
 *   (mode continu : les plus anciennes sont écrasées si personne ne lit), et la carte la vide par paquets.
 *   Chaque mot de la FIFO porte une étiquette (tag) : on ne garde que l'accéléromètre.
 */
#include "imu_sensor.h"
#include "iks01a3_motion_sensors.h"
#include "iks01a3_motion_sensors_ex.h"

#define IMU  IKS01A3_LSM6DSO_0

const char *imu_name = "LSM6DSO";
const char *imu_board = "X-NUCLEO-IKS01A3";
uint32_t imu_odr_hz = IMU_ODR_HZ;

#if !IMU_READ_FIFO
/* ------------------------------------------------------------------------- */
/* Interrogation : accéléromètre et gyroscope                                */
/* ------------------------------------------------------------------------- */

int imu_init(void)
{
    if (IKS01A3_MOTION_SENSOR_Init(IMU, MOTION_ACCELERO | MOTION_GYRO) != BSP_ERROR_NONE) return -1;
    /* Init laisse le capteur éteint : régler cadence et pleine échelle, puis l'activer. */
    if (IKS01A3_MOTION_SENSOR_SetOutputDataRate(IMU, MOTION_ACCELERO, (float)IMU_ODR_HZ) != BSP_ERROR_NONE) return -2;
    if (IKS01A3_MOTION_SENSOR_SetOutputDataRate(IMU, MOTION_GYRO, (float)IMU_ODR_HZ) != BSP_ERROR_NONE) return -3;
    if (IKS01A3_MOTION_SENSOR_SetFullScale(IMU, MOTION_ACCELERO, IMU_ACC_FS_G) != BSP_ERROR_NONE) return -4;
    if (IKS01A3_MOTION_SENSOR_SetFullScale(IMU, MOTION_GYRO, IMU_GYRO_FS_DPS) != BSP_ERROR_NONE) return -5;
    if (IKS01A3_MOTION_SENSOR_Enable(IMU, MOTION_ACCELERO) != BSP_ERROR_NONE) return -6;
    if (IKS01A3_MOTION_SENSOR_Enable(IMU, MOTION_GYRO) != BSP_ERROR_NONE) return -7;
    return 0;
}

int imu_read(imu_sample_t *buf, int max)
{
    uint8_t ready = 0;
    IKS01A3_MOTION_SENSOR_Axes_t a, g;

    if (max < 1) return 0;
    if (IKS01A3_MOTION_SENSOR_Get_DRDY_Status(IMU, MOTION_GYRO, &ready) != BSP_ERROR_NONE) return -1;
    if (!ready) return 0;
    if (IKS01A3_MOTION_SENSOR_GetAxes(IMU, MOTION_GYRO, &g) != BSP_ERROR_NONE) return -1;       /* mdps */
    if (IKS01A3_MOTION_SENSOR_GetAxes(IMU, MOTION_ACCELERO, &a) != BSP_ERROR_NONE) return -1;   /* mg   */
    buf->ax = a.x; buf->ay = a.y; buf->az = a.z;
    buf->gx = g.x; buf->gy = g.y; buf->gz = g.z;
    return 1;
}

int imu_flush(void)
{
    return 0;                            /* rien n'est gardé en mémoire */
}

int imu_overrun(void)
{
    return 0;
}

#else
/* ------------------------------------------------------------------------- */
/* FIFO : accéléromètre seul                                                 */
/* ------------------------------------------------------------------------- */

static int overrun;

static int fifo_stream(void)
{
    /* Passer par le mode « bypass » vide la FIFO ; le mode « stream » la remet en route. */
    if (IKS01A3_MOTION_SENSOR_FIFO_Set_Mode(IMU, LSM6DSO_BYPASS_MODE) != BSP_ERROR_NONE) return -1;
    if (IKS01A3_MOTION_SENSOR_FIFO_Set_Mode(IMU, LSM6DSO_STREAM_MODE) != BSP_ERROR_NONE) return -1;
    return 0;
}

int imu_init(void)
{
    if (IKS01A3_MOTION_SENSOR_Init(IMU, MOTION_ACCELERO) != BSP_ERROR_NONE) return -1;
    /* Init laisse le capteur éteint : régler cadence et pleine échelle, la FIFO, puis l'activer. */
    if (IKS01A3_MOTION_SENSOR_SetOutputDataRate(IMU, MOTION_ACCELERO, (float)IMU_ODR_HZ) != BSP_ERROR_NONE) return -2;
    if (IKS01A3_MOTION_SENSOR_SetFullScale(IMU, MOTION_ACCELERO, IMU_ACC_FS_G) != BSP_ERROR_NONE) return -3;
    /* L'accéléromètre seul entre dans la FIFO, à sa propre cadence (BDR = batch data rate). */
    if (IKS01A3_MOTION_SENSOR_FIFO_Set_BDR(IMU, MOTION_ACCELERO, (float)IMU_ODR_HZ) != BSP_ERROR_NONE) return -4;
    if (fifo_stream() != 0) return -5;
    if (IKS01A3_MOTION_SENSOR_Enable(IMU, MOTION_ACCELERO) != BSP_ERROR_NONE) return -6;
    return 0;
}

int imu_read(imu_sample_t *buf, int max)
{
    uint16_t n = 0;
    uint8_t full = 0;
    int got = 0;

    if (IKS01A3_MOTION_SENSOR_FIFO_Get_Num_Samples(IMU, &n) != BSP_ERROR_NONE) return -1;
    if (n == 0) return 0;
    if (IKS01A3_MOTION_SENSOR_FIFO_Get_Full_Status(IMU, &full) == BSP_ERROR_NONE && full) {
        overrun = 1;                     /* FIFO pleine : des échantillons ont été écrasés */
    }
    if (n > (uint16_t)max) n = (uint16_t)max;

    for (uint16_t i = 0; i < n; i++) {
        uint8_t tag = 0;
        IKS01A3_MOTION_SENSOR_Axes_t a;
        /* Lire l'étiquette puis les 6 octets de données fait avancer la FIFO d'un mot. */
        if (IKS01A3_MOTION_SENSOR_FIFO_Get_Tag(IMU, &tag) != BSP_ERROR_NONE) return -1;
        if (IKS01A3_MOTION_SENSOR_FIFO_Get_Axes(IMU, MOTION_ACCELERO, &a) != BSP_ERROR_NONE) return -1;   /* mg */
        if (tag != (uint8_t)LSM6DSO_XL_NC_TAG) {
            continue;                    /* autre chose que l'accéléromètre : ignoré */
        }
        buf[got].ax = a.x;
        buf[got].ay = a.y;
        buf[got].az = a.z;
        buf[got].gx = buf[got].gy = buf[got].gz = 0;
        got++;
    }
    return got;
}

int imu_flush(void)
{
    return fifo_stream();
}

int imu_overrun(void)
{
    int o = overrun;
    overrun = 0;
    return o;
}

#endif /* IMU_READ_FIFO */
