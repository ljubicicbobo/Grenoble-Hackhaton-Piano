# Guide : construire son projet MEMS pas à pas, en questions et réponses

Ce guide accompagne le [gabarit MEMS](README.md) : de l'idée à une carte qui reconnaît des mouvements ou des
vibrations. Lisez chaque question, cherchez votre réponse, puis dépliez celle du guide.

**Première fois ?** Commencez par un parcours d'une journée, qui reconstruit un projet pas à pas :
[Baguette magique](PARCOURS_BAGUETTE.md) ou [Table qui écoute](PARCOURS_TABLE.md) ; revenez ensuite à ce
guide pour votre propre projet.

Le chemin, en résumé :
1. **Concevoir** : ce que la carte doit reconnaître, où la placer, quand produire un signal ;
2. **Mettre en place** : copier le gabarit, vérifier le capteur ;
3. **Le signal** (`Core/Src/signal.c`) : ce que voit l'IA ;
4. **Collecter** des exemples de chaque classe ;
5. **NanoEdge AI Studio** : générer la librairie ;
6. **La décision** (`Core/Src/decision.c`) : ce que fait la carte d'un résultat ;
7. **Tester et dépanner**.

---

## A. Concevoir

### 1. Que doit reconnaître votre projet ?

<details><summary>Réponse</summary>

Écrivez la **liste des classes** : 2 à 6 situations **différentes pour le capteur**, et une classe `autre`
pour tout ce qui ne doit rien déclencher. Exemples :
- une baguette : `cercle`, `zigzag`, `frappe`, `v`, `autre` ;
- une table : `zone1` … `zone4`, `autre` ;
- un podomètre intelligent : `marche`, `course`, `escalier`, `autre` ;
- une machine qui vibre : `normal`, `balourd`, `choc`.

Demandez-vous : **un humain qui verrait les courbes de l'accéléromètre** pourrait-il distinguer ces classes ?
Si deux classes se ressemblent pour le capteur, l'IA les confondra aussi.
</details>

### 2. Où placer la carte, et dans quel sens ?

<details><summary>Réponse</summary>

Le capteur mesure **ce que subit la carte** : ses mouvements (tenue à la main, fixée à un objet) ou les
vibrations du support où elle est collée. Donc :
- **fixez-la fermement** (adhésif double face épais, serre-joint) : une carte qui bouge sur son support crée
  ses propres vibrations ;
- **toujours dans le même sens** : les axes du capteur tournent avec elle. Marquez un repère « haut / avant » ;
- **même place pour la collecte et pour l'usage** : l'IA apprend ce qu'elle a vu.

⚠️ Une carte tenue à la main ne doit **jamais taper** un objet : tous les gestes s'arrêtent dans l'air.
</details>

### 3. À quelle vitesse le phénomène varie-t-il ? (cadence, durée du signal)

<details><summary>Réponse</summary>

La **cadence** (`IMU_ODR_HZ`) doit être au moins **deux fois** la fréquence la plus rapide du phénomène
(théorème de Shannon), et la **fenêtre** (`SIGNAL_SAMPLES / IMU_ODR_HZ`) doit contenir le phénomène entier.

| Phénomène | Fréquences | Cadence | Fenêtre |
|---|---|---|---|
| geste de la main | < 20 Hz | 104 Hz | 256 échantillons = 2,5 s |
| marche, course | 1 à 5 Hz | 52 Hz | 256 = 5 s (plusieurs pas) |
| tape sur une table | jusqu'à ~500 Hz | 1667 Hz (FIFO) | 256 = 154 ms |
| vibration d'une machine | dizaines à centaines de Hz | 833 à 3333 Hz (FIFO) | 256 à 1024 |

Jusqu'à 208 Hz, le gabarit **interroge** le capteur (accéléromètre et gyroscope) ; au-delà, il faut la
**FIFO** (`IMU_READ_FIFO 1`, accéléromètre seul ; IKS01A1 : 952 Hz au plus).
</details>

### 4. Faut-il le gyroscope ?

<details><summary>Réponse</summary>

L'accéléromètre mesure les **accélérations et la gravité** (donc l'inclinaison) ; le gyroscope mesure les
**rotations**. Pour des gestes (la baguette tourne autant qu'elle se déplace), le gyroscope aide beaucoup :
`SIGNAL_AXES 6`. Pour des vibrations ou des chocs, l'accéléromètre suffit : `SIGNAL_AXES 3`. Le gyroscope
n'est disponible qu'en interrogation (≤ 208 Hz).
</details>

### 5. Quand la carte doit-elle produire un signal ?

<details><summary>Réponse</summary>

Deux familles :
- **en continu** (le défaut du gabarit) : une fenêtre après l'autre, même s'il ne se passe rien. Pour un
  phénomène qui **dure** : une activité (marche), l'état d'une machine ;
- **sur un événement** : la carte attend qu'il se passe quelque chose (un mouvement franc, une tape), et la
  fenêtre commence à ce moment. Pour un phénomène **bref** : un geste, un choc. Tous les exemples sont alors
  **alignés sur leur début**, ce qui aide beaucoup l'IA (question 9).
</details>

### 6. Que doit faire la carte quand elle a reconnu quelque chose ?

<details><summary>Réponse</summary>

Une ligne sur la liaison série (`RESULTAT cercle 91%`), lue par un humain ou par un programme du PC (un
piano, des touches du clavier, un jeu), et la LED. Décidez aussi ce qui se passe quand l'IA **hésite**
(`DECISION_MIN_CONFIDENCE`) et pour la classe `autre` (rien).
</details>

---

## B. Mettre en place

### 7. Comment créer mon projet à partir du gabarit ?

<details><summary>Réponse</summary>

1. Copiez `mems_template/` sous le nom de votre projet (par exemple `podometre/`).
2. Dans CubeIDE, importez **le projet de votre carte** : `NUCLEO_L476RG_IKS01A2_TEMPLATE` ou
   `NUCLEO_L476RG_IKS01A3_TEMPLATE` (le nom de la carte est inscrit dessus). N'importez que votre copie :
   deux projets du même nom ne peuvent pas cohabiter.
3. *Build*, *Run* : le terminal (115200 bauds) affiche « # Gabarit MEMS : mode COLLECTE ».
</details>

### 8. Comment vérifier que le capteur fonctionne, avant d'écrire du code ?

<details><summary>Réponse</summary>

Avec le gabarit tel quel :
1. une ligne CSV de 768 nombres toutes les 2,5 s dans Tera Term ;
2. `python tools\template_logger_gui.py` : les 3 courbes ax, ay, az. Carte à plat, immobile : deux courbes
   à 500 (zéro), une à 625 (1 g = 1000 mg ; avec ±4 g, 1 unité = 8 mg). Retournez la carte : elle passe à 375.
3. Secouez la carte : les courbes bougent.

`# ERREUR : init du capteur` : carte d'extension mal enfoncée, ou projet d'une autre carte.
</details>

---

## C. Le signal (`Core/Src/signal.c`)

### 9. Pourquoi aligner les événements sur leur début ?

<details><summary>Réponse</summary>

En continu, un geste tombe n'importe où dans la fenêtre, souvent **coupé** entre deux fenêtres : l'IA devrait
apprendre chaque geste à toutes les positions possibles. En déclenchant la fenêtre au **début** du geste, tous
les exemples d'une classe se ressemblent, au même endroit de la fenêtre. Trois ingrédients (voir
`exemples/baguette/signal.c` et `exemples/table/signal.c`) :
- un **seuil de déclenchement** : le mouvement est « franc » quand une grandeur dépasse un seuil ;
- un **pré-déclenchement** : un tampon circulaire garde les derniers échantillons, pour ne pas perdre le
  début du geste, qui était sous le seuil ;
- une **attente du calme** avant le geste suivant : la fin d'un geste ne redéclenche pas un autre signal.
</details>

### 10. Sur quelle grandeur déclencher ?

<details><summary>Réponse</summary>

- **Une baguette** (tenue à la main, inclinaison variable) : la **norme du gyroscope** (elle ne dépend pas de
  l'orientation), ou l'**écart de la norme de l'accélération à 1 g** (immobile, la norme vaut toujours 1 g,
  quelle que soit l'inclinaison) ;
- **une carte fixe** (table, machine) : l'**écart à une moyenne de repos**, qui suit la gravité et les
  dérives lentes ; on la met à jour seulement quand rien ne se passe.

Réglez le seuil en regardant les courbes : au-dessus du bruit au repos, en dessous des événements les plus
doux à détecter.
</details>

### 11. Faut-il retirer la gravité ?

<details><summary>Réponse</summary>

Si l'**inclinaison** fait partie de ce qu'il faut reconnaître (un geste tracé dans un plan vertical, une
posture), gardez-la : la baguette garde les valeurs brutes. Si elle ne doit **pas** compter (une carte collée
un peu de travers sous une table), retirez le repos au moment du déclenchement : la table le fait, et son
signal ne dépend plus de l'inclinaison de la carte.
</details>

### 12. Comment choisir la pleine échelle ?

<details><summary>Réponse</summary>

Le signal vaut de 0 à 1000 (500 = zéro) sur toute la pleine échelle : avec ±16 g, 1 unité = 32 mg ; avec
±4 g, 8 mg. **Plus grande** = pas de saturation sur les chocs, mais moins de finesse. Regardez les courbes : si
elles **plafonnent** (bloquées à 0 ou à 1000), augmentez `IMU_ACC_FS_G` ; si elles bougent à peine autour de
500, diminuez-la. Même chose pour le gyroscope (`IMU_GYRO_FS_DPS`).
</details>

### 13. Que doivent faire `signal_lost()`, `signal_armed()` et `signal_status()` ?

<details><summary>Réponse</summary>

- `signal_lost()` est appelé par `app.c` **après chaque signal** (pendant l'envoi sur la liaison série, des
  échantillons manquent) et quand la **FIFO a débordé** : abandonnez un signal en cours, il serait troué ;
- `signal_armed()` : 1 quand la carte attend un événement ; `decision.c` allume alors la LED (« prête ») ;
- `signal_status()` : le texte du message « # En attente : … » de la collecte, une fois par seconde
  (`NULL` : pas de message).
</details>

---

## D. Collecter

### 14. Combien d'exemples faut-il, et comment les varier ?

<details><summary>Réponse</summary>

**100 à 200 par classe**, en **plusieurs séances**, avec **plusieurs personnes**, des classes de tailles
proches, et une passe à part pour le test (`--out test`). Faites varier tout ce qui **ne doit pas compter**
(vitesse, amplitude, personne, force) et jamais ce qui **définit** la classe (le sens d'un geste, la zone
tapée). La classe `autre` doit être bien fournie : tout ce que la carte verra et qui ne doit rien déclencher.
</details>

### 15. Que faut-il changer dans `tools/profil_collecte.json` ?

<details><summary>Réponse</summary>

Les **classes** (ce seront les noms des fichiers CSV, puis des classes NanoEdge), un **conseil** par classe,
et, si le signal change de taille, `longueur` et `affichage` (`axes`, `instants`). Les options sont résumées
dans [`outils/README.md`](../outils/README.md#le-profil) ; `make test` vérifie que le profil suit
`app_config.h`.
</details>

---

## E. NanoEdge AI Studio

### 16. Comment régler le projet dans le Studio ?

<details><summary>Réponse</summary>

- **N-Class classification**, cible **STM32L476RG** ;
- capteur **Generic** (pas *Accelerometer*, qui refuse le gyroscope ; pas *Multi-sensor*), avec
  **`SIGNAL_AXES` axes** et **`SIGNAL_SAMPLES` points par axe** : à l'import, le Studio doit annoncer
  256 points × 3 (ou 6) axes ;
- un fichier par classe, en **gardant les noms** ;
- benchmark (au moins 90 % de *balanced accuracy*), validation avec les fichiers de test, compilation
  **Float ABI hard**, **FPU fpv4-sp-d16**.
</details>

### 17. Comment intégrer la librairie dans le projet ?

<details><summary>Réponse</summary>

`NanoEdgeAI.h` → `Core/Inc/`, `libneai.a` → `Core/Src/` (gardez une copie du `.zip` hors du dépôt),
`APP_MODE=1` dans les symboles du préprocesseur, *Project > Clean*, *Build*, *Run*.
</details>

---

## F. La décision (`Core/Src/decision.c`)

### 18. Comment réagir à une classe précise ?

<details><summary>Réponse</summary>

Repérez-la par son **nom** une fois au démarrage, puis comparez l'indice :
```c
static int k_frappe;
void decision_init(void) { k_frappe = mems_ai_class_index("frappe"); }
void decision_on_result(int best, const float *probs, int n)
{
    if (best == k_frappe && probs[best] >= DECISION_MIN_CONFIDENCE) {
        uart_puts("@SORT,frappe\r\n");   /* lu par un programme du PC */
    }
    (void)n;
}
```
</details>

### 19. Comment éviter qu'un résultat douteux déclenche une action ?

<details><summary>Réponse</summary>

Trois protections, de la plus simple à la plus forte : un **seuil de confiance** (`DECISION_MIN_CONFIDENCE`) ;
une classe **`autre`** bien collectée, jamais annoncée ; pour un phénomène continu, **plusieurs résultats
identiques d'affilée** avant d'agir (comme l'alarme de la Sentinelle ou le vote de Pierre-Feuille-Ciseaux).
</details>

---

## G. Tester et dépanner

### 20. Comment tester `signal.c` sans la carte ?

<details><summary>Réponse</summary>

`cd tests` puis `make test` (Linux, WSL2 ou MSYS2) : `test_host.c` envoie des échantillons inventés à votre
`signal.c` et vérifie le résultat. Adaptez-le à votre signal : il décrit ce que vous attendez, et un bogue
s'y trouve en quelques secondes au lieu d'une heure sur la carte.
</details>

### 21. Le benchmark est bon, mais la carte se trompe : que faire ?

<details><summary>Réponse</summary>

- Des exemples **coupés** (le geste continue à la fin de la fenêtre) ou **saturés** (courbes à 0 ou 1000) :
  l'IA apprend ces défauts. Regardez les courbes pendant la collecte.
- Une seule séance : les exemples se ressemblent trop. Collectez en plusieurs séances, avec d'autres
  personnes.
- La carte a été déplacée, tournée, décollée : recollectez dans les conditions de l'usage.
- Validez dans le Studio avec des fichiers de test **jamais vus** : c'est le meilleur indicateur.
</details>

### 22. Messages d'erreur fréquents

<details><summary>Réponse</summary>

| Message | Cause et solution |
|---|---|
| `# ERREUR : init du capteur …` | carte d'extension mal enfoncée, ou projet d'une autre carte (IKS01A2 / IKS01A3) |
| `#error "Au-dela de 208 Hz, lire le capteur par sa FIFO …"` | `IMU_ODR_HZ` trop grand pour l'interrogation |
| `#error "La librairie NanoEdge n'attend pas SIGNAL_LEN valeurs …"` | le projet du Studio n'a pas `SIGNAL_AXES` axes × `SIGNAL_SAMPLES` points |
| `undefined reference to neai_…` | `libneai.a` et `NanoEdgeAI.h` ne viennent pas du même `.zip` |
| `cannot find -lneai` (même en collecte) | `Core/Src/libneai.a` manque : la librairie est liée dans les deux modes |
| « uses VFP register arguments » | recompiler la librairie avec Float ABI **hard**, FPU **fpv4-sp-d16** |
| Cadence mesurée (`r`) bien sous `IMU_ODR_HZ` | la carte ne suit pas : baisser la cadence, ou passer par la FIFO |
| « Not able to get mcu target » | voir [`CUBEIDE_IMPORT.md`](../CUBEIDE_IMPORT.md) |
</details>
