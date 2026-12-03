# TP FPGA avancé — Niveau à bulles et écran magique

**ENSEA · 2ᵉ année**  
**Carte cible** — Cyclone V `5CSEBA6U23I7`  
**Outils** — Quartus Prime Lite 24.1, Platform Designer et Ashling RiscFree

[Rapport du tutoriel Nios V](../tuto/README.md) · [Énoncé du TP](https://github.com/lfiack/ENSEA_2A_FPGA_Public/blob/main/majeure/3-tp/fpga_adv_tp.md)

## Objectif

Nous avons repris le système Nios V du tutoriel pour exploiter
l’accéléromètre ADXL345 présent sur la carte. Le programme C lit les
accélérations par I²C et utilise deux axes. La mesure sur **X** détermine
la position d’une LED, comme la bulle d’un niveau. La mesure sur **Z**
permet de détecter le retournement de la carte et de déclencher
l’effacement du dessin à l’écran.

## 1. Intégration de l’ADXL345

L’entité VHDL `tp_nios_v`, dans `rtl/tp_nios_v.vhd`, instancie le système
Nios V et le télécran. Elle raccorde le contrôleur Avalon I²C à l’ADXL345
et le PIO d’effacement à l’entrée `i_clear` du télécran via `s_clear`.
Le bus I²C du capteur et celui qui configure l’émetteur HDMI utilisent
des lignes distinctes.

| Bloc | Rôle | Adresse de base dans le BSP final |
| --- | --- | --- |
| `i2c_0` | Lecture et configuration de l’ADXL345 | `0x0003_0080` |
| `pio_0` | Commande des dix LED | `0x0003_0040` |
| `pio_1` | Demande d’effacement sur un bit | `0x0003_0060` |

<!-- Ajouter la capture Platform Designer de l’étape I²C.
La première capture montre l’ajout de i2c_0 avant intégration du PIO d’effacement.
Les adresses de cette capture correspondent à la configuration intermédiaire.

![Ajout du contrôleur I²C dans Platform Designer](images/platform-designer-i2c.png)

*Figure 1 — Ajout du contrôleur I²C au système Nios V, avant l’intégration du PIO d’effacement.*
-->

### Raccordement I²C en VHDL

Sur le bus I²C, le FPGA met SDA ou SCL à zéro lorsqu’il doit tirer la
ligne vers le bas. Il la relâche avec `'Z'` le reste du temps et peut
lire le niveau réel de la ligne. Le signal `nCS` fixé à 1 sélectionne
le mode I²C. Avec `SDO` fixé à 0, l’adresse I²C du capteur est `0x53`.

```vhdl
s_i2c_sda_in <= io_i2c_sda;
io_i2c_sda   <= '0' when s_i2c_sda_oe = '1' else 'Z';
s_i2c_scl_in <= io_i2c_scl;
io_i2c_scl   <= '0' when s_i2c_scl_oe = '1' else 'Z';

o_i2c_ncs <= '1';
o_i2c_sdo <= '0';
```

### Vérification et lecture des trois axes

Au démarrage, `soft/app/main.c` lit le registre d’identification
`DEVID` à l’adresse `0x00`. Il attend la valeur `0xE5`. Si la
transaction échoue ou si la valeur reçue est différente, les dix
LED clignotent et le programme reste dans la boucle d’erreur.

Le programme active la mesure en écrivant `0x08` dans `POWER_CTL`
(`0x2D`). Il lit ensuite six octets à partir de `DATAX0` (`0x32`)
en une transaction. Chaque paire d’octets est reconstituée sous forme
d’un entier signé sur 16 bits, avec l’octet de poids faible en premier.

```c
int st = adxl_read(ADXL345_DATAX0, d, 6);
*x = (alt_16)((d[1] << 8) | d[0]);
*y = (alt_16)((d[3] << 8) | d[2]);
*z = (alt_16)((d[5] << 8) | d[4]);
```

Les traces JTAG UART affichent les trois mesures tous les 25 relevés
réussis. Si la FIFO d’émission est pleine, `log_msg` interrompt l’envoi
afin que la boucle de mesure continue même sans terminal ouvert.

<!-- Ajouter une capture du terminal avec DEVID et les mesures x, y, z.

![Test de l’ADXL345 dans le terminal](images/test-adxl345.png)

*Figure 2 — Lecture du registre DEVID et des trois axes de l’accéléromètre.*
-->

## 2. Niveau à bulles

La fonction `bubble` utilise directement la mesure brute sur **X** pour
choisir la LED. La valeur est limitée à l’intervalle `[-256, +256]`,
soit environ ±1 g selon l’échelle utilisée dans le code. L’intervalle
est réparti sur les dix positions. Le motif `1u << idx` allume
uniquement la LED d’indice `idx`, puis il est écrit dans `pio_0`.

```c
static alt_u32 bubble(alt_16 a)
{
    int v = a;
    if (v < -ONE_G) v = -ONE_G;
    if (v >  ONE_G) v =  ONE_G;
    int idx = ((v + ONE_G) * NB_LEDS) / (2 * ONE_G + 1);
    return 1u << idx;
}
```

Pour une mesure X nulle, la LED d’indice 4 s’allume, les indices allant
de 0 à 9. À mesure que X augmente, l’indice augmente aussi. Lorsque
le logiciel considère que la carte est retournée, il allume les dix
LED pour signaler cet état.

<!-- Ajouter les observations sur carte, notamment le sens de déplacement
des LED pour chaque inclinaison et la LED observée à plat.

![Démonstration du niveau à bulles](images/niveau-a-bulles.gif)

*Figure 3 — Déplacement de l’indication sur les LED lorsque la carte est inclinée.*
-->

## 3. Effacement du télécran par retournement

### Détection dans le programme C

Le programme examine **Z**, l’axe perpendiculaire à la carte. Il
déclenche l’effacement lorsque cinq lectures consécutives passent
sous `-128` (environ −0,5 g). La carte est ensuite considérée comme
retournée jusqu’à ce que cinq lectures consécutives dépassent
`+128` (environ +0,5 g). Ces deux seuils créent une hystérésis.

La boucle attend `20 ms` entre les itérations, en plus du temps de
lecture et de traitement. La confirmation du retournement prend donc
de l’ordre d’un dixième de seconde. La transition vers l’état retourné
appelle une seule fois `erase_screen`, qui envoie une impulsion
d’environ 1 ms vers le télécran.

```c
static void erase_screen(void)
{
    IOWR_ALTERA_AVALON_PIO_DATA(PIO_1_BASE, 1);
    usleep(1000);
    IOWR_ALTERA_AVALON_PIO_DATA(PIO_1_BASE, 0);
}
```

### Traitement dans le VHDL

Dans `rtl/telecran/telecran.vhd`, le signal `i_clear` arrive du domaine
à 50 MHz. Deux registres le resynchronisent sur l’horloge pixel à
27 MHz. Un troisième conserve la valeur précédente pour détecter
le front montant.

```vhdl
r_clear_meta <= i_clear;
r_clear_sync <= r_clear_meta;
r_clear_prev <= r_clear_sync;
```

Le front montant active `r_clear_active`. L’effacement prend alors
la priorité sur le tracé. À chaque cycle pixel, le circuit écrit
`0` à l’adresse `r_clear_address` et avance jusqu’à la dernière
case du framebuffer. Pour **720 × 480 pixels**, cela représente
345 600 écritures, soit environ **12,8 ms** à 27 MHz.

Le bouton de l’encodeur gauche peut également déclencher l’effacement.
Après le balayage, l’écriture du tracé reste suspendue jusqu’au premier
déplacement du curseur. Cela évite de réinscrire immédiatement un point
à l’endroit où le curseur se trouvait avant l’effacement.

<!-- Ajouter un GIF montrant le dessin avant le retournement,
l’effacement, puis la reprise du tracé après déplacement du curseur.

![Effacement du télécran par retournement](images/effacement-retournement.gif)

*Figure 4 — Effacement du dessin lors du retournement de la carte.*
-->

## 4. Compilation et validation

Le rapport de compilation Quartus indique un résultat **Successful**.
L’implémentation utilise **3 035 ALM (7 %)**,
**1 397 320 bits de mémoire embarquée (25 %)** et **une PLL sur six**.

| Essai sur carte | Résultat attendu | Résultat observé |
| --- | --- | --- |
| Démarrer l’application et lire `DEVID` | Message d’identification avec `0xE5` | À compléter |
| Incliner la carte dans les deux sens | Déplacement de la LED selon X | À compléter |
| Retourner la carte avec un dessin affiché | Effacement après confirmation du retournement | À compléter |
| Déplacer le curseur après l’effacement | Reprise du tracé sur le fond effacé | À compléter |

### Fichiers principaux

| Fichier dans le projet Quartus | Rôle |
| --- | --- |
| `synt/tp_nios_v.qpf` | Projet à ouvrir dans Quartus |
| `synt/tp_nios_v.qsf` | Sources, FPGA cible et affectation des broches |
| `sopc/nios.qsys` | Configuration du Nios V dans Platform Designer |
| `soft/app/main.c` | Lecture de l’ADXL345, niveau et détection du retournement |
| `rtl/tp_nios_v.vhd` | Raccordement du Nios V, du capteur et du télécran |
| `rtl/telecran/telecran.vhd` | Gestion du tracé et balayage d’effacement |

La configuration Platform Designer référence un fichier d’initialisation
de mémoire par un chemin absolu propre au poste d’origine. Pour
régénérer le système sur un autre poste, sélectionner le fichier
`onchip_memory2_0.hex` issu de la compilation de l’application locale
avant de relancer la génération HDL.

## Conclusion

Le projet utilise le même accéléromètre pour deux fonctions. Sur X,
la mesure est convertie en une position sur les LED. Sur Z, le logiciel
reconnaît le retournement et envoie un ordre au télécran. La logique
VHDL réalise ensuite l’effacement complet du dessin et réautorise le
tracé lorsque le curseur se déplace.

<!-- Compléter avec le bilan des essais réellement réalisés sur la carte. -->
