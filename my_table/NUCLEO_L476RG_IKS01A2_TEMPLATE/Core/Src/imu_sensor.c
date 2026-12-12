/**
 * imu_sensor.c - Accéléromètre + gyroscope des cartes X-NUCLEO-IKS01A1, IKS01A2 et IKS01A3 (voir imu_sensor.h)
 *
 * UN SEUL CODE POUR LES TROIS CARTES : au démarrage, on lit le registre WHO_AM_I du capteur (même adresse
 * I2C sur les trois cartes) pour savoir lequel est présent :
 *
 *   | Carte            | Capteur  | WHO_AM_I | Cadence utilisée                                        |
 *   |------------------|----------|----------|---------------------------------------------------------|
 *   | X-NUCLEO-IKS01A1 | LSM6DS0  | 0x68     | 238 Hz, ramenée à IMU_ODR_HZ (104 Hz) par le logiciel    |
 *   | X-NUCLEO-IKS01A2 | LSM6DSL  | 0x6A     | IMU_ODR_HZ                                               |
 *   | X-NUCLEO-IKS01A3 | LSM6DSO  | 0x6C     | IMU_ODR_HZ                                               |
 *
 * Le LSM6DSL et le LSM6DSO ont les mêmes registres de base. Le LSM6DS0 (plus ancien) a d'autres adresses et
 * pas de cadence 104 Hz : on le fait tourner à 238 Hz et on garde, à chaque fois, l'échantillon le plus
 * proche de la cadence voulue (IMU_ODR_HZ en moyenne, écart de ±4 ms au plus, sans effet sur un geste).
 *
 * Pour imposer une carte au lieu de la détection : IMU_FORCE_BOARD 1, 2 ou 3 (app_config.h ou symbole du
 * préprocesseur). Les unités sont les mêmes pour les trois : mg et millidegrés par seconde.
 *
 * IMU_READ_FIFO 0, INTERROGATION (la baguette) : on lit le bit « donnée prête » du gyroscope, puis le
 *   gyroscope et l'accéléromètre. Un échantillon pas lu à temps est perdu.
 * IMU_READ_FIFO 1, FIFO (la table qui écoute) : accéléromètre SEUL, rangé par le capteur dans sa FIFO (mode
 *   continu : les plus anciens écrasés si personne ne lit) et lu par paquets. Les trois capteurs ont une FIFO,
 *   mais pas les mêmes registres ni la même cadence maximale :
 *
 *   | Capteur  | FIFO                                | Cadence en FIFO                                  |
 *   |----------|-------------------------------------|--------------------------------------------------|
 *   | LSM6DS0  | 32 échantillons                     | 952 Hz au plus : IMU_ODR_HZ plus élevé -> 952 Hz |
 *   | LSM6DSL  | 4 Ko, mots de 16 bits (x, y, z)     | IMU_ODR_HZ (416, 833, 1667, 3333)                |
 *   | LSM6DSO  | 3 Ko, mots de 7 octets étiquetés    | IMU_ODR_HZ (416, 833, 1667, 3333)                |
 *
 *   La cadence réellement utilisée est dans imu_odr_hz (affichée au démarrage). Sur IKS01A1, une tape de
 *   SIGNAL_SAMPLES échantillons dure donc un peu plus longtemps (256 / 952 Hz = 269 ms au lieu de 154 ms) :
 *   rien à changer, il suffit de collecter et d'entraîner avec cette carte.
 *
 * ⚠️ Les axes du capteur ne sont pas orientés de la même façon sur les trois cartes : une librairie
 * NanoEdge entraînée avec une carte n'est pas garantie avec une autre. Collecter avec SA carte.
 */
#include "imu_sensor.h"
#include "stm32l4xx_nucleo_bus.h"
#include "uart_io.h"

#ifndef IMU_FORCE_BOARD
#define IMU_FORCE_BOARD 0          /* 0 = détection automatique ; 1, 2, 3 = IKS01A1, IKS01A2, IKS01A3 */
#endif

/* Adresses I2C (8 bits, format du HAL) : SA0 = 1 sur les trois cartes ; SA0 = 0 essayé aussi. */
static const uint16_t addr_try[2] = { 0xD6, 0xD4 };

#define REG_WHO_AM_I      0x0F
#define ID_LSM6DS0        0x68
#define ID_LSM6DSL        0x6A
#define ID_LSM6DSO        0x6C

/* LSM6DSL / LSM6DSO */
#define DSx_CTRL1_XL      0x10
#define DSx_CTRL2_G       0x11
#define DSx_CTRL3_C       0x12
#define DSx_STATUS        0x1E
#define DSx_OUTX_L_G      0x22     /* puis OUTX_L_XL 0x28 : 12 octets à la suite, gyroscope puis accéléro. */

/* FIFO du LSM6DSL */
#define DSL_FIFO_CTRL1    0x06
#define DSL_FIFO_CTRL3    0x08     /* décimation : accéléromètre seul dans la FIFO */
#define DSL_FIFO_CTRL5    0x0A     /* cadence de la FIFO et mode */
#define DSL_FIFO_STATUS1  0x3A     /* 4 registres : mots non lus, débordement, position dans le motif */
#define DSL_FIFO_DATA     0x3E

/* FIFO du LSM6DSO */
#define DSO_FIFO_CTRL1    0x07
#define DSO_FIFO_CTRL3    0x09     /* BDR : cadence de l'accéléromètre dans la FIFO */
#define DSO_FIFO_CTRL4    0x0A     /* mode */
#define DSO_FIFO_STATUS1  0x3A
#define DSO_FIFO_TAG      0x78     /* étiquette, puis 6 octets de données (0x79..0x7E) */
#define DSO_TAG_XL        0x02     /* étiquette « accéléromètre » */

/* LSM6DS0 */
#define DS0_CTRL_REG1_G   0x10
#define DS0_STATUS_REG    0x17
#define DS0_OUT_X_L_G     0x18
#define DS0_CTRL_REG6_XL  0x20
#define DS0_CTRL_REG8     0x22
#define DS0_OUT_X_L_XL    0x28
#define DS0_CTRL_REG9     0x23
#define DS0_FIFO_CTRL     0x2E
#define DS0_FIFO_SRC      0x2F
#define DS0_ODR_HZ        238

typedef enum { CHIP_NONE = 0, CHIP_LSM6DS0, CHIP_LSM6DSL, CHIP_LSM6DSO } chip_t;

static chip_t   chip = CHIP_NONE;
static uint16_t addr;
static int32_t  acc_ug_per_lsb;    /* sensibilités, en micro-unités par bit (entiers exacts) */
static int32_t  gyro_mdps_per_lsb_x1000;
#if !IMU_READ_FIFO
static uint32_t ds0_phase;         /* LSM6DS0 : sous-échantillonnage 238 Hz -> IMU_ODR_HZ */
#endif

#if IMU_READ_FIFO
static uint8_t  fifo_overrun;      /* FIFO : des échantillons ont été écrasés */
#endif

uint32_t    imu_odr_hz = IMU_ODR_HZ;
const char *imu_name  = "?";
const char *imu_board = "X-NUCLEO-IKS01A1/A2/A3";

static int wr(uint8_t reg, uint8_t val)
{
    return BSP_I2C1_WriteReg(addr, reg, &val, 1) == BSP_ERROR_NONE ? 0 : -1;
}

static int rd(uint8_t reg, uint8_t *buf, uint16_t n)
{
    return BSP_I2C1_ReadReg(addr, reg, buf, n) == BSP_ERROR_NONE ? 0 : -1;
}

/* Champ « cadence » du LSM6DSL/DSO (bits 7..4 de CTRL1_XL et CTRL2_G ; même code pour la FIFO). */
static uint8_t dsx_odr_bits(void)
{
    switch (IMU_ODR_HZ) {
    case 26:   return 0x2;
    case 52:   return 0x3;
    case 104:  return 0x4;
    case 208:  return 0x5;
    case 416:  return 0x6;
    case 833:  return 0x7;
    case 1667: return 0x8;
    default:   return 0x9;         /* 3333 */
    }
}

#if IMU_READ_FIFO
/* Vide la FIFO (mode bypass) puis la remet en mode continu. */
static int fifo_restart(void)
{
    fifo_overrun = 0;
    if (chip == CHIP_LSM6DSL) {
        if (wr(DSL_FIFO_CTRL5, 0x00) < 0) return -1;
        return wr(DSL_FIFO_CTRL5, (uint8_t)((dsx_odr_bits() << 3) | 0x06));
    }
    if (chip == CHIP_LSM6DSO) {
        if (wr(DSO_FIFO_CTRL4, 0x00) < 0) return -1;
        return wr(DSO_FIFO_CTRL4, 0x06);
    }
    if (wr(DS0_FIFO_CTRL, 0x00) < 0) return -1;                 /* LSM6DS0 */
    return wr(DS0_FIFO_CTRL, 0xC0);                             /* FMODE = 110 : continu */
}
#endif

static int init_dsx(void)
{
    uint8_t fs_xl, fs_g;
    switch (IMU_ACC_FS_G) {        /* sensibilité en µg/bit (fiches techniques LSM6DSL et LSM6DSO) */
    case 2:  fs_xl = 0x0; acc_ug_per_lsb = 61;  break;
    case 4:  fs_xl = 0x2; acc_ug_per_lsb = 122; break;
    case 8:  fs_xl = 0x3; acc_ug_per_lsb = 244; break;
    default: fs_xl = 0x1; acc_ug_per_lsb = 488; break;   /* 16 g */
    }
    switch (IMU_GYRO_FS_DPS) {     /* sensibilité en µdps/bit ; 125 °/s : bit FS_125 */
    case 125:  fs_g = 0x2;     gyro_mdps_per_lsb_x1000 = 4375;  break;
    case 250:  fs_g = 0x0 << 2; gyro_mdps_per_lsb_x1000 = 8750;  break;
    case 500:  fs_g = 0x1 << 2; gyro_mdps_per_lsb_x1000 = 17500; break;
    case 1000: fs_g = 0x2 << 2; gyro_mdps_per_lsb_x1000 = 35000; break;
    default:   fs_g = 0x3 << 2; gyro_mdps_per_lsb_x1000 = 70000; break;   /* 2000 °/s */
    }
    if (wr(DSx_CTRL3_C, 0x01) < 0) return -2;                 /* SW_RESET */
    HAL_Delay(10);
    if (wr(DSx_CTRL3_C, 0x44) < 0) return -3;                 /* BDU + IF_INC (adresses qui s'incrémentent) */
    if (wr(DSx_CTRL1_XL, (uint8_t)((dsx_odr_bits() << 4) | (fs_xl << 2))) < 0) return -4;
#if IMU_READ_FIFO
    (void)fs_g;
    /* Gyroscope éteint ; l'accéléromètre seul entre dans la FIFO, à sa cadence. */
    if (wr(DSx_CTRL2_G, 0x00) < 0) return -5;
    if (chip == CHIP_LSM6DSL) {
        if (wr(DSL_FIFO_CTRL1, 0x00) < 0) return -6;           /* pas de seuil */
        if (wr(DSL_FIFO_CTRL3, 0x01) < 0) return -6;           /* accéléromètre sans décimation, pas de gyro. */
    } else {
        if (wr(DSO_FIFO_CTRL1, 0x00) < 0) return -6;
        if (wr(DSO_FIFO_CTRL3, dsx_odr_bits()) < 0) return -6; /* BDR_XL = cadence ; BDR_GY = 0 */
    }
    if (fifo_restart() < 0) return -7;
#else
    if (wr(DSx_CTRL2_G, (uint8_t)((dsx_odr_bits() << 4) | fs_g)) < 0) return -5;
#endif
    imu_odr_hz = IMU_ODR_HZ;
    return 0;
}

static int init_ds0(void)
{
    uint8_t fs_xl, fs_g;
    switch (IMU_ACC_FS_G) {        /* sensibilité en µg/bit (fiche technique LSM6DS0) */
    case 2:  fs_xl = 0x0; acc_ug_per_lsb = 61;  break;
    case 4:  fs_xl = 0x2; acc_ug_per_lsb = 122; break;
    case 8:  fs_xl = 0x3; acc_ug_per_lsb = 244; break;
    default: fs_xl = 0x1; acc_ug_per_lsb = 732; break;   /* 16 g */
    }
    switch (IMU_GYRO_FS_DPS) {     /* 245, 500 ou 2000 °/s seulement : 125 et 250 -> 245, 1000 -> 2000 */
    case 125:
    case 250:  fs_g = 0x0; gyro_mdps_per_lsb_x1000 = 8750;  break;
    case 500:  fs_g = 0x1; gyro_mdps_per_lsb_x1000 = 17500; break;
    default:   fs_g = 0x3; gyro_mdps_per_lsb_x1000 = 70000; break;   /* 1000, 2000 °/s */
    }
    if (wr(DS0_CTRL_REG8, 0x01) < 0) return -2;               /* SW_RESET */
    HAL_Delay(10);
    if (wr(DS0_CTRL_REG8, 0x44) < 0) return -3;               /* BDU + IF_ADD_INC */
#if IMU_READ_FIFO
    {
        /* Accéléromètre seul (gyroscope éteint) : cadence ODR_XL, la plus proche de IMU_ODR_HZ sans la
         * dépasser, 952 Hz au plus. */
        static const uint16_t hz[6] = { 10, 50, 119, 238, 476, 952 };
        uint8_t code = 1;
        for (uint8_t k = 0; k < 6; k++) {
            if (hz[k] <= IMU_ODR_HZ) code = (uint8_t)(k + 1);
        }
        (void)fs_g;
        if (wr(DS0_CTRL_REG1_G, 0x00) < 0) return -4;
        if (wr(DS0_CTRL_REG6_XL, (uint8_t)((code << 5) | (fs_xl << 3))) < 0) return -5;
        if (wr(DS0_CTRL_REG9, 0x02) < 0) return -6;           /* FIFO_EN */
        if (fifo_restart() < 0) return -7;
        imu_odr_hz = hz[code - 1];
    }
#else
    /* Gyroscope à 238 Hz (ODR_G = 100) : l'accéléromètre suit la même cadence. */
    if (wr(DS0_CTRL_REG1_G, (uint8_t)((0x4 << 5) | (fs_g << 3))) < 0) return -4;
    if (wr(DS0_CTRL_REG6_XL, (uint8_t)((0x4 << 5) | (fs_xl << 3))) < 0) return -5;
    ds0_phase = 0;
    imu_odr_hz = IMU_ODR_HZ;
#endif
    return 0;
}

static void put_hex(uint8_t v)
{
    static const char hx[] = "0123456789ABCDEF";
    char t[5] = { '0', 'x', hx[v >> 4], hx[v & 15], 0 };
    uart_puts(t);
}

/* Si la carte redémarre (RESET, flash) au milieu d'une lecture I2C, le capteur peut rester bloqué en
 * tenant la ligne SDA à 0 : plus aucun échange n'est possible. Remède classique : 9 impulsions sur SCL
 * (PB8), puis une condition STOP, avant d'initialiser l'I2C. */
static void i2c_bus_recover(void)
{
    GPIO_InitTypeDef g = {0};
    __HAL_RCC_GPIOB_CLK_ENABLE();
    g.Pin = GPIO_PIN_8 | GPIO_PIN_9;              /* PB8 = SCL, PB9 = SDA */
    g.Mode = GPIO_MODE_OUTPUT_OD;
    g.Pull = GPIO_PULLUP;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8 | GPIO_PIN_9, GPIO_PIN_SET);
    HAL_GPIO_Init(GPIOB, &g);
    for (int i = 0; i < 9; i++) {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_RESET);
        for (volatile int d = 0; d < 200; d++) { }
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_SET);
        for (volatile int d = 0; d < 200; d++) { }
    }
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_9, GPIO_PIN_RESET);   /* STOP : SDA monte pendant que SCL est haut */
    for (volatile int d = 0; d < 200; d++) { }
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_9, GPIO_PIN_SET);
    for (volatile int d = 0; d < 200; d++) { }
    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_8 | GPIO_PIN_9);       /* rendues au périphérique I2C par BSP_I2C1_Init */
}

int imu_init(void)
{
    uint8_t id = 0;
    int i;

    i2c_bus_recover();
    if (BSP_I2C1_Init() != BSP_ERROR_NONE) return -1;
    for (i = 0; i < 2; i++) {
        addr = addr_try[i];
        if (rd(REG_WHO_AM_I, &id, 1) == 0 && (id == ID_LSM6DS0 || id == ID_LSM6DSL || id == ID_LSM6DSO)) break;
    }
    if (i == 2) {
        /* Aucun capteur reconnu : on affiche ce qui répond sur le bus I2C, avec son WHO_AM_I. */
        uart_puts("# I2C : ");
        for (uint16_t a = 0x08; a < 0x78; a++) {
            if (BSP_I2C1_IsReady((uint16_t)(a << 1), 2) == BSP_ERROR_NONE) {
                uint8_t w = 0;
                addr = (uint16_t)(a << 1);
                rd(REG_WHO_AM_I, &w, 1);
                put_hex(a); uart_puts("(id "); put_hex(w); uart_puts(") ");
            }
        }
        uart_puts("\r\n");
        return -1;
    }

    if      (id == ID_LSM6DS0) { chip = CHIP_LSM6DS0; imu_name = "LSM6DS0"; imu_board = "X-NUCLEO-IKS01A1"; }
    else if (id == ID_LSM6DSL) { chip = CHIP_LSM6DSL; imu_name = "LSM6DSL"; imu_board = "X-NUCLEO-IKS01A2"; }
    else                       { chip = CHIP_LSM6DSO; imu_name = "LSM6DSO"; imu_board = "X-NUCLEO-IKS01A3"; }

#if IMU_FORCE_BOARD != 0
    if ((int)chip != IMU_FORCE_BOARD) return -9;              /* ce n'est pas la carte imposée */
#endif
    return chip == CHIP_LSM6DS0 ? init_ds0() : init_dsx();
}

static int32_t le16(const uint8_t *p)
{
    return (int16_t)(p[0] | (p[1] << 8));
}

#if !IMU_READ_FIFO
static void convert(const uint8_t *g, const uint8_t *a, imu_sample_t *s)
{
    /* en 64 bits : 32767 x 70000 dépasse un entier 32 bits */
    s->gx = (int32_t)((int64_t)le16(g + 0) * gyro_mdps_per_lsb_x1000 / 1000);
    s->gy = (int32_t)((int64_t)le16(g + 2) * gyro_mdps_per_lsb_x1000 / 1000);
    s->gz = (int32_t)((int64_t)le16(g + 4) * gyro_mdps_per_lsb_x1000 / 1000);
    s->ax = le16(a + 0) * acc_ug_per_lsb / 1000;
    s->ay = le16(a + 2) * acc_ug_per_lsb / 1000;
    s->az = le16(a + 4) * acc_ug_per_lsb / 1000;
}
#endif

#if IMU_READ_FIFO
static void acc_only(const uint8_t *a, imu_sample_t *s)
{
    s->ax = le16(a + 0) * acc_ug_per_lsb / 1000;
    s->ay = le16(a + 2) * acc_ug_per_lsb / 1000;
    s->az = le16(a + 4) * acc_ug_per_lsb / 1000;
    s->gx = s->gy = s->gz = 0;
}

/* LSM6DSL : la FIFO contient des mots de 16 bits, x, y, z, x, y, z… ; FIFO_PATTERN dit lequel vient. */
static int read_fifo_dsl(imu_sample_t *buf, int max)
{
    uint8_t st[4], raw[6];
    int got = 0;
    if (rd(DSL_FIFO_STATUS1, st, 4) < 0) return -1;
    if (st[1] & 0x40) fifo_overrun = 1;                         /* OVER_RUN */
    uint16_t words = (uint16_t)(st[0] | ((st[1] & 0x07) << 8));
    uint16_t pattern = (uint16_t)(st[2] | ((st[3] & 0x03) << 8));
    while (pattern != 0 && words > 0) {                         /* se recaler sur un x */
        if (rd(DSL_FIFO_DATA, raw, 2) < 0) return -1;
        words--;
        pattern = (uint16_t)((pattern + 1u) % 3u);
    }
    while (words >= 3 && got < max) {
        if (rd(DSL_FIFO_DATA, raw, 6) < 0) return -1;           /* x, y, z (l'adresse revient sur 0x3E) */
        acc_only(raw, &buf[got++]);
        words = (uint16_t)(words - 3u);
    }
    return got;
}

/* LSM6DSO : chaque mot = 1 octet d'étiquette + 6 octets ; on ne garde que l'accéléromètre. */
static int read_fifo_dso(imu_sample_t *buf, int max)
{
    uint8_t st[2], raw[7];
    int got = 0;
    if (rd(DSO_FIFO_STATUS1, st, 2) < 0) return -1;
    if (st[1] & 0x48) fifo_overrun = 1;                         /* FIFO_OVR_IA, FIFO_OVR_LATCHED */
    uint16_t words = (uint16_t)(st[0] | ((st[1] & 0x03) << 8));
    while (words > 0 && got < max) {
        if (rd(DSO_FIFO_TAG, raw, 7) < 0) return -1;
        words--;
        if ((raw[0] >> 3) == DSO_TAG_XL) acc_only(raw + 1, &buf[got++]);
    }
    return got;
}

/* LSM6DS0 : 32 échantillons au plus ; accéléromètre seul : on lit OUT_X_L_XL..OUT_Z_H_XL. */
static int read_fifo_ds0(imu_sample_t *buf, int max)
{
    uint8_t src, raw[6];
    int got = 0;
    if (rd(DS0_FIFO_SRC, &src, 1) < 0) return -1;
    if (src & 0x40) fifo_overrun = 1;                           /* OVRN */
    uint8_t n = (uint8_t)(src & 0x3F);
    while (n > 0 && got < max) {
        if (rd(DS0_OUT_X_L_XL, raw, 6) < 0) return -1;
        acc_only(raw, &buf[got++]);
        n--;
    }
    return got;
}

int imu_read(imu_sample_t *buf, int max)
{
    if (max < 1 || chip == CHIP_NONE) return 0;
    if (chip == CHIP_LSM6DSL) return read_fifo_dsl(buf, max);
    if (chip == CHIP_LSM6DSO) return read_fifo_dso(buf, max);
    return read_fifo_ds0(buf, max);
}

int imu_flush(void)
{
    return fifo_restart();
}

int imu_overrun(void)
{
    int o = fifo_overrun;
    fifo_overrun = 0;
    return o;
}

#else
int imu_read(imu_sample_t *buf, int max)
{
    uint8_t st = 0, raw[12];

    if (max < 1 || chip == CHIP_NONE) return 0;

    if (chip == CHIP_LSM6DS0) {
        if (rd(DS0_STATUS_REG, &st, 1) < 0) return -1;
        if (!(st & 0x02)) return 0;                             /* GDA : nouveau gyroscope ? */
        if (rd(DS0_OUT_X_L_G, raw, 6) < 0) return -1;           /* la lecture acquitte GDA   */
        if (rd(DS0_OUT_X_L_XL, raw + 6, 6) < 0) return -1;
        /* 238 Hz -> IMU_ODR_HZ : on garde un échantillon chaque fois que la phase dépasse 238. */
        ds0_phase += IMU_ODR_HZ;
        if (ds0_phase < DS0_ODR_HZ) return 0;
        ds0_phase -= DS0_ODR_HZ;
        convert(raw, raw + 6, buf);
        return 1;
    }

    if (rd(DSx_STATUS, &st, 1) < 0) return -1;
    if (!(st & 0x02)) return 0;                                 /* GDA */
    if (rd(DSx_OUTX_L_G, raw, 12) < 0) return -1;               /* gyroscope 0x22..0x27, accéléro. 0x28..0x2D */
    convert(raw, raw + 6, buf);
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

#endif /* IMU_READ_FIFO */
