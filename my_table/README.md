# Gabarit MEMS : point de départ pour un nouveau projet accéléromètre + NanoEdge AI

NUCLEO-L476RG + **X-NUCLEO-IKS01A1** (LSM6DS0), **X-NUCLEO-IKS01A2** (LSM6DSL) ou **X-NUCLEO-IKS01A3** (LSM6DSO) : accéléromètre et gyroscope
3 axes + **NanoEdge AI** (classification N-classes).

Les deux parcours MEMS (Baguette magique, Table qui écoute) partagent l'essentiel de leur code :
capteur, liaison série, librairie NanoEdge, boucle principale, outils PC, tests. Ce gabarit rassemble cette
partie commune, **prête à compiler et à flasher**, et laisse **deux fichiers à écrire** :

| Fichier | Ce que vous y décidez |
|---|---|
| `Core/Src/signal.c` | **ce que voit l'IA** : comment les échantillons du capteur deviennent un signal NanoEdge |
| `Core/Src/decision.c` | **ce que fait la carte** d'un résultat : affichage, LED, commande du PC… |

Tout le reste est commun et n'a pas à être modifié (sauf les réglages de `Core/Inc/app_config.h`).

👉 **Première fois ?** Suivez un **parcours d'une journée** : il reconstruit un projet à partir du gabarit,
étape par étape, avec des expériences pour comprendre chaque réglage. Les fichiers sont prêts dans
[`exemples/`](exemples/).
- [**Baguette magique**](PARCOURS_BAGUETTE.md) : des gestes dans l'air, accéléromètre et gyroscope à 104 Hz,
  un signal par geste (IKS01A2 ou IKS01A3) ;
- [**Table qui écoute**](PARCOURS_TABLE.md) : des tapes sur une table, accéléromètre à 1667 Hz par la FIFO,
  un signal par tape (IKS01A1, IKS01A2 ou IKS01A3, projet IKS01A2).

👉 **Pour votre propre projet**, suivez le guide en questions et réponses [`GUIDE.md`](GUIDE.md).

**Un projet par carte d'extension**, à choisir selon celle que vous avez (le nom est inscrit dessus) :

| Carte | Capteur | Projet | Lecture du capteur |
|---|---|---|---|
| X-NUCLEO-**IKS01A1** | LSM6DS0 | `NUCLEO_L476RG_IKS01A2_TEMPLATE/` (carte détectée au démarrage) | interrogation (238 Hz ramenés à `IMU_ODR_HZ`), ou FIFO (952 Hz au plus) |
| X-NUCLEO-**IKS01A2** | LSM6DSL | `NUCLEO_L476RG_IKS01A2_TEMPLATE/` | interrogation (jusqu'à 208 Hz), ou FIFO (jusqu'à 3333 Hz) |
| X-NUCLEO-**IKS01A3** | LSM6DSO | `NUCLEO_L476RG_IKS01A3_TEMPLATE/` | interrogation, ou FIFO (jusqu'à 3333 Hz) |

Les deux projets ont **les mêmes fichiers**, sauf `Core/Src/imu_sensor.c` (`make test` le vérifie).
Celui du projet IKS01A2 lit le registre WHO_AM_I du capteur et **reconnaît seul les trois cartes** (IKS01A1,
IKS01A2, IKS01A3), en interrogation (la baguette) comme par la FIFO (la table qui écoute) : ce projet suffit
pour toutes. Le message de démarrage nomme la carte trouvée, par exemple `# Pret. LSM6DS0 (X-NUCLEO-IKS01A1)
interroge a 104 Hz`. En FIFO, l'IKS01A1 ne dépasse pas 952 Hz : elle prend 952 Hz d'elle-même (une tape de
256 échantillons dure alors 269 ms au lieu de 154 ms). ⚠️ Les axes du capteur ne sont pas
orientés de la même façon sur les trois cartes : collecter et tester avec la carte de la démonstration.

**Dès le premier flash**, le gabarit se comporte comme l'exemple DataLogTerminal de ST, qui envoie les
mesures en continu, mais au format de NanoEdge : il lit l'accéléromètre à 104 Hz et, toutes les
256 mesures (2,5 s), forme un signal de 768 valeurs (256 × ax, ay, az), puis
- en **mode 0 (collecte)**, l'envoie en une ligne CSV, que lit l'outil de collecte commun ;
- en **mode 1 (NanoEdge)**, le classe avec la librairie et écrit
  `RESULTAT classe 87%   (classe1 87% classe2 10% classe3 3%)`.

```
mems_template/
├── NUCLEO_L476RG_IKS01A2_TEMPLATE/   projet STM32CubeIDE pour la X-NUCLEO-IKS01A2 = DataLogTerminal de ST
├── NUCLEO_L476RG_IKS01A3_TEMPLATE/   le même pour la X-NUCLEO-IKS01A3 (seul Core/Src/imu_sensor.c diffère)
│   ├── Core/Inc/app_config.h         réglages : mode, lecture du capteur, cadence, échelles, taille du signal
│   ├── Core/Src/signal.c (+ .h)      ** à adapter ** : construction du signal
│   ├── Core/Src/decision.c (+ .h)    ** à adapter ** : ce que fait la carte d'un résultat
│   ├── Core/Src/app.c                commun : boucle principale (capteur -> signal -> CSV ou NanoEdge -> décision)
│   ├── Core/Src/imu_sensor.c (+ .h)  commun : lecture du capteur, par interrogation ou par la FIFO
│   ├── Core/Src/mems_ai.c (+ .h)     commun : adaptateur NanoEdge (classes repérées par leur nom, deux API)
│   ├── Core/Src/uart_io.c            commun : sorties série sans printf
│   └── MEMS/App/app_mems.c           modifié (zones USER CODE) : appelle app_init() / app_loop()
├── PARCOURS_BAGUETTE.md              une journée : refaire la Baguette magique, pas à pas
├── PARCOURS_TABLE.md                 une journée : refaire la Table qui écoute, pas à pas
├── exemples/baguette/                les fichiers du parcours Baguette : app_config.h, signal_v1.c, signal.c,
│                                     decision.c, profil_collecte.json ; augmenter.py (augmentation de données) ;
│                                     baguette.py (les sorts sur le PC, --demo sans carte)
├── exemples/table/                   ceux du parcours Table : app_config.h, signal_v1.c, signal.c, decision.c,
│                                     profil_collecte.json ; piano.py (le piano sur le PC)
├── GUIDE.md                          construire son propre projet, en questions et réponses
├── DIFFERENCES_ST.md                 différences avec le projet de ST
├── tools/profil_collecte.json        profil de collecte : classes à renommer, 3 courbes de 256 points
├── tools/template_logger_gui.py      collecte en interface graphique (outil commun outils/)
├── tools/template_logger.py          la même chose en ligne de commande
└── tests/                            tests PC (make test)
```

---

## 1. Démarrer

1. ⚠️ Sortir les cartes de leur blister avec précaution (broches pointues) ; enficher la X-NUCLEO-IKS01A2 ou
   IKS01A3 sur la NUCLEO-L476RG, brancher le câble USB.
2. **Copier le dossier** `mems_template/` sous le nom de votre projet (par exemple `podometre/`).
3. *File > Import > General > Existing Projects into Workspace* → le projet **de votre carte** (voir
   [`CUBEIDE_IMPORT.md`](../CUBEIDE_IMPORT.md)). Compiler, flasher : le terminal (115200 bauds) affiche
   « # Gabarit MEMS : mode COLLECTE », puis une ligne CSV de 768 nombres toutes les 2,5 s.
4. Si la carte d'extension n'est pas reconnue, ou si le projet n'est pas celui de la carte :
   `# ERREUR : init du capteur (carte d'extension bien enfichee ? bon projet, IKS01A2 ou IKS01A3 ?)`.

Le mode se choisit avec `APP_MODE` dans `Core/Inc/app_config.h` (`0` collecte, `1` NanoEdge), ou dans les
symboles du préprocesseur (*Project > Properties > C/C++ Build > Settings > MCU GCC Compiler >
Preprocessor*, `APP_MODE=1`) pour qu'un `git pull` ne le change pas.

## 2. Le parcours NanoEdge

1. **Collecter** (mode 0) : renommer les classes dans `tools/profil_collecte.json` (ce seront les noms des
   fichiers CSV, puis des classes NanoEdge), puis `python tools/template_logger_gui.py`. Classe avec les
   touches 1 à 9, **Espace** pour une passe, **Retour arrière** pour retirer un signal raté. Les options du
   profil sont résumées dans [`outils/README.md`, section « Le profil »](../outils/README.md#le-profil).
2. **Générer la librairie** dans NanoEdge AI Studio : projet **N-Class classification**, cible
   **STM32L476RG**, capteur **Generic** avec **3 axes** (ou 6 avec le gyroscope), 256 points par axe ; un
   fichier par classe ; benchmark, validation, compilation **Float ABI hard, FPU fpv4-sp-d16**.
3. **Intégrer** : `NanoEdgeAI.h` → `Core/Inc/`, `libneai.a` → `Core/Src/` (en garder une copie hors du
   dépôt), `APP_MODE 1`, *Project > Clean*, compiler, flasher : une ligne `RESULTAT …` par signal.

La librairie fournie est celle de la table qui écoute (768 valeurs, classes `zone1` à `zone4`) : le mode 1
compile et tourne avec elle, mais ses classes ne veulent rien dire pour votre projet. Elle est liée dans
**les deux modes** : `Core/Src/libneai.a` doit toujours être présent. Le firmware vérifie la librairie à la
compilation : si elle n'attend pas `SIGNAL_LEN` valeurs, un `#error` le dit.

## 3. Adapter le gabarit à votre projet

### `Core/Src/signal.c` : ce que voit l'IA

| Fonction | Rôle |
|---|---|
| `signal_init()` | remise à zéro |
| `signal_push(échantillon)` | reçoit chaque échantillon (`IMU_ODR_HZ` par seconde) ; retourne 1 quand un signal est prêt |
| `signal_get(buf)` | copie le signal prêt : `SIGNAL_LEN` entiers 0..1000, axes entrelacés |
| `signal_lost()` | des échantillons ont été perdus (après chaque signal, et quand la FIFO déborde) : abandonner un signal en cours |
| `signal_armed()`, `signal_status()` | pour la LED (prêt ?) et le message « # En attente : … » de la collecte |
| `signal_scale_acc(mg)`, `signal_scale_gyro(mdps)` | outils : mise à l'échelle 0..1000, 500 = zéro, écrêtée |

Un échantillon (`imu_sample_t`, `Core/Inc/imu_sample.h`) contient l'accélération `ax, ay, az` en mg (immobile,
la gravité donne environ 1000 mg vers le haut) et la vitesse angulaire `gx, gy, gz` en millidegrés par seconde
(0 avec la lecture par FIFO).

**Si la taille du signal change**, la modifier partout : `SIGNAL_SAMPLES`, `SIGNAL_AXES` dans
`Core/Inc/app_config.h`, `longueur` et `affichage` dans `tools/profil_collecte.json`, et le projet du Studio.
Des `#error` et `make test` signalent les oublis.

### `Core/Src/decision.c` : ce que fait la carte

| Fonction | Rôle |
|---|---|
| `decision_init()` | au démarrage (mode 1) ; affiche par défaut les classes de la librairie |
| `decision_on_result(best, probs, n)` | un résultat : indice de la classe la plus probable, probabilités |
| `decision_on_sample(échantillon)` | à chaque échantillon (mode 1) : suivi en continu (inclinaison…) |
| `decision_loop(now)` | à chaque tour de boucle : temporisations, animations, LED |
| `decision_on_key(c)` | une touche du terminal série, ou le bouton bleu B1 (`c = 'B'`) |

Pour retrouver une classe par son nom : `mems_ai_class_index("cercle")` ; son nom : `mems_ai_class_name(k)`.
La classe `autre` (`DECISION_REJECT_CLASS`) n'est jamais annoncée : elle sert aux mouvements à ignorer.
Sorties série : `uart_puts()`, `uart_put_int()`, `uart_put_pct()` (`Core/Inc/uart_io.h`) ; cadence mesurée :
`app_sample_rate()`.

### Ce que font les deux parcours

| Projet | `app_config.h` | `signal.c` | `decision.c` | Voir |
|---|---|---|---|---|
| **Baguette magique** | interrogation, 104 Hz, ±16 g, ±2000 °/s, 6 axes | un signal **par geste**, aligné sur son début : déclenchement sur le mouvement, pré-déclenchement, attente du calme | `GESTE cercle 100%` | [`mems_template/PARCOURS_BAGUETTE.md`](mems_template/PARCOURS_BAGUETTE.md) |
| **Table qui écoute** | **FIFO**, 1667 Hz, ±4 g, 3 axes | un signal **par tape** : écart à une moyenne de repos, pré-déclenchement, attente du calme, gravité retirée | `TAPE zone3 95%`, lu par `piano.py` | [`mems_template/PARCOURS_TABLE.md`](mems_template/PARCOURS_TABLE.md) |

D'autres idées pour ce capteur sont dans [`idees_tof_nanoedge.md`](../idees_tof_nanoedge.md).

## 4. Réglages (`Core/Inc/app_config.h`)

| Paramètre | Défaut | Rôle |
|---|---|---|
| `APP_MODE` | 0 | 0 collecte, 1 NanoEdge |
| `IMU_READ_FIFO` | 0 | 0 = interrogation, accéléromètre et gyroscope (IKS01A2 et IKS01A3, ≤ 208 Hz) ; 1 = FIFO, accéléromètre seul (IKS01A3, jusqu'à 3333 Hz) |
| `IMU_ODR_HZ` | 104 | cadence du capteur (26, 52, 104, 208 ; 416 à 3333 avec la FIFO) |
| `IMU_ACC_FS_G`, `IMU_GYRO_FS_DPS` | 4, 2000 | pleines échelles : plus grandes = moins de saturation, moins de finesse |
| `SIGNAL_SAMPLES`, `SIGNAL_AXES` | 256, 3 | forme du signal (`SIGNAL_LEN` = 768) ; `SIGNAL_AXES 6` ajoute le gyroscope |
| `DECISION_MIN_CONFIDENCE` | 0.60 | sous cette probabilité, `RESULTAT ? pas reconnu` |
| `DECISION_REJECT_CLASS` | `"autre"` | classe jamais annoncée |

## 5. Outils PC

- **Collecte** : `tools/template_logger_gui.py` (outil commun `outils/`), avec l'affichage en courbes.
- **Reconnaissance** : l'outil générique
  [ST_Phelma_Hackathon_tools](https://github.com/JC-Toussaint/ST_Phelma_Hackathon_tools) lit les lignes
  `RESULTAT …` avec, dans son profil, la section :
  ```json
  "reconnaissance": {"motif": "^RESULTAT\\s+(?P<classe>\\S+)(?:\\s+(?P<confiance>\\d+)%)?", "rejet": ["?", "-"]}
  ```

## 6. Tests sur PC

```bash
cd tests
make test     # signal.c par défaut, fichiers communs aux deux projets, profils, outil commun, projets CubeIDE,
              # et parcours : les fichiers de exemples/ compilent et produisent des signaux
```

Sous Linux, WSL2 ou Windows (MSYS2) : voir « Tests » dans le README racine. **Si vous modifiez `signal.c`,
adaptez `tests/test_host.c`** : il décrit le comportement attendu, et vous évite de chercher un bogue sur
la carte.

## 7. Limites

- Le gabarit vise la **classification N-classes**, comme les deux projets.
- **En interrogation**, rien n'est gardé par le capteur : pendant l'envoi d'une ligne (0,3 s pour 768
  valeurs, 0,7 s pour 1536), les échantillons sont perdus, et le signal suivant commence après. Avec la
  FIFO, le capteur garde ses mesures, mais au-delà de sa capacité les plus anciennes sont écrasées
  (`signal_lost()`).
- **La FIFO, dans le projet IKS01A2, est lue registre par registre pour les trois capteurs** (LSM6DS0 :
  32 échantillons ; LSM6DSL : mots de 16 bits x, y, z ; LSM6DSO : mots étiquetés). Le projet IKS01A3 garde
  sa lecture par le BSP de ST.
- **Essayé sur la carte (2026-12-03)** : la baguette complète sur IKS01A2 (collecte, NanoEdge, reconnaissance,
  `baguette.py`) ; démarrage et lecture des capteurs sur IKS01A1 et IKS01A3 avec le projet IKS01A2. La table
  qui écoute complète sur IKS01A2 avec le projet IKS01A2 (FIFO à 1673 ech/s, collecte, NanoEdge, `piano.py`) ;
  sa lecture par FIFO sur IKS01A1 et IKS01A3 reste à essayer sur la carte.
