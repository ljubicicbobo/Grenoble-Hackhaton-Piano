# Parcours d'une journée : construire « la Table qui écoute » à partir du gabarit

À la fin de la journée, une **table ordinaire** deviendra un **piano** : la carte, collée **sous** le plateau,
reconnaît **sur quelle zone** vous tapez du doigt, rien qu'aux vibrations qui traversent le bois, grâce à une
**IA que vous aurez entraînée vous-mêmes**. Une note par zone.

**Aucune connaissance préalable n'est supposée.** Suivez les étapes dans l'ordre, sans en sauter. Chaque
étape dit **quoi faire**, **ce que vous devez voir**, et propose des **expériences** : on change **un seul
réglage à la fois**, on observe, puis on revient à la valeur de départ. C'est ainsi qu'on comprend ce que
fait chaque réglage.

Les fichiers à recopier sont tout prêts dans [`exemples/table/`](exemples/table/) : vous n'avez pas à taper
de code, mais à **le lire et le comprendre**.

⚠️ **Ce projet lit le capteur par sa FIFO** : importez le projet **`NUCLEO_L476RG_IKS01A2_TEMPLATE`**, qui
reconnaît seul les cartes X-NUCLEO-IKS01A1, IKS01A2 et IKS01A3. Avec une IKS01A1, la cadence est de 952 Hz
(au lieu de 1667 Hz) : rien à changer, le message de démarrage l'indique.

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
| 9 h 40 | [2. Une tape, vue à 104 Hz](#2-une-tape-vue-à-104-hz) | vous comprenez pourquoi il faut aller plus vite |
| 10 h 15 | [3. Écouter vite : la FIFO à 1667 Hz](#3-écouter-vite--la-fifo-à-1667-hz) | 1667 mesures par seconde |
| 10 h 50 | [4. Déclencher sur une tape](#4-déclencher-sur-une-tape) | un signal par tape |
| 11 h 30 | [5. Des tapes propres](#5-des-tapes-propres) | calme, gravité retirée |
| 12 h 15 | *pause* | |
| 13 h 15 | [6. Collecter les exemples](#6-collecter-les-exemples) | un fichier CSV par zone |
| 14 h 15 | [7. Entraîner l'IA dans NanoEdge AI Studio](#7-entraîner-lia-dans-nanoedge-ai-studio) | une librairie à plus de 90 % |
| 15 h 00 | [8. La table reconnaît les zones](#8-la-table-reconnaît-les-zones) | `TAPE zone3 95%`, le piano joue |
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
6. 👉 Prévoir **le support** : une table en bois ou en aggloméré, ou une **planche** (une étagère) d'au moins
   60 cm ; de l'**adhésif double face épais** ou un petit serre-joint ; 4 **gommettes** numérotées.

✅ `python --version` répond, CubeIDE et NanoEdge AI Studio s'ouvrent.

---

## 1. Matériel et premier flash

*Durée : 40 minutes. Fichiers : aucun à modifier.*

### 1.1 Monter les cartes

1. ⚠️ Sortez les cartes de leur blister **avec précaution** : les broches, sous les cartes, sont pointues.
2. 👉 Notez le nom de la carte d'extension : **X-NUCLEO-IKS01A1, IKS01A2 ou IKS01A3** (c'est écrit dessus).
3. 👉 Enfichez-la sur la **NUCLEO-L476RG** : les connecteurs noirs s'emboîtent d'une seule façon.
4. 👉 Branchez le câble USB au PC. Pour l'instant, la carte reste **posée à plat sur la table**.

### 1.2 Créer votre projet

1. 👉 Dans l'Explorateur de fichiers, copiez le dossier `ST_Phelma_Hackathon_etudiants\mems_template` et collez-le
   dans le même dossier sous le nom **`ma_table`**.
2. 👉 Dans CubeIDE : *File > Import > General > Existing Projects into Workspace* → *Browse* →
   `ma_table\NUCLEO_L476RG_IKS01A2_TEMPLATE` (pour les trois cartes) → *Finish*.

⚠️ N'importez **que votre copie**. En cas de souci d'import, voir [`CUBEIDE_IMPORT.md`](../CUBEIDE_IMPORT.md).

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
puis **une ligne de 768 nombres toutes les 2,5 secondes**.

---

## 2. Une tape, vue à 104 Hz

*Durée : 35 minutes. Fichiers : aucun.*

1. 👉 **Fermez Tera Term** (un seul programme à la fois sur le port), puis dans PowerShell :
   ```
   cd $HOME\Documents\ST_Phelma_Hackathon_etudiants\ma_table
   python tools\template_logger_gui.py
   ```
2. 👉 *Connecter*. Toutes les 2,5 s, les **3 courbes** (ax, ay, az) du dernier signal s'affichent.

❓ **La carte est posée à plat, immobile. Pourquoi une courbe n'est-elle pas à 500 (zéro) ?**
<details><summary>Réponse</summary>

L'accéléromètre mesure aussi la **gravité** : 1 g (1000 mg) vers le haut, sur l'axe vertical de la carte.
Avec ±4 g, 1 unité = 8 mg : 1000 mg = 125 unités, donc `az` ≈ 500 + 125 = 625. Collée **sous** la table, la
carte sera à l'envers : `az` ≈ 375.
</details>

🧪 **Expérience 1 : une tape à 104 Hz**. Tapez franchement du doigt sur la table, à 20 cm de la carte, une
fois par signal.

| Observation |
|---|
| Voit-on la tape sur les courbes ? Combien d'échantillons dure-t-elle ? |
| Deux tapes identiques donnent-elles les mêmes courbes ? |

<details><summary>Ce qu'il faut retenir</summary>

Une tape fait vibrer le plateau pendant quelques **dizaines de millisecondes**, à des fréquences de quelques
**centaines de hertz**. À 104 mesures par seconde (une toutes les 10 ms), on n'en voit qu'un ou deux points,
au hasard de l'instant de la mesure : deux tapes identiques donnent des courbes différentes. Pour voir une
vibration, il faut mesurer **au moins deux fois plus vite** que sa fréquence la plus rapide (le **théorème de
Shannon**) : plus de 1000 fois par seconde.
</details>

---

## 3. Écouter vite : la FIFO à 1667 Hz

*Durée : 35 minutes. Fichiers : `Core/Inc/app_config.h`, `tools/profil_collecte.json`.*

❓ **Pourquoi ne pas simplement interroger le capteur 1667 fois par seconde ?**
<details><summary>Réponse</summary>

Interroger le capteur (lui demander « as-tu une nouvelle mesure ? », puis la lire) prend du temps sur le bus
I2C : vers 200 mesures par seconde, la carte ne suit plus, et une mesure qui n'est pas lue à temps est
**perdue**. Le capteur LSM6DSO sait **ranger lui-même** ses mesures dans une petite mémoire, sa **FIFO**
(*first in, first out*) ; la carte vient la vider par paquets. Aucune mesure n'est perdue, et la cadence est
exactement celle du capteur.
</details>

### 3.1 Recopier les fichiers

Depuis `ma_table\exemples\table\` :

| Fichier d'exemple | À copier vers (remplacer) |
|---|---|
| `app_config.h` | `Core\Inc\app_config.h` de votre projet |
| `profil_collecte.json` | `ma_table\tools\profil_collecte.json` |

On garde pour l'instant le `signal.c` du gabarit. *Refresh* (F5), *Project > Clean*, *Build*, *Run*.

❓ **Qu'est-ce qui a changé dans `app_config.h` ?**
<details><summary>Réponse</summary>

| Réglage | Avant | Après | Pourquoi |
|---|---|---|---|
| `IMU_READ_FIFO` | 0 | **1** | lecture par la FIFO, accéléromètre seul |
| `IMU_ODR_HZ` | 104 | **1667** | voir les vibrations (expérience 1) |
| `SIGNAL_SAMPLES`, `SIGNAL_AXES` | 256, 3 | **inchangés** | 256 / 1667 Hz ≈ **154 ms** : une tape entière |
| `IMU_ACC_FS_G` | 4 | **4** (inchangé) | une tape du doigt reste sous 4 g |

Plus un bloc `TAP_…` qui servira aux étapes 4 et 5.
</details>

✅ Tera Term : `# Pret. LSM6DSO lu par sa FIFO a 1667 Hz. …`, puis des lignes de 768 nombres, plusieurs par
seconde.

🧪 **Expérience 2 : une tape à 1667 Hz, en continu**. Tapez une fois par seconde, puis regardez une
vingtaine de signaux.

| Observation |
|---|
| Voit-on maintenant la vibration (un choc, puis une oscillation qui s'amortit) ? |
| Toutes les tapes sont-elles enregistrées ? Où tombent-elles dans la fenêtre ? |

<details><summary>Ce qu'il faut retenir</summary>

À 1667 Hz, la vibration est bien visible. Mais le gabarit découpe le temps en tranches de 154 ms, sans
savoir quand vous tapez : la tape tombe n'importe où, souvent coupée, et pendant que la carte envoie une
ligne (0,3 s), les tapes sont **perdues**. Il faut **démarrer la fenêtre au moment de la tape** : c'est
l'étape 4.
</details>

---

## 4. Déclencher sur une tape

*Durée : 40 minutes. Fichier : `Core/Src/signal.c`.*

👉 **Collez maintenant la carte sous la table** (ou la planche), à plat, fermement : adhésif double face
épais ou serre-joint. Le câble USB pend sans toucher la table. Ne la décollez plus de la journée.

❓ **La carte est sous la table, immobile. Comment savoir qu'une tape commence ?**
<details><summary>Réponse</summary>

Au repos, l'accélération est presque constante (la gravité, plus un petit bruit). Une tape la fait **s'écarter
de ce repos**. On calcule une **moyenne glissante** de l'accélération au repos, qui suit la gravité et les
dérives lentes ; une tape commence quand un axe s'en écarte de plus de `TAP_TRIGGER_MG` (80 mg). Un
**pré-déclenchement** garde les 32 échantillons précédents (19 ms) : le début du choc n'est pas perdu.
</details>

👉 Copiez `exemples\table\signal_v1.c` vers `Core\Src\signal.c` (renommer en `signal.c`). *Refresh*, *Build*,
*Run*.

### 4.1 Comprendre `signal_v1.c`, fonction par fonction

Ouvrez `Core/Src/signal.c` dans CubeIDE. Ce code tourne **1667 fois par seconde** : à chaque nouvel
échantillon (ax, ay, az, en mg), `app.c` appelle `signal_push()`. Lisez les fonctions dans cet ordre.

**① Le repos : `rest_update()` et `rest_mg()`.** Au repos, la carte mesure la gravité plus un petit bruit
(quelques mg). Pour savoir ce qu'est « le repos », on calcule une **moyenne glissante** : à chaque échantillon
calme, la moyenne avance d'**un 256ᵉ** de l'écart entre la nouvelle mesure et elle :

```
repos  ←  repos + (mesure − repos) / 256
```

Exemple sur l'axe z, carte à l'envers sous la table : repos = −1000 mg, nouvelle mesure = −992 mg (le bruit).
Le repos devient −1000 + 8 / 256 ≈ −999,97 mg : une mesure isolée ne le bouge presque pas. Mais si la
carte dérive lentement (la table qu'on pousse, la température), le repos suit en quelques centaines
d'échantillons, soit environ 0,15 s.

Le STM32 calcule ici en **entiers** : 8 / 256 donnerait 0, et la moyenne ne bougerait jamais. Le code garde
donc le repos **multiplié par 256** dans `rest[k]` (c'est le sens de `TAP_REST_SHIFT` = 8 : 2⁸ = 256). Ajouter
`mesure − repos` à `rest[k]`, c'est bien ajouter (mesure − repos) / 256 au repos, sans rien perdre.
`rest_mg(k)` fait l'inverse (`>> 8`, une division par 256) pour lire le repos en mg. Au tout premier
échantillon, le repos prend simplement la valeur mesurée (`rest_valid`).

**② L'écart : `deviation()`.** Elle compare la mesure au repos sur chacun des 3 axes (en valeur absolue) et
garde **le plus grand** écart. Exemple : repos (30, −15, −1000) mg, mesure (45, −10, −1120) mg → écarts 15, 5
et 120 → `deviation()` = 120 mg. C'est plus que `TAP_TRIGGER_MG` (80) : c'est une tape.

**③ Le tampon circulaire : `ring_put()` et `start_window()`.** Le tampon `ring` garde en permanence les
**32 derniers échantillons** (`TAP_PRETRIGGER`), comme un enregistreur qui tourne en boucle. `ring_head` est
la case où écrire le prochain ; après la case 31, on revient à la case 0 (c'est le `% TAP_PRETRIGGER`), en
écrasant le plus ancien. Quand une tape est détectée, `start_window()` recopie ces 32 échantillons, du plus
ancien au plus récent, au début de la fenêtre : on « remonte le temps » de 32 / 1667 ≈ 19 ms, et le tout
début du choc, encore sous le seuil, n'est pas perdu.

**④ Le chef d'orchestre : `signal_push()`.** Un `switch` sur l'**état** de la carte :

| État | Ce que fait `signal_push()` avec l'échantillon | État suivant |
|---|---|---|
| `ARMING` | met à jour le repos et le tampon | `ARMED`, tout de suite (dans cette version) |
| `ARMED` (prête) | si `deviation()` > 80 mg : `start_window()`, puis ajoute l'échantillon à la fenêtre ; sinon, met à jour le repos et le tampon | `RECORDING` si tape |
| `RECORDING` | ajoute l'échantillon à la fenêtre ; à 256 échantillons, met le signal à l'échelle et renvoie 1 | `ARMING` |

La mise à l'échelle (`signal_scale_acc()`) transforme des mg en nombres de 0 à 1000 : 500 = 0 mg, et 1 unité
= 8 mg (pleine échelle ±4 g). Ici, les valeurs sont **brutes** : az = −1000 mg (la gravité) donne
500 − 1000 / 8 = 375.

❓ **Pourquoi `signal_push()` ne met-elle pas le repos à jour pendant `RECORDING` ?**
<details><summary>Réponse</summary>

Pendant une tape, l'accélération s'écarte beaucoup du repos. Si on l'ajoutait à la moyenne, la tape
**déplacerait le repos**, et l'écart des échantillons suivants serait faux. Le repos ne suit que les
moments calmes (`ARMING`, et `ARMED` sans tape).
</details>

❓ **Dans une fenêtre de 256 échantillons, combien précèdent la tape, et combien de temps de la tape
enregistre-t-on ?**
<details><summary>Réponse</summary>

32 échantillons précèdent l'échantillon qui a déclenché (19 ms), puis celui-ci, puis 223 échantillons : la
tape et ses vibrations pendant 224 / 1667 ≈ 134 ms.
</details>

✅ Plus rien n'arrive sans tape ; l'interface affiche
`# En attente : pret, attente d'une tape (1667 ech/s)`.
✅ **Le nombre d'échantillons par seconde doit être proche de 1667.** Nettement moins : la carte ne vide pas
la FIFO assez vite (voir « Si ça ne marche pas »).
✅ Une tape → une ligne, avec un choc au début (après 32 échantillons calmes), puis une oscillation amortie.

🧪 **Expérience 3 : `TAP_TRIGGER_MG`**. Tapez **doucement**, puis **fort** ; posez une tasse sur la table.

| Valeur | Prédiction | Tapes douces détectées ? | Signaux sans tape (tasse, pas dans la pièce) ? |
|---|---|---|---|
| 30 | | | |
| 80 (départ) | | | |
| 300 | | | |

🧪 **Expérience 4 : deux défauts de la version 1**.
- **Frottez** la table du plat de la main pendant 3 secondes, ou tapotez très vite.
- Glissez un **livre sous un pied** de la planche (ou sous un côté de la carte) pour l'incliner, et comparez
  le niveau des courbes avant la tape.

| Observation |
|---|
| En frottant : combien de signaux ? Ressemblent-ils à des tapes ? |
| Carte inclinée : le niveau des courbes au repos a-t-il changé ? |

<details><summary>Ce qu'il faut retenir</summary>

1. La version 1 redémarre **aussitôt** après un signal : tant que la table vibre, elle enregistre signal sur
   signal, des morceaux de vibration qui ne sont pas des tapes.
2. Les valeurs sont **brutes** : la gravité y est, et elle change avec l'inclinaison de la carte. La même tape
   donne un signal différent si la carte est un peu de travers.

L'étape 5 corrige les deux.
</details>

---

## 5. Des tapes propres

*Durée : 45 minutes. Fichier : `Core/Src/signal.c`.*

❓ **Comment ne plus enregistrer les vibrations qui suivent une tape ?**
<details><summary>Réponse</summary>

En exigeant un **moment de calme** avant d'attendre la tape suivante : l'écart au repos doit rester sous
`TAP_CALM_MG` (25 mg) sur les 3 axes pendant `TAP_REST_MS` (200 ms). La carte passe ainsi par trois états :
**attente du calme** (« table encore agitée ») → **prête** (LED allumée en reconnaissance) →
**enregistrement**.
</details>

❓ **Comment rendre le signal indépendant de l'inclinaison de la carte ?**
<details><summary>Réponse</summary>

Au moment du déclenchement, on **fige** le repos (la moyenne glissante, c'est-à-dire la gravité vue par la
carte), et on le **retire** de toute la fenêtre. Le signal ne contient plus que la vibration : 500 = repos,
quelle que soit l'inclinaison.
</details>

### 5.1 La version finale du signal

👉 Copiez `exemples\table\signal.c` vers `Core\Src\signal.c` (il remplace la version 1). *Refresh*, *Build*,
*Run*.

**Ce qui change par rapport à la version 1** (le reste est identique : repos, écart, tampon circulaire) :

1. **L'état `ARMING` attend vraiment le calme.** `calm_count` compte les échantillons **calmes à la suite** :
   écart au repos sous `TAP_CALM_MG` (25 mg). Un seul échantillon agité le remet à 0. La carte ne passe à
   `ARMED` (prête) que quand `calm_count` atteint `REST_SAMPLES` : `TAP_REST_MS` × 1667 / 1000, soit
   200 ms × 1,667 ≈ **334 échantillons** calmes de suite.
2. **La gravité est retirée.** Au déclenchement, `start_window()` fige le repos du moment dans `base[3]`.
   À la mise à l'échelle, on retire `base` de chaque échantillon : `signal_scale_acc(win[i].az - base[2])`.
   Exemple : repos az = −1000 mg, pendant la tape az = −1120 mg → écart −120 mg → 500 − 120 / 8 = **485**.
   Au repos, tous les axes valent donc 500, quelle que soit l'inclinaison de la carte.

| État | Ce que fait `signal_push()` | État suivant |
|---|---|---|
| `ARMING` (« table encore agitée ») | met à jour le repos et le tampon, compte les échantillons calmes | `ARMED` après 334 échantillons calmes de suite |
| `ARMED` (prête) | comme la version 1 | `RECORDING` si tape |
| `RECORDING` | comme la version 1, puis valeurs **moins `base`** | `ARMING` |

✅ Au repos, les 3 courbes sont **à 500** ; une tape : un choc, puis une oscillation qui s'amortit autour de 500.
✅ En frottant la table : `# En attente : table encore agitee`, et aucun signal tant que ça vibre.

🧪 **Expérience 5 : `TAP_CALM_MG`**. Tapez 5 fois, à 1 seconde d'intervalle.

| Valeur | Prédiction | Tapes enregistrées sur 5 ? « table encore agitée » en permanence ? |
|---|---|---|
| 10 | | |
| 25 (départ) | | |
| 80 | | |

<details><summary>Ce qu'il faut retenir</summary>

Trop bas, le simple bruit du capteur (ou un ordinateur qui ventile sur la table) suffit à empêcher le calme :
la table n'est jamais prête. Trop haut, la fin d'une tape passe pour du calme et peut déclencher un faux
signal.
</details>

🧪 **Expérience 6 : l'inclinaison, version finale**. Refaites la 2ᵉ partie de l'expérience 4 (livre sous un
pied). Le niveau de repos des courbes change-t-il ?

### 5.2 Vérifier sur PC (facultatif, 5 minutes)

Dans le dépôt, `cd mems_template\tests` puis `make exemples` (WSL ou MSYS2, voir le README racine).

✅ `ok : parcours Table : … tapes decoupees sur le flux simule`.

---

## 6. Collecter les exemples

*Durée : 1 heure. Fichiers : aucun (mode collecte, `APP_MODE 0`).*

👉 Collez les **gommettes** sur le dessus de la table, **à au moins 15 cm** les unes des autres, et **pas de
façon symétrique** par rapport à la carte : deux zones à la même distance, de part et d'autre, donnent des
vibrations très semblables. Pour une rangée (un piano), mettez la carte sous **une extrémité** de la rangée.

📄 **D'où viennent les noms des classes ?** De la ligne `"classes"` du **profil de collecte**,
`tools\profil_collecte.json`, que vous avez copié depuis l'exemple : l'outil de collecte le lit au démarrage.

```json
"classes": ["zone1", "zone2", "zone3", "zone4", "autre"],
```

- **L'ordre donne les touches** : **1** `zone1`, **2** `zone2`, **3** `zone3`, **4** `zone4`, **5** `autre`.
- **Chaque nom devient un fichier** (`zone1.csv`…), puis une classe dans NanoEdge AI Studio.
- Pour vérifier, ouvrez le fichier avec un éditeur de texte (Bloc-notes, VS Code). C'est ici que, pour votre
  propre projet, vous écrirez vos classes : le profil du gabarit de départ contient `classe1`, `classe2`,
  `classe3`, à renommer. Gardez des noms simples : minuscules, sans accent ni espace.

1. 👉 `python tools\template_logger_gui.py`, *Connecter*.
2. 👉 **Commencez par 2 zones éloignées** : classe **1** (`zone1`), **Espace**, puis 50 tapes franches du bout
   du doigt au centre de la gommette, en attendant entre deux tapes que la ligne soit partie. Puis **2**
   (`zone2`).
3. 👉 Tape ratée (à côté, double tape) : **Retour arrière** la retire.
4. 👉 Lancez tout de suite un **premier benchmark** dans le Studio (étape 7) avec ces 2 zones : s'il les
   sépare, ajoutez `zone3`, `zone4`, puis `autre`.
5. 👉 **`autre`** (touche 5) : tout ce qui ne doit **pas** jouer de note : poser une tasse ou un livre, un
   coude, taper hors des gommettes, frotter la table.
6. 👉 Visez **100 à 200 tapes par zone**, avec plusieurs doigts, plusieurs forces, plusieurs personnes, en
   plusieurs séances. Une passe de test à part : `python tools\template_logger_gui.py --out test`.

✅ Dans `ma_table\tools\` : `zone1.csv` … `zone4.csv`, `autre.csv`, avec des nombres de lignes proches.

❓ **Pourquoi des tapes sur des zones différentes donnent-elles des vibrations différentes ?**
<details><summary>Réponse</summary>

L'onde d'une tape traverse le plateau jusqu'à la carte : elle arrive plus ou moins **vite**, plus ou moins
**atténuée**, et se mélange aux **échos** sur les bords et les pieds de la table, qui dépendent de l'endroit
tapé. Aucune formule simple ne relie ces courbes à la zone : c'est exactement le genre de motif qu'une IA
apprend à partir d'exemples.
</details>

---

## 7. Entraîner l'IA dans NanoEdge AI Studio

*Durée : 45 minutes.*

1. 👉 *Create new project* → **N-Class classification**.
2. 👉 *Target* : **STM32L476RG**.
3. 👉 *Sensor* : **Generic**, avec **3 axes**. Le Studio doit annoncer **256 points × 3 axes**.
4. 👉 *Signals* : *Add signal > From file* pour chaque CSV (séparateur : virgule). **Gardez les noms** :
   `zone1`… (lus par le piano) et `autre` (jamais annoncé par la carte).
5. 👉 *Benchmark*, puis *Validation* avec les fichiers de `tools\test\`.
6. 👉 *Deployment* : *Float ABI* **hard**, *FPU* **fpv4-sp-d16**, puis *Compile* : un fichier `.zip`.

✅ Le benchmark atteint **au moins 90 %** (*balanced accuracy*).

🧪 **Expérience 7 : le nombre de zones** (en relançant le benchmark)

| Classes | Benchmark | Zones confondues (matrice de confusion) |
|---|---|---|
| zone1, zone2 | | |
| zone1 à zone3 | | |
| zone1 à zone4, autre | | |

<details><summary>Ce qu'il faut retenir</summary>

Deux zones éloignées sont faciles ; plus il y a de zones, plus elles sont proches, et les zones **voisines**
se confondent. Sur une planche, 3 zones se distinguent facilement. Remèdes : écarter les gommettes, éviter
les symétries, collecter plus de tapes des zones confondues.
</details>

---

## 8. La table reconnaît les zones

*Durée : 40 minutes. Fichiers : `Core/Inc/NanoEdgeAI.h`, `Core/Src/libneai.a`, `Core/Src/decision.c`,
réglage `APP_MODE`.*

1. 👉 Depuis le `.zip` du Studio : `NanoEdgeAI.h` → `Core\Inc\`, `libneai.a` → `Core\Src\` (remplacer).
   **Gardez une copie du `.zip`** ailleurs.
2. 👉 Depuis `exemples\table\` : `decision.c` → `Core\Src\` (remplacer).
3. 👉 *Project > Properties > C/C++ Build > Settings > MCU GCC Compiler > Preprocessor*, *Add* : `APP_MODE=1`.
4. 👉 *Refresh*, *Project > Clean*, *Build*, *Run*. Ouvrez Tera Term.

✅ Le menu affiche les classes de votre librairie. Table au calme : **LED allumée = prête**. Une tape :
```
TAPE zone3 95%   (zone1 2% zone2 1% zone3 95% zone4 1% autre 1%)
```
✅ Touche **`r`** : `# Cadence mesuree : 1667 ech/s (attendu 1667)`.

### 8.1 Le piano

1. 👉 Copiez `exemples\table\piano.py` dans `ma_table\tools\`.
2. 👉 Fermez Tera Term, puis `python tools\piano.py` (sans carte : `python tools\piano.py --demo`), choisissez
   le port et cliquez sur **Connecter**. Pour placer les touches comme vos gommettes, par exemple 4 et 1 en
   haut, 3 et 2 en bas : `python tools\piano.py --grille "4 1, 3 2"`. Sans fenêtre : `--console`.

✅ Une note par zone tapée : do, ré, mi, fa ; la touche de la zone s'allume.

❓ **Que signifient les trois sortes de lignes ?**
<details><summary>Réponse</summary>

| Ligne | Signification |
|---|---|
| `TAPE zone3 95% (…)` | zone reconnue : probabilité ≥ `DECISION_MIN_CONFIDENCE` (60 %) ; le piano joue |
| `TAPE ? pas reconnue (zone2 45%) (…)` | l'IA hésite ; le piano ne joue rien |
| `TAPE - (autre chose) (…)` | classe `autre` : jamais annoncée ; le piano ne joue rien |
</details>

---

## 9. Améliorer la reconnaissance

*Durée : 1 heure.* Faites **20 tapes** (5 par zone) et comptez : bonnes, erreurs, « ? ».

🧪 **Expérience 8 : `DECISION_MIN_CONFIDENCE`** (sans recollecter)

| Valeur | Bonnes / 20 | Erreurs | « ? » |
|---|---|---|---|
| 0.40 | | | |
| 0.60 (départ) | | | |
| 0.85 | | | |

🧪 **Expérience 9 : un autre doigt, une autre personne**

| Qui, comment | Bonnes / 20 |
|---|---|
| vous, index | |
| vous, avec l'ongle ou le poing | |
| une personne qui n'a pas collecté | |

<details><summary>Ce qu'il faut retenir</summary>

Une tape du poing ou de l'ongle ne fait pas vibrer la table comme une tape du doigt. Si une façon de taper
doit marcher, elle doit être **dans la collecte**. Plus de personnes et de façons de taper : c'est presque
toujours le levier le plus efficace.
</details>

🧪 **Expérience 10 : la table change**. Posez un objet lourd (une pile de livres) au milieu de la table, puis
refaites les 20 tapes.

<details><summary>Ce qu'il faut retenir</summary>

Un poids change la façon dont le plateau vibre : la reconnaissance se dégrade. Le modèle ne vaut que pour
**cette table, dans cet état, avec la carte à cette place**. Présentez-le comme un **étalonnage** : table
déplacée, carte décollée, objets lourds ajoutés : on recollecte.
</details>

---

## 10. Préparer la démonstration

- **Fixez tout** : la carte sous la table, les gommettes, et rien de lourd ne bouge sur la table.
- Préparez **une phrase par étape** : pourquoi 1667 Hz (Shannon), la FIFO, le déclenchement et le repos,
  l'attente du calme, la gravité retirée, l'entraînement, vos mesures.
- Montrez une **mesure chiffrée** : « 18 tapes sur 20 bien reconnues, par une personne qui n'a pas collecté ».
- Idées pour aller plus loin : plus de zones, une mélodie à jouer, une serrure à code (une suite de zones),
  un clavier sur une porte (voir [`idees_tof_nanoedge.md`](../idees_tof_nanoedge.md)).

---

## Si ça ne marche pas

| Ce que vous voyez | Cause et solution |
|---|---|
| `# ERREUR : init du capteur …` | carte d'extension mal enfoncée (le message liste ce qui répond sur le bus I2C) |
| Cadence (`ech/s`) bien en dessous de 1667 | la carte ne vide pas la FIFO assez vite : passer à 833 Hz (`IMU_ODR_HZ`) et 128 échantillons (`SIGNAL_SAMPLES`, profil, Studio) |
| `# En attente : table encore agitee` en permanence | une vibration permanente (ordinateur, ventilateur) : l'éloigner, ou `TAP_CALM_MG` à 40 |
| Des tapes douces ignorées | `TAP_TRIGGER_MG` à 50 (expérience 3) |
| Courbes collées à 0 ou à 1000 | saturation : `IMU_ACC_FS_G` à 8 (et recollecter) |
| `#error "La librairie NanoEdge n'attend pas SIGNAL_LEN valeurs"` | le projet du Studio n'est pas « Generic, 3 axes, 256 points » |
| `undefined reference to neai_…` | `libneai.a` et `NanoEdgeAI.h` ne viennent pas du même `.zip` |
| `cannot find -lneai` | `Core\Src\libneai.a` manque : la librairie est liée même en collecte |
| Aucune ligne `TAPE` | la carte est en collecte : `APP_MODE=1` (étape 8) |
| Le piano ne joue rien | fermer Tera Term ; les classes doivent s'appeler `zone1`… |
| « Not able to get mcu target » au débogage | voir [`CUBEIDE_IMPORT.md`](../CUBEIDE_IMPORT.md) |
