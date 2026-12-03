# 2627_FPGA_AVANCE_DE_SOUZA_REGUEMALI

# TP FPGA avancé — Nios V et écran magique

Ce dépôt rassemble le tutoriel Nios V et le projet d’écran magique réalisés
dans le cadre du TP de FPGA avancé.

Le tutoriel consiste à intégrer un processeur Nios V/m dans un FPGA
Cyclone V, puis à exécuter deux programmes C pour tester la communication
avec le PC et piloter les LED de la carte.

Le projet reprend cette architecture et y ajoute l’accéléromètre ADXL345,
accessible par I²C. Le capteur sert d’abord à réaliser un niveau à bulles
avec les LED, puis à détecter le retournement de la carte pour effacer
le dessin de l’écran magique.

## Rapports

**Chaque dossier contient son propre `README.md`, qui sert de rapport.**
Les rapports présentent les étapes de réalisation, les choix techniques
et les essais sur carte.

- [Rapport du tutoriel Nios V](tuto/README_TUTO.md)
- [Rapport du projet d’écran magique](projet/README_PROJET.md)



[Énoncé du TP FPGA avancé](https://github.com/lfiack/ENSEA_2A_FPGA_Public/blob/main/majeure/3-tp/fpga_adv_tp.md)
