# TP FPGA avancé — Niveau à bulles et écran magique

**Auteurs** — Luis Henrique DE SOUZA, Sara REGUEMALI  


[Rapport du tutoriel Nios V](../tuto/README.md) · [Énoncé du TP](https://github.com/lfiack/ENSEA_2A_FPGA_Public/blob/main/majeure/3-tp/fpga_adv_tp.md)

## Objectif

L’objectif du projet est d’utiliser l’accéléromètre **ADXL345** de la carte FPGA
pour détecter son inclinaison. Le processeur **Nios V/m**, mis en place dans le
tutoriel, lit les mesures du capteur par **I²C** et les traite dans un programme C.

Dans un premier temps, les LED de la carte servent à représenter l’inclinaison,
comme sur un niveau à bulles. Dans un second temps, la détection du retournement
de la carte déclenche l’effacement du dessin de l’écran magique réalisé en mineure.

## 1. Intégration de l’accéléromètre

### Modification du système Nios V

Le système du tutoriel contient déjà le processeur, la mémoire interne,
le JTAG UART et le PIO qui commande les LED. Dans Platform Designer, on y
ajoute un **contrôleur I²C Avalon**. Le Nios V accède à ce contrôleur par
son interface de données, tandis que les lignes `SCL` et `SDA` sont
raccordées à l’accéléromètre dans le VHDL de niveau supérieur.

Les lignes I²C fonctionnent en drain ouvert. Le contrôleur peut forcer
une ligne à `0` ou la relâcher en plaçant sa sortie en haute impédance (`Z`).
Les résistances de tirage ramènent alors la ligne à l’état haut lorsqu’aucun
composant ne la maintient à `0`.

Après la génération du système dans Platform Designer, le **BSP** et le
projet de l’application C sont régénérés à partir de la nouvelle description
matérielle. Le logiciel dispose ainsi du pilote et des constantes
correspondant au contrôleur I²C ajouté.

<img width="1266" height="726" alt="image" src="https://github.com/user-attachments/assets/554c1e77-dff3-4176-8423-b529abd043f3" />



*Figure 1 — Intégration du contrôleur I²C au système Nios V. Le processeur
accède aux registres du contrôleur à l’adresse de base `0x0003_0000`.
L’interface `i2c_serial` est exportée pour raccorder les lignes SDA et SCL
à l’accéléromètre ADXL345.*


### Lecture des mesures en C

La première vérification consiste à lire le registre d’identification
`DEVID`, à l’adresse `0x00`. La valeur attendue est **`0xE5`**.
Cette lecture permet de vérifier que le Nios V communique avec l’ADXL345
avant d’exploiter les mesures.

Le programme active ensuite la mesure en positionnant le bit `Measure`
du registre `POWER_CTL` (`0x2D`). Les six octets de `DATAX0` à `DATAZ1`
peuvent alors être lus en une seule transaction. Chaque paire d’octets
forme une valeur signée sur 16 bits, avec l’octet de poids faible en
premier. On obtient ainsi les trois composantes `x`, `y` et `z`.

**<!-- Ajouter une capture du terminal avec la valeur de DEVID réellement lue
et, si disponibles, les mesures x, y et z pour deux orientations de la carte.
***

![Lecture du registre DEVID et des mesures de l’ADXL345](images/test-adxl345.png)

*Figure 2 — Vérification de la communication I²C avec l’ADXL345.*
-->

## 2. Niveau à bulles

Lorsque la carte est immobile, l’orientation du capteur change la
projection de la gravité sur ses axes. Le programme utilise cette
variation pour choisir un motif de LED. Sur l’axe d’inclinaison retenu,
le signe de la mesure permet de distinguer les deux sens et sa valeur
permet d’estimer à quel point la carte est inclinée.

Le programme écrit le motif dans le **PIO des LED**. La commande de sortie
reprend donc le principe du chenillard du tutoriel, avec un motif déterminé
par la mesure du capteur. Autour de la position horizontale, l’indication
doit rester au centre. Lorsque la carte est inclinée, elle doit se déplacer
du côté correspondant.

<!-- Préciser ici l’axe utilisé, la façon dont les mesures sont associées
aux LED et la plage retenue autour de la position horizontale.
Si vous calculez un angle, indiquer la formule et les axes utilisés. -->

### Essais sur carte

| Position de la carte | Comportement attendu | Observation |
| --- | --- | --- |
| À plat | Indication au centre | [À compléter après essai] |
| Inclinée à gauche | Indication décalée vers la gauche | [À compléter après essai] |
| Inclinée à droite | Indication décalée vers la droite | [À compléter après essai] |

<!-- Ajouter un GIF ou des photos montrant les trois positions.

![Démonstration du niveau à bulles sur la carte FPGA](images/niveau-a-bulles.gif)

*Figure 3 — Réponse des LED à l’inclinaison de la carte.*
-->

## 3. Effacement de l’écran magique par retournement

### Du capteur à la commande d’effacement

L’écran magique mémorise les pixels tracés dans un **framebuffer**.
L’effacement consiste à réinitialiser ce contenu pour retirer le dessin
de l’image affichée. Dans ce projet, la commande d’effacement est
déclenchée par le retournement de la carte.

Le Nios V lit l’accéléromètre par I²C et vérifie si la carte est retournée.
Lorsque l’on retourne une carte initialement à plat, la composante mesurée
sur l’axe perpendiculaire à la carte change de signe. Le programme C peut
utiliser cette mesure pour détecter le retournement. Il transmet ensuite
la commande au circuit d’effacement VHDL par un **PIO dédié**. Le PIO
commande donc l’effacement, et la logique VHDL se charge de vider le
framebuffer.

<!-- Préciser ici l’axe, le signe et le seuil retenus dans le code.
Indiquer le nom du signal VHDL et comment la commande est relâchée
pour permettre de dessiner à nouveau. -->

<!-- Ajouter un schéma ou une capture montrant le PIO d’effacement.
La chaîne à illustrer est ADXL345 → I²C → Nios V → PIO → logique VHDL
d’effacement → framebuffer. -->

### Essais sur carte

L’essai consiste à tracer un dessin, à retourner la carte, puis à la
remettre dans sa position initiale pour vérifier que le tracé peut reprendre.

| Manipulation | Comportement attendu | Observation |
| --- | --- | --- |
| Tracer un dessin puis garder la carte à l’endroit | Le dessin reste affiché | [À compléter après essai] |
| Retourner la carte | Le dessin disparaît | [À compléter après essai] |
| Remettre la carte à l’endroit et déplacer le curseur | Un nouveau tracé apparaît sur l’écran effacé | [À compléter après essai] |

<!-- Ajouter un GIF montrant le dessin avant le retournement, l’effacement
puis la reprise du tracé.

![Effacement du dessin par retournement de la carte](images/effacement-retournement.gif)

*Figure 4 — Démonstration de l’effacement de l’écran magique.*
-->

## Conclusion

Le projet associe un traitement logiciel sur le Nios V à une commande
matérielle dans le FPGA. Le niveau à bulles permet d’évaluer la lecture
de l’accéléromètre et l’interprétation de ses mesures à l’aide des LED.
L’écran magique exploite la même chaîne de mesure pour convertir un geste
physique en commande d’effacement du dessin.

<!-- Terminer par le bilan réel des essais. Indiquer quelles fonctions
ont été validées et, si nécessaire, dans quelles conditions une détection
incorrecte ou un effacement involontaire a été observé. -->
