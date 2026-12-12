# Parcours d'une journée : construire « la Baguette magique » à partir du gabarit

À la fin de la journée, vous tiendrez la carte comme une **baguette magique** : vous tracez un geste dans
l'air (un **cercle**, un **Z**, un **V**, une **frappe**), et une **IA que vous aurez entraînée vous-mêmes**
le reconnaît, sur la carte, sans PC.

**Aucune connaissance préalable n'est supposée.** Suivez les étapes dans l'ordre, sans en sauter. Chaque
étape dit **quoi faire**, **ce que vous devez voir**, et propose des **expériences** : on change **un seul
réglage à la fois**, on observe, puis on revient à la valeur de départ. C'est ainsi qu'on comprend ce que
fait chaque réglage.

Les fichiers à recopier sont tout prêts dans [`exemples/baguette/`](exemples/baguette/) : vous n'avez pas à
taper de code, mais à **le lire et le comprendre**.

📖 **Pour lire ce parcours mis en forme** (tableaux, réponses à déplier) : ouvrez-le sur la page GitHub du
dépôt, ou dans Visual Studio Code (**Ctrl+Maj+V**). Dans un éditeur de texte simple (Bloc-notes), il reste
lisible, mais les `**`, les `|` des tableaux et les balises `<details>` apparaissent tels quels.

### Les symboles

| Symbole | Signification |
|---|---|
| 👉 | une action à faire |
| ✅ | un contrôle : vous devez voir cela avant de continuer ; sinon, voir « Si ça ne marche pas » |
| 🧪 | une expérience : notez votre **prédiction** avant d'essayer, puis ce que vous **observez** |
| ❓ | une question : cherchez la réponse en équipe, puis dépliez la réponse proposée |
| ⚠️ | un piège fréquent |

### Le programme de la journée

| Heure | Étape | Résultat |
|---|---|---|
| 9 h 00 | [1. Matériel et premier flash](#1-matériel-et-premier-flash) | la carte envoie des mesures |
| 9 h 40 | [2. Ce que mesure l'accéléromètre](#2-ce-que-mesure-laccéléromètre) | vous savez lire les courbes |
| 10 h 15 | [3. Six courbes : le gyroscope](#3-six-courbes--le-gyroscope) | les mouvements de la baguette, en continu |
| 10 h 45 | [4. Déclencher sur le mouvement](#4-déclencher-sur-le-mouvement) | un signal par geste |
| 11 h 30 | [5. Des gestes alignés](#5-des-gestes-alignés) | le début du geste n'est plus perdu |
| 12 h 15 | *pause* | |
| 13 h 15 | [6. Collecter les exemples](#6-collecter-les-exemples) | 5 fichiers CSV |
| 14 h 15 | [7. Entraîner l'IA dans NanoEdge AI Studio](#7-entraîner-lia-dans-nanoedge-ai-studio) | une librairie à plus de 90 % |
| 15 h 00 | [8. La baguette reconnaît les gestes](#8-la-baguette-reconnaît-les-gestes) | `GESTE cercle 97%` |
| 15 h 40 | [9. Améliorer la reconnaissance](#9-améliorer-la-reconnaissance) | des mesures pour choisir |
| 16 h 45 | [10. Préparer la démonstration](#10-préparer-la-démonstration) | |

---

## 0. Avant le jour J (à faire chez soi, 1 heure)

1. 👉 **STM32CubeIDE** (st.com, compte myST gratuit) : l'éditeur et le compilateur du programme de la carte.
2. 👉 **NanoEdge AI Studio** (stm32ai.st.com, formulaire, licence reçue par courriel). Lancez-le une fois.
3. 👉 **Python 3** (python.org, cocher « Add Python to PATH »), puis dans PowerShell : `pip install pyserial`
4. 👉 **Tera Term** : un terminal série, pour lire ce qu'écrit la carte.
5. 👉 Récupérer le dépôt **sur le disque Windows**, par exemple dans `Documents` :
   ```
   cd $HOME\Documents
   git clone https://github.com/jonathanmisuel/ST_Phelma_Hackathon_etudiants.git
   ```
6. 👉 Prévoir un **câble USB long** (1,5 à 2 m) : il laisse plus de liberté pour les gestes.

✅ `python --version` répond, CubeIDE et NanoEdge AI Studio s'ouvrent.

---

## 1. Matériel et premier flash

*Durée : 40 minutes. Fichiers : aucun à modifier.*

### 1.1 Monter les cartes, et les respecter

1. ⚠️ Sortez les cartes de leur blister **avec précaution** : les broches, sous les cartes, sont pointues.
2. 👉 Regardez la carte d'extension : est-ce une **X-NUCLEO-IKS01A2** ou une **X-NUCLEO-IKS01A3** ? (C'est
   écrit dessus.) **Notez-le** : il y a un projet pour chacune.
3. 👉 Enfichez-la sur la **NUCLEO-L476RG** : les connecteurs noirs s'emboîtent d'une seule façon.
4. 👉 Collez un petit morceau d'adhésif marqué **« haut / avant »** sur la carte : vous la tiendrez **toujours
   dans le même sens**.
5. 👉 Branchez le câble USB au PC.

> ⚠️ **La baguette, ce sont deux cartes électroniques.** Ne **jamais** la taper sur la table, un objet ou une
> personne : tous les gestes, frappe comprise, **s'arrêtent dans l'air**. Tenez-la fermement par les bords,
> ne la faites pas tournoyer par le câble. Vérifiez de temps en temps que la carte d'extension est bien
> enfoncée.

### 1.2 Créer votre projet

1. 👉 Dans l'Explorateur de fichiers, copiez le dossier `ST_Phelma_Hackathon_etudiants\mems_template` et collez-le
   dans le même dossier sous le nom **`ma_baguette`**.
2. 👉 Dans CubeIDE : *File > Import > General > Existing Projects into Workspace* → *Browse* →
   `ma_baguette\NUCLEO_L476RG_IKS01A2_TEMPLATE` **ou** `…_IKS01A3_TEMPLATE`, **selon votre carte** → *Finish*.

⚠️ N'importez **que votre copie**, et que le projet de **votre** carte. En cas de souci d'import, voir
[`CUBEIDE_IMPORT.md`](../CUBEIDE_IMPORT.md).

Dans la suite, « votre projet » désigne `ma_baguette\NUCLEO_L476RG_IKS01Ax_TEMPLATE\`.

### 1.3 Compiler et flasher

1. 👉 Sélectionnez le projet, puis le marteau (*Build*) : `Build Finished. 0 errors`.
2. 👉 Bouton *Run* (flèche verte) : le programme est copié dans la carte (« flasher »).
3. 👉 Tera Term : *Série*, le port « STLink », *Configuration > Port série* : **115200** bauds. Bouton **noir**
   (RESET) de la carte.

✅ Vous lisez :
```
# Gabarit MEMS : mode COLLECTE (une ligne CSV par signal)
# Pret. LSM6DSO interroge a 104 Hz. Un signal = 256 echantillons x 3 axes (ax,ay,az), valeurs 0..1000 (500 = zero)
```
(`LSM6DSL` avec une IKS01A2), puis **une ligne de 768 nombres toutes les 2,5 secondes**.

❓ **Que signifie « 104 Hz » et « 256 échantillons » ?**
<details><summary>Réponse</summary>

Le capteur mesure l'accélération **104 fois par seconde** (une mesure = un **échantillon** : 3 nombres, ax,
ay, az). La carte en réunit 256, soit 256 / 104 ≈ **2,5 s**, puis les envoie d'un coup : 256 × 3 = 768
nombres. C'est un **signal** : ce que l'IA recevra pour décider.
</details>

---

## 2. Ce que mesure l'accéléromètre

*Durée : 35 minutes. Fichier : `Core/Inc/app_config.h`.*

1. 👉 **Fermez Tera Term** (un seul programme à la fois sur le port), puis dans PowerShell :
   ```
   cd $HOME\Documents\ST_Phelma_Hackathon_etudiants\ma_baguette
   python tools\template_logger_gui.py
   ```
2. 👉 Choisissez le port, *Connecter*. Toutes les 2,5 s, les **3 courbes** du dernier signal s'affichent.

🧪 **Expérience 1 : la gravité**. Posez la carte à plat, immobile, puis retournez-la, puis posez-la sur la
tranche. Notez la valeur de chaque courbe.

| Position | Prédiction | ax | ay | az |
|---|---|---|---|---|
| à plat | | | | |
| retournée | | | | |
| sur la tranche | | | | |

<details><summary>Ce qu'il faut retenir</summary>

Même **immobile**, l'accéléromètre mesure **1 g** (la gravité, 1000 mg), vers le haut : à plat, `az` ≈ 625
(500 = zéro ; avec ±4 g, 1 unité = 8 mg, donc 1000 mg = 125 unités) ; retournée, 375 ; sur la tranche, c'est
`ax` ou `ay` qui porte la gravité. L'accéléromètre dit donc **comment la carte est inclinée**, en plus de ses
mouvements. C'est pourquoi il faut tenir la baguette **toujours dans le même sens**.
</details>

🧪 **Expérience 2 : la pleine échelle `IMU_ACC_FS_G`**. Dans `Core/Inc/app_config.h`, changez la valeur,
*Build*, *Run*, reconnectez l'interface, puis faites une **frappe** vive (dans l'air !). Remettez 4 ensuite.

| Valeur | Prédiction | Les courbes plafonnent-elles (bloquées à 0 ou à 1000) ? La carte immobile : courbes plates ou bruitées ? |
|---|---|---|
| 2 | | |
| 4 (départ) | | |
| 16 | | |

<details><summary>Ce qu'il faut retenir</summary>

Le signal va toujours de 0 à 1000, quelle que soit l'échelle. Avec ±2 g, 1 unité = 4 mg : très fin, mais une
frappe (plusieurs g) **sature** — la courbe reste collée à 1000, l'information est perdue. Avec ±16 g,
1 unité = 32 mg : rien ne sature, un peu moins de finesse. Une frappe de baguette dépasse 8 g : on prendra
**16 g**.
</details>

---

## 3. Six courbes : le gyroscope

*Durée : 30 minutes. Fichiers : `Core/Inc/app_config.h`, `tools/profil_collecte.json`.*

❓ **Un cercle tracé avec la baguette : qu'est-ce qui change, à part la position ?**
<details><summary>Réponse</summary>

La baguette **tourne** sur elle-même. L'accéléromètre mesure mal les rotations (il voit surtout la gravité
qui change de direction) ; le **gyroscope**, lui, mesure directement la **vitesse de rotation** autour des
3 axes (`gx, gy, gz`, en degrés par seconde). Avec les deux, on a 6 courbes par geste.
</details>

### 3.1 Recopier les fichiers

Depuis `ma_baguette\exemples\baguette\` :

| Fichier d'exemple | À copier vers (remplacer) |
|---|---|
| `app_config.h` | `Core\Inc\app_config.h` de votre projet |
| `profil_collecte.json` | `ma_baguette\tools\profil_collecte.json` |

On garde pour l'instant le `signal.c` du gabarit. *Refresh* (F5), *Project > Clean*, *Build*, *Run*.

❓ **Qu'est-ce qui a changé dans `app_config.h` ?**
<details><summary>Réponse</summary>

| Réglage | Avant | Après | Pourquoi |
|---|---|---|---|
| `IMU_ACC_FS_G` | 4 | **16** | les frappes ne saturent plus (expérience 2) |
| `SIGNAL_AXES` | 3 | **6** | accéléromètre et gyroscope |
| `SIGNAL_LEN` | 768 | **1536** | 256 échantillons × 6 axes |
| `IMU_ODR_HZ`, `SIGNAL_SAMPLES` | 104, 256 | **inchangés** | un geste dure moins de 2,5 s |

Plus un bloc `WAND_…` qui servira aux étapes 4 et 5. Le profil de collecte annonce maintenant 6 courbes et
les 5 classes de la baguette.
</details>

✅ Tera Term : « … 256 echantillons x 6 axes (ax,ay,az,gx,gy,gz) » ; l'interface montre **6 courbes**.

🧪 **Expérience 3 : un geste en continu**. Tracez un **cercle** franc, plusieurs fois, sans vous soucier du
rythme de la carte.

| Observation |
|---|
| Où se trouve le cercle dans la fenêtre de 2,5 s : au début, au milieu, à la fin ? Toujours au même endroit ? |
| Arrive-t-il qu'un cercle soit coupé entre deux signaux ? |

<details><summary>Ce qu'il faut retenir</summary>

Le gabarit découpe le temps en **tranches de 2,5 s**, sans savoir quand vous faites un geste. Le cercle tombe
n'importe où dans la tranche, parfois coupé en deux. Pour l'IA, le même geste donne alors des signaux très
différents : il faudrait le lui apprendre à toutes les positions possibles. Il faut **démarrer la fenêtre
au début du geste** : c'est l'étape 4.
</details>

---

## 4. Déclencher sur le mouvement

*Durée : 45 minutes. Fichier : `Core/Src/signal.c`.*

❓ **Comment la carte peut-elle savoir qu'un geste commence ?**
<details><summary>Réponse</summary>

Quand la baguette **bouge franchement** :
- le gyroscope tourne vite : la **norme** `√(gx² + gy² + gz²)` dépasse `WAND_TRIGGER_DPS` (150 °/s) ;
- ou l'accélération s'écarte de **1 g** (la gravité seule) de plus de `WAND_TRIGGER_MG` (600 mg).

On utilise des **normes** : elles ne dépendent pas de l'inclinaison de la baguette. Immobile, la norme de
l'accélération vaut toujours 1 g, quelle que soit l'orientation.
</details>

👉 Copiez `exemples\baguette\signal_v1.c` vers `Core\Src\signal.c` de votre projet (renommer en `signal.c`).
*Refresh*, *Build*, *Run*.

### 4.1 Comprendre `signal_v1.c`

Ouvrez `Core/Src/signal.c` dans CubeIDE. Ce code tourne **104 fois par seconde** : à chaque nouvel
échantillon (ax, ay, az en mg ; gx, gy, gz en millidegrés par seconde), `app.c` appelle `signal_push()`.

**① Le mouvement franc : `is_moving()`.** Elle calcule deux **normes** (la longueur d'un vecteur à 3
composantes, √(x² + y² + z²)) :
- la norme du gyroscope : la vitesse de rotation, quel que soit l'axe ;
- la norme de l'accélération : immobile, elle vaut toujours 1 g (la gravité seule), quelle que soit
  l'inclinaison.

Le geste commence si la rotation dépasse `WAND_TRIGGER_DPS` (150 °/s), **ou** si l'accélération sort de
1 g ± `WAND_TRIGGER_MG` (de 400 à 1600 mg). Exemple : gyroscope (100, 120, 0) °/s → norme
√(100² + 120²) ≈ 156 °/s > 150 : mouvement.

Pourquoi le code compare-t-il des **carrés** (`g2 > sq(WAND_TRIGGER_DPS * 1000)`) ? Comparer √a à b revient
à comparer a à b², et une racine carrée coûte cher au microcontrôleur. Le `* 1000` vient des unités : le
gyroscope donne des millidegrés par seconde.

**② `signal_push()`.** Tant que `samples` vaut 0, elle attend : un échantillon sans mouvement franc est
ignoré. Au premier mouvement, elle range chaque échantillon dans `sig_buf` (6 valeurs mises à l'échelle :
ax, ay, az, gx, gy, gz), et au 256ᵉ, elle copie le signal dans `sig_ready`, remet `samples` à 0 et renvoie 1.

La mise à l'échelle donne des nombres de 0 à 1000, 500 = zéro : 1 unité = 32 mg (±16 g) pour
l'accélération, 4 °/s (±2000 °/s) pour le gyroscope. Exemple : la gravité, 1000 mg, donne
500 + 1000 / 32 ≈ 531.

✅ Plus rien n'arrive tant que la baguette est immobile ; Tera Term affiche
`# En attente : fais un geste (104 ech/s)`. Un geste → une ligne, qui part 2,5 s après le début du geste.

🧪 **Expérience 4 : `WAND_TRIGGER_DPS`** (dans `app_config.h`). Faites des gestes **lents** puis **vifs**,
et posez la baguette sur la table.

| Valeur | Prédiction | Gestes lents détectés ? | Signaux sans geste (en posant la baguette) ? |
|---|---|---|---|
| 50 | | | |
| 150 (départ) | | | |
| 400 | | | |

<details><summary>Ce qu'il faut retenir</summary>

Trop bas, le moindre mouvement (poser, reprendre la baguette) déclenche un signal ; trop haut, les gestes
doux sont ignorés. 150 °/s sépare bien un geste volontaire d'un mouvement de la main au repos.
</details>

🧪 **Expérience 5 : deux défauts**. Regardez attentivement les courbes d'un **zigzag** vif, puis enchaînez
les gestes **sans pause**.

| Observation |
|---|
| Au tout début de la fenêtre, les courbes partent-elles de zéro, ou le geste est-il déjà commencé ? |
| En enchaînant sans pause, un geste donne-t-il parfois **deux** signaux ? Le second ressemble-t-il à un geste ? |

<details><summary>Ce qu'il faut retenir</summary>

1. Le seuil est franchi **après** le vrai début du geste (la baguette accélère progressivement) : les
   premières dizaines de millisecondes sont **perdues**, et pas toujours la même quantité.
2. La **fin** d'un geste, encore agitée, peut redéclencher une fenêtre : un faux geste, qui ressemble à un
   morceau de geste.

L'étape 5 corrige les deux.
</details>

---

## 5. Des gestes alignés

*Durée : 45 minutes. Fichier : `Core/Src/signal.c`.*

❓ **Comment garder le début du geste, qui était sous le seuil ?**
<details><summary>Réponse</summary>

Avec un **pré-déclenchement** : en permanence, un **tampon circulaire** garde les `WAND_PRETRIGGER` (16)
derniers échantillons, environ 150 ms. Quand le seuil est franchi, la fenêtre commence **avec eux**. Le
geste démarre ainsi toujours au même endroit de la fenêtre, juste après ces 16 échantillons de « calme ».
C'est ce que font les appareils photo qui enregistrent « un peu avant » d'appuyer.
</details>

❓ **Comment éviter qu'une fin de geste en déclenche un autre ?**
<details><summary>Réponse</summary>

En exigeant un **moment de calme** avant d'attendre le geste suivant : gyroscope sous `WAND_CALM_DPS`
(40 °/s) et accélération à moins de `WAND_CALM_MG` (150 mg) de 1 g, pendant `WAND_REST_MS` (300 ms). La
baguette passe ainsi par trois états : **attente du calme** → **prête** (LED allumée en reconnaissance) →
**enregistrement**.
</details>

### 5.1 La version finale du signal

👉 Copiez `exemples\baguette\signal.c` vers `Core\Src\signal.c` (il remplace la version 1). *Refresh*,
*Build*, *Run*.

**Ce qui change par rapport à la version 1** :

1. **`is_calm()`**, l'inverse de `is_moving()` avec des seuils plus bas : rotation sous `WAND_CALM_DPS`
   (40 °/s) **et** accélération à moins de `WAND_CALM_MG` (150 mg) de 1 g.
2. **Le tampon circulaire** `ring` garde en permanence les **16 derniers échantillons** (`WAND_PRETRIGGER`),
   comme un enregistreur qui tourne en boucle. `ring_put()` écrit dans la case `ring_head` ; après la
   dernière case, on revient à la case 0 (le `% WAND_PRETRIGGER`), en écrasant la plus ancienne. Au
   déclenchement, `start_window()` recopie ces 16 échantillons, du plus ancien au plus récent, au début de la
   fenêtre : on « remonte le temps » de 16 / 104 ≈ 150 ms.
3. **Trois états** dans `signal_push()` :

| État | Ce que fait `signal_push()` avec l'échantillon | État suivant |
|---|---|---|
| `ARMING` (« immobilise la baguette ») | le range dans le tampon ; compte les échantillons calmes **à la suite** (`calm_count`, remis à 0 par un seul échantillon agité) | `ARMED` après `REST_SAMPLES` = 300 ms × 104 / 1000 ≈ **32** échantillons calmes de suite |
| `ARMED` (« baguette prête ») | si `is_moving()` : `start_window()`, puis ajoute l'échantillon ; sinon, le range dans le tampon | `RECORDING` si mouvement |
| `RECORDING` | ajoute l'échantillon à la fenêtre ; à 256, met le signal à l'échelle et renvoie 1 | `ARMING` |

❓ **Dans la fenêtre de 256 échantillons, où commence le geste ?**
<details><summary>Réponse</summary>

Après les 16 échantillons du tampon (150 ms avant le seuil), donc **toujours au même endroit** : c'est ce
qui rend les gestes comparables pour l'IA. Le geste lui-même dispose ensuite de 240 échantillons, soit
2,3 s.
</details>

✅ Tera Term (ou le bas de l'interface) : `# En attente : immobilise la baguette un instant`, puis, baguette
immobile, `# En attente : baguette prete, fais un geste`.
✅ Dans l'interface, chaque geste commence **au même endroit**, juste après un court moment plat ; aucun
faux geste en enchaînant.

🧪 **Expérience 6 : `WAND_PRETRIGGER`**. Regardez le début des courbes d'un zigzag.

| Valeur | Prédiction | Le début du geste est-il complet ? Combien de « plat » avant ? |
|---|---|---|
| 1 | | |
| 16 (départ) | | |
| 64 | | |

<details><summary>Ce qu'il faut retenir</summary>

Avec 1, on retrouve le défaut de la version 1. Avec 64 (0,6 s), le début est complet mais un quart de la
fenêtre est du calme inutile, et la fin des gestes longs (le Z) risque d'être **coupée**. 16 est un compromis.
</details>

🧪 **Expérience 7 : `WAND_REST_MS`**. Enchaînez 5 cercles le plus vite possible.

| Valeur | Combien de cercles enregistrés sur 5 ? Des faux gestes ? |
|---|---|
| 0 | |
| 300 (départ) | |
| 1000 | |

### 5.2 Vérifier sur PC (facultatif, 5 minutes)

Dans le dépôt, `cd mems_template\tests` puis `make exemples` (WSL ou MSYS2, voir le README racine).

✅ `ok : parcours Baguette : … gestes decoupes sur le flux simule`.

---

## 6. Collecter les exemples

*Durée : 1 heure. Fichiers : aucun (mode collecte, `APP_MODE 0`).*

Tout le monde doit faire **les mêmes gestes, de la même façon**, devant soi, dans un plan vertical, en
environ 1 s, la baguette tenue avec le repère « haut / avant » :

| Classe | Geste |
|---|---|
| `cercle` | un cercle complet, **dans le sens des aiguilles d'une montre**, en partant du haut |
| `zigzag` | la lettre **Z** : trait vers la droite, diagonale vers le bas à gauche, trait vers la droite |
| `frappe` | un coup sec **vers le bas**, avec un **arrêt net dans l'air** (jamais sur la table) |
| `v` | la lettre **V** : diagonale vers le bas à droite, puis vers le haut à droite |
| `autre` | tout ce qui ne doit **pas** être reconnu : se gratter la tête, poser et reprendre la baguette, gestes hésitants |

📄 **D'où viennent les noms des classes ?** De la ligne `"classes"` du **profil de collecte**,
`tools\profil_collecte.json`, que vous avez copié depuis l'exemple : l'outil de collecte le lit au démarrage.

```json
"classes": ["cercle", "zigzag", "frappe", "v", "autre"],
```

- **L'ordre donne les touches** : **1** `cercle`, **2** `zigzag`, **3** `frappe`, **4** `v`, **5** `autre`.
- **Chaque nom devient un fichier** (`cercle.csv`…), puis une classe dans NanoEdge AI Studio.
- Pour vérifier, ouvrez le fichier avec un éditeur de texte (Bloc-notes, VS Code). C'est ici que, pour votre
  propre projet, vous écrirez vos classes : le profil du gabarit de départ contient `classe1`, `classe2`,
  `classe3`, à renommer. Gardez des noms simples : minuscules, sans accent ni espace.

1. 👉 `python tools\template_logger_gui.py`, *Connecter*.
2. 👉 Classe **1** (`cercle`), **Espace** : 50 gestes par passe. Entre deux gestes, **immobilisez** la
   baguette un instant (le message « baguette prête » apparaît).
3. 👉 Geste raté (mauvais geste, coupé à droite des courbes) : **Retour arrière** le retire.
4. 👉 Recommencez pour **2** zigzag, **3** frappe, **4** v, **5** autre.
5. 👉 **Plusieurs séances** : refaites une passe de chaque classe plus tard, debout puis assis, avec une autre
   personne. Viser **150 gestes par classe**.
6. 👉 Une passe de test à part : `python tools\template_logger_gui.py --out test`, 10 gestes de chaque
   classe, **par quelqu'un qui n'a pas collecté**.

✅ Dans `ma_baguette\tools\` : `cercle.csv`, `zigzag.csv`, `frappe.csv`, `v.csv`, `autre.csv`, chacun avec
au moins 100 lignes. Dans `tools\test\` : les mêmes, 10 lignes chacun.

❓ **Faut-il faire les gestes toujours exactement pareil ?**
<details><summary>Réponse</summary>

Faites varier ce qui **ne doit pas compter** : la taille, la vitesse, la personne, debout ou assis. Gardez
ce qui **définit** le geste : son **sens** (un cercle dans l'autre sens est un autre geste pour le capteur)
et la tenue de la baguette. Et regardez les courbes : un geste **coupé** à la fin de la fenêtre, ou des
courbes qui **plafonnent**, apprendraient de mauvaises habitudes à l'IA.
</details>

👉 Facultatif : `augmenter.py` fabrique des **variantes réalistes** de vos gestes (plus lents, plus rapides,
baguette un peu de travers). Copiez `exemples\baguette\augmenter.py` dans `ma_baguette\tools\`, puis
`python tools\augmenter.py` : les variantes vont dans `tools\augmente\`. Elles ne remplacent pas une
collecte variée, et rendent le benchmark trop optimiste : jugez toujours sur les vrais gestes de test.

---

## 7. Entraîner l'IA dans NanoEdge AI Studio

*Durée : 45 minutes.*

1. 👉 *Create new project* → **N-Class classification**.
2. 👉 *Target* : **STM32L476RG**.
3. 👉 *Sensor* : **Generic**, avec **6 axes**. Pas *Accelerometer* : il refuse le gyroscope.
4. 👉 *Signals* : *Add signal > From file* pour chaque CSV de `tools\` (séparateur : virgule). Le Studio doit
   annoncer **256 points × 6 axes**. **Gardez les noms**, en particulier `autre`.
5. 👉 *Benchmark* (10 à 20 minutes), *Validation* avec les fichiers de `tools\test\`.
6. 👉 *Deployment* : *Float ABI* **hard**, *FPU* **fpv4-sp-d16**, puis *Compile* : un fichier `.zip`.

✅ Le benchmark atteint **au moins 90 %** (*balanced accuracy*), et la validation en reste proche.

❓ **La matrice de confusion montre des zigzags pris pour des V. Que faire ?**
<details><summary>Réponse</summary>

Les deux gestes ont des **diagonales** : leurs courbes se ressemblent. Remèdes, du plus efficace au moins
efficace : les faire **vraiment différents** (tracés plus grands, plus francs) ; une seule façon de faire
chaque geste pour tout le monde ; plus d'exemples de ces deux classes ; en dernier recours, changer de geste.
</details>

🧪 **Expérience 8 : une ou plusieurs séances** (en relançant le benchmark, puis la validation)

| Données d'entraînement | Benchmark | Validation (personne nouvelle) |
|---|---|---|
| 1 passe par classe, 1 personne | | |
| toutes les passes | | |

<details><summary>Ce qu'il faut retenir</summary>

Une seule séance donne souvent un benchmark **parfait** : les gestes d'une même passe se ressemblent tous.
Mais les gestes faits plus tard, autrement, sortent de ce que l'IA connaît. Lors du premier essai de la
baguette, une matrice de confusion parfaite cachait une reconnaissance médiocre sur la carte. **Seule la
validation sur des gestes jamais vus** dit la vérité.
</details>

---

## 8. La baguette reconnaît les gestes

*Durée : 40 minutes. Fichiers : `Core/Inc/NanoEdgeAI.h`, `Core/Src/libneai.a`, `Core/Src/decision.c`,
réglage `APP_MODE`.*

1. 👉 Depuis le `.zip` du Studio : `NanoEdgeAI.h` → `Core\Inc\`, `libneai.a` → `Core\Src\` (remplacer).
   **Gardez une copie du `.zip`** ailleurs.
2. 👉 Depuis `exemples\baguette\` : `decision.c` → `Core\Src\` (remplacer).
3. 👉 *Project > Properties > C/C++ Build > Settings > MCU GCC Compiler > Preprocessor*, *Add* : `APP_MODE=1`.
4. 👉 *Refresh*, *Project > Clean*, *Build*, *Run*. Ouvrez Tera Term.

✅ Le menu affiche les classes de votre librairie. Baguette immobile : **LED allumée = prête**. Un geste :
```
GESTE cercle 97%   (cercle 97% zigzag 1% frappe 0% v 1% autre 1%)
```
et la LED clignote.

❓ **Que signifient les trois sortes de lignes ?**
<details><summary>Réponse</summary>

| Ligne | Signification |
|---|---|
| `GESTE cercle 97% (…)` | reconnu : probabilité ≥ `DECISION_MIN_CONFIDENCE` (60 %) |
| `GESTE ? pas reconnu (zigzag 45%) (…)` | l'IA hésite : le geste ressemble trop peu aux exemples |
| `GESTE - (autre mouvement) (…)` | classe `autre` : un mouvement à ignorer, jamais annoncé |

Les probabilités entre parenthèses (une par classe, de somme 100 %) montrent les hésitations.
</details>

❓ **Qui fait quoi dans `decision.c` ?**
<details><summary>Réponse</summary>

| Fonction | Rôle |
|---|---|
| `decision_init()` | affiche le menu et les classes de la librairie |
| `decision_on_result()` | une ligne `GESTE …` par geste ; `autre` jamais annoncé ; éclair de la LED |
| `decision_loop()` | la LED : clignote après un geste reconnu, sinon allumée quand la baguette est prête |
| `decision_on_key()` | `h` : le menu |
</details>

---

## 9. Améliorer la reconnaissance

*Durée : 1 heure.* Faites **20 gestes** (4 de chaque classe sauf `autre`, plus 4 `autre`) et comptez : bons,
erreurs, « ? », « - ».

🧪 **Expérience 9 : `DECISION_MIN_CONFIDENCE`** (sans recollecter)

| Valeur | Bons / 20 | Erreurs | « ? » |
|---|---|---|---|
| 0.40 | | | |
| 0.60 (départ) | | | |
| 0.85 | | | |

<details><summary>Ce qu'il faut retenir</summary>

Un seuil bas accepte plus de gestes, dont des erreurs ; un seuil haut refuse les gestes douteux (plus de
« ? ») mais se trompe rarement. Pour une baguette qui lance des sorts, un « ? » vaut mieux qu'un mauvais sort.
</details>

🧪 **Expérience 10 : un nouvel utilisateur**. Quelqu'un qui n'a pas collecté fait les 20 gestes.

| Utilisateur | Bons / 20 |
|---|---|
| a collecté | |
| n'a pas collecté | |

<details><summary>Ce qu'il faut retenir</summary>

Si la personne nouvelle est bien moins reconnue, l'IA a appris **votre** façon de faire : collectez avec plus
de personnes et en plusieurs séances, puis régénérez la librairie. C'est presque toujours **le levier le plus
efficace**.
</details>

🧪 **Expérience 11 : la tenue de la baguette**. Faites 5 cercles la baguette **retournée** (repère en bas).

<details><summary>Ce qu'il faut retenir</summary>

Les axes du capteur tournent avec la carte : retournée, la gravité change de côté et plusieurs courbes
changent de signe. Pour le capteur, c'est un **autre geste**, que l'IA n'a jamais vu. D'où le repère
« haut / avant ».
</details>

---

## 10. Préparer la démonstration

- Préparez **une phrase par étape** : ce que mesurent l'accéléromètre et le gyroscope, la pleine échelle, le
  déclenchement, le pré-déclenchement et l'attente du calme, l'entraînement, vos mesures (expériences 8 à 10).
- Montrez une **mesure chiffrée** : « 18 gestes sur 20 reconnus, par une personne qui n'a pas collecté ».
- Idées pour aller plus loin : de nouveaux gestes, des touches du clavier ou un jeu sur le PC qui lisent les
  lignes `GESTE`, une baguette qui compte les sorts (voir [`idees_tof_nanoedge.md`](../idees_tof_nanoedge.md)).

---

## Si ça ne marche pas

| Ce que vous voyez | Cause et solution |
|---|---|
| `# ERREUR : init du capteur …` | carte d'extension mal enfoncée (la réenfoncer, RESET), ou projet de l'autre carte (IKS01A2 / IKS01A3) |
| Rien n'arrive en collecte, `# En attente : immobilise la baguette` en permanence | la baguette bouge encore : la poser un instant ; sinon augmenter `WAND_CALM_DPS` |
| Des signaux sans geste | `WAND_TRIGGER_DPS` ou `WAND_TRIGGER_MG` trop bas (expérience 4) |
| Courbes collées à 0 ou à 1000 | saturation : `IMU_ACC_FS_G` 16, `IMU_GYRO_FS_DPS` 2000 ; gestes moins violents |
| Dans l'interface : `Ligne ignorée : 768 valeurs au lieu de 1536` | la carte a encore l'ancien `app_config.h` (3 axes) : *Clean*, *Build*, *Run* |
| `#error "La librairie NanoEdge n'attend pas SIGNAL_LEN valeurs"` | le projet du Studio n'est pas « Generic, 6 axes, 256 points » |
| `undefined reference to neai_…` | `libneai.a` et `NanoEdgeAI.h` ne viennent pas du même `.zip` |
| `cannot find -lneai` | `Core\Src\libneai.a` manque : la librairie est liée même en collecte |
| Aucune ligne `GESTE` | la carte est en collecte : `APP_MODE=1` (étape 8) |
| L'interface ou Tera Term n'ouvre pas le port | fermer l'autre programme (un seul à la fois sur le port) |
| « Not able to get mcu target » au débogage | voir [`CUBEIDE_IMPORT.md`](../CUBEIDE_IMPORT.md) |
