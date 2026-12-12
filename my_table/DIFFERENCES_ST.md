# Différences avec les projets de base de ST

Deux projets, un par carte d'extension :

| Projet | Base de ST | Zip de référence |
|---|---|---|
| `NUCLEO_L476RG_IKS01A2_TEMPLATE/` | NUCLEO-L476RG + X-NUCLEO-IKS01A2, **X-CUBE-MEMS1 9.6.0**, application **IKS01A2_DataLogTerminal** | `ST-exemple/NUCLEO_L476RG_IKS01A2.zip` |
| `NUCLEO_L476RG_IKS01A3_TEMPLATE/` | NUCLEO-L476RG + X-NUCLEO-IKS01A3, **X-CUBE-MEMS1 11.2.0**, application **IKS01A3_DataLogTerminal** | `ST-exemple/NUCLEO_L476RG_IKS01A3.zip` |

Ce sont les projets DataLogTerminal de ST, renommés, auxquels l'application du gabarit a été ajoutée.

## 1. Renommage

| Fichier | Changement |
|---|---|
| `.project`, `.cproject`, `.mxproject` | nom du projet : `NUCLEO_L476RG_IKS01A2_TEMPLATE` ou `…_IKS01A3_TEMPLATE` (deux projets du même nom ne peuvent pas cohabiter dans un workspace) |
| `NUCLEO_L476RG_IKS01Ax.ioc` → `NUCLEO_L476RG_IKS01Ax_TEMPLATE.ioc` | renommé ; `ProjectName` et `ProjectFileName` suivent |
| `.cproject` | script de liaison en `${ProjDirPath}/STM32L476RGTX_FLASH.ld` (vérifié par `cubeide_cible.py`) |

## 2. Fichiers de ST modifiés

| Fichier | Changement |
|---|---|
| `MEMS/App/app_mems.c` | Dans les zones `USER CODE` de `MX_MEMS_Init()` et `MX_MEMS_Process()` : appel de `app_init()` / `app_loop()` puis `return`. L'exemple DataLogTerminal reste dans le fichier mais n'est plus appelé. Les zones `USER CODE` sont conservées par CubeMX quand il régénère le code |
| `.cproject` | Liaison avec la librairie NanoEdge : `-lneai`, cherchée dans `../Core/Src` (configurations Debug et Release) : `libneai.a` doit être présent **dans les deux modes** |

Aucun autre fichier de ST (`Core/`, `Drivers/`, `MEMS/Target/`) n'est modifié.

## 3. Fichiers ajoutés

Identiques **octet pour octet** dans les deux projets (vérifié par `make test`), sauf `imu_sensor.c`.

| Fichier | Rôle |
|---|---|
| `Core/Inc/app_config.h` | Réglages : mode, lecture du capteur, cadence, pleines échelles, taille du signal, décision |
| `Core/Inc/app.h`, `Core/Src/app.c` | Boucle principale commune : capteur → signal → CSV (collecte) ou NanoEdge → décision |
| `Core/Inc/imu_sample.h` | Un échantillon : accélération (mg), vitesse angulaire (mdps) |
| `Core/Inc/imu_sensor.h`, `Core/Src/imu_sensor.c` | Lecture du capteur. **Projet IKS01A2** : registres lus directement par le bus I2C du BSP (`BSP_I2C1_ReadReg`), carte reconnue par le WHO_AM_I : LSM6DS0 (IKS01A1, 238 Hz ramenés à `IMU_ODR_HZ`), LSM6DSL (IKS01A2) ou LSM6DSO (IKS01A3), interrogés sur « donnée prête » ; déblocage du bus I2C au démarrage (9 impulsions sur SCL), utile après un RESET en pleine lecture. **Projet IKS01A3** : LSM6DSO par le BSP de ST, interrogé (code de la baguette) ou lu par sa FIFO (code de la table qui écoute), selon `IMU_READ_FIFO` |
| `Core/Inc/signal.h`, `Core/Src/signal.c` | **À adapter** : construction du signal. Par défaut, fenêtres continues, comme DataLogTerminal. Code portable, testé sur PC |
| `Core/Inc/decision.h`, `Core/Src/decision.c` | **À adapter** : ce que fait la carte d'un résultat. Par défaut, une ligne `RESULTAT …` |
| `Core/Inc/mems_ai.h`, `Core/Src/mems_ai.c` | Adaptateur NanoEdge AI (classification ; classes repérées par leur nom ; deux générations d'API) |
| `Core/Inc/uart_io.h`, `Core/Src/uart_io.c` | Sorties texte et CSV sur l'USART2 du BSP (`hcom_uart[COM1]`) |
| `Core/Inc/NanoEdgeAI.h`, `Core/Src/libneai.a` | Librairie d'essai de la table qui écoute (3 axes × 256 points, classes zone1 à zone4) : le mode 1 compile et tourne avec elle. À remplacer par la vôtre |

Le bouton bleu B1 est lu par `BSP_PB_Init(BUTTON_KEY, BUTTON_MODE_GPIO)` et `BSP_PB_GetState()` du BSP.

## 4. Régénérer le code depuis le `.ioc`

Précautions : garder **X-CUBE-MEMS1 9.6.0** pour l'IKS01A2 et **11.2.0** pour
l'IKS01A3 (les versions suivantes n'ont plus ces cartes) ; les fichiers ajoutés dans `Core/` et les zones
`USER CODE` de `app_mems.c` sont conservés ; ensuite, `python3 cubeide_cible.py --check` à la racine du dépôt,
et vérifier que `-lneai` et `../Core/Src` sont toujours dans *Project > Properties > C/C++ Build > Settings >
MCU GCC Linker*.
