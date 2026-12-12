/**
 * app_config.h - Configuration du gabarit MEMS, réglée pour la BAGUETTE MAGIQUE (PARCOURS_BAGUETTE.md)
 *
 * Cible : NUCLEO-L476RG + X-NUCLEO-IKS01A1 (LSM6DS0), IKS01A2 (LSM6DSL) ou IKS01A3 (LSM6DSO). Ce fichier est le même
 * dans les deux projets : seul Core/Src/imu_sensor.c dépend de la carte.
 * Ce qui est propre à VOTRE projet se règle ici, puis dans Core/Src/signal.c et Core/Src/decision.c.
 */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* ------------------------------------------------------------------------- */
/* Mode de fonctionnement                                                    */
/* ------------------------------------------------------------------------- */
#define APP_MODE_DATALOG   0   /* Collecte : un signal = une ligne CSV, pour NanoEdge AI Studio      */
#define APP_MODE_NANOEDGE  1   /* Reconnaissance par la librairie NanoEdge générée                    */

#ifndef APP_MODE
#define APP_MODE           APP_MODE_DATALOG
#endif
#if (APP_MODE != APP_MODE_DATALOG) && (APP_MODE != APP_MODE_NANOEDGE)
#error "APP_MODE doit valoir 0 (collecte) ou 1 (NanoEdge)"
#endif

/* Liaison série : USART2 (port COM virtuel du ST-LINK), initialisée par le BSP de ST à 115200 bauds. */
#define APP_UART_BAUD      115200

/* ------------------------------------------------------------------------- */
/* Capteur                                                                   */
/* ------------------------------------------------------------------------- */
/* Deux façons de lire le capteur :
 *   0 = INTERROGATION : accéléromètre ET gyroscope, un échantillon à la fois (comme la baguette).
 *       Cartes IKS01A1, IKS01A2 et IKS01A3, jusqu'à 208 Hz.
 *   1 = FIFO : accéléromètre SEUL, rangé par le capteur dans sa mémoire et lu par paquets (comme la
 *       table qui écoute). Cartes IKS01A2 et IKS01A3 jusqu'à 3333 Hz ; IKS01A1 : 952 Hz au plus (le
 *       capteur prend alors 952 Hz tout seul, sans rien changer ici). Projet IKS01A2 (les 3 cartes). */
#define IMU_READ_FIFO      0
#define IMU_ODR_HZ         104     /* cadence fixe : 26, 52, 104, 208 (interrogation) ; ... 833, 1667, 3333 (FIFO) */
#define IMU_ACC_FS_G       16      /* pleine échelle de l'accéléromètre : 2, 4, 8 ou 16 g             */
#define IMU_GYRO_FS_DPS    2000    /* pleine échelle du gyroscope : 125, 250, 500, 1000 ou 2000 °/s   */
#define IMU_FIFO_BATCH     64      /* FIFO : échantillons lus au plus par appel                       */

/* ------------------------------------------------------------------------- */
/* Signal envoyé à NanoEdge (Core/Src/signal.c)                              */
/* ------------------------------------------------------------------------- */
/* Baguette : un signal = UN GESTE de SIGNAL_SAMPLES échantillons x 6 axes, aligné sur son début
 * (déclenchement sur le mouvement, pré-déclenchement, attente du calme : bloc WAND_ ci-dessous).   */
#define SIGNAL_SAMPLES     256     /* échantillons par signal : 256 / 104 Hz ≈ 2,5 s                */
#define SIGNAL_AXES        6       /* 3 = ax, ay, az ; 6 = ax, ay, az, gx, gy, gz (interrogation)   */
#define SIGNAL_LEN         (SIGNAL_SAMPLES * SIGNAL_AXES)   /* 1536 valeurs, entrelacées        */

/* Mise à l'échelle : entiers 0..SIGNAL_VALUE_MAX, SIGNAL_VALUE_MAX / 2 = zéro ; hors échelle : écrêté.
 * Avec ±16 g : 1 unité = 32 mg ; avec ±2000 °/s : 1 unité = 4 °/s.                                */
#define SIGNAL_VALUE_MAX   1000
#define SIGNAL_ACC_MG_PER_UNIT    ((IMU_ACC_FS_G * 1000) / (SIGNAL_VALUE_MAX / 2))
#define SIGNAL_GYRO_MDPS_PER_UNIT ((IMU_GYRO_FS_DPS * 1000) / (SIGNAL_VALUE_MAX / 2))

/* Le découpage des gestes (Core/Src/signal.c, version Baguette) ------------- */
#define WAND_PRETRIGGER    16      /* échantillons gardés AVANT le déclenchement (~150 ms)         */
#define WAND_TRIGGER_DPS   150     /* un geste commence : gyroscope au-dessus de ce seuil (°/s)... */
#define WAND_TRIGGER_MG    600     /* ...ou accélération à plus de 600 mg de 1 g                    */
#define WAND_CALM_DPS      40      /* calme : gyroscope sous ce seuil...                            */
#define WAND_CALM_MG       150     /* ...et accélération à moins de 150 mg de 1 g...                */
#define WAND_REST_MS       300     /* ...pendant au moins ce temps, avant d'attendre un geste       */

/* ------------------------------------------------------------------------- */
/* Décision (Core/Src/decision.c)                                            */
/* ------------------------------------------------------------------------- */
#define DECISION_MIN_CONFIDENCE 0.60f   /* en dessous : « pas reconnu »                              */
#define DECISION_REJECT_CLASS   "autre" /* classe « autre chose » : jamais annoncée comme un résultat */

/* Ancienne API NanoEdge uniquement (NanoEdgeAI.h sans NEAI_INPUT_SIGNAL_LENGTH) :
 * type de l'identifiant de classe de neai_classification() (int ou uint16_t). */
#define NEAI_ID_TYPE            int

/* ------------------------------------------------------------------------- */
/* Vérifications                                                             */
/* ------------------------------------------------------------------------- */
#if (SIGNAL_AXES != 3) && (SIGNAL_AXES != 6)
#error "SIGNAL_AXES vaut 3 (accelerometre) ou 6 (accelerometre et gyroscope)"
#endif
#if IMU_READ_FIFO && (SIGNAL_AXES == 6)
#error "La lecture par FIFO (IMU_READ_FIFO 1) ne lit que l'accelerometre : SIGNAL_AXES 3"
#endif
#if !IMU_READ_FIFO && (IMU_ODR_HZ > 208)
#error "Au-dela de 208 Hz, lire le capteur par sa FIFO : IMU_READ_FIFO 1"
#endif
#if (IMU_ODR_HZ != 26) && (IMU_ODR_HZ != 52) && (IMU_ODR_HZ != 104) && (IMU_ODR_HZ != 208) && \
    (IMU_ODR_HZ != 416) && (IMU_ODR_HZ != 833) && (IMU_ODR_HZ != 1667) && (IMU_ODR_HZ != 3333)
#error "IMU_ODR_HZ : 26, 52, 104, 208, 416, 833, 1667 ou 3333"
#endif

#endif /* APP_CONFIG_H */
