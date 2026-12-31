# MIDIsidechain

[English](README.md) · **Français**

![Tuile de MIDIsidechain](docs/images/tile.png)

**Des courbes de sidechain déclenchées par MIDI, pour MPC autonome.** Version 0.2.0, licence MIT.

> **En développement.** Testé sur une **MPC Live III** (Gen 2, 64 bits), où il fonctionne. La version 32 bits pour les MPC
> Gen 1 est fournie, mais n'a pas été essayée sur une machine.

**[Télécharger la dernière version](https://github.com/transistor2441/MIDIsidechain/raw/main/download/midisidechain-0.2.0-mpc.zip)** ·
**[Manuel d'utilisation](docs/MANUAL.fr.md)**

## En deux phrases

Une note MIDI (**C-2** par défaut) déclenche une courbe, et le plugin envoie un **control change (CC)** qui suit
cette courbe sur son propre port MIDI, **MIDIsidechain**. Avec le **MIDI Learn** de la MPC, ce CC pilote le volume
d'une piste (ou tout autre paramètre que le MIDI Learn peut piloter) : c'est un sidechain déclenché par une note, sans
signal audio, avec la courbe de ton choix.

![Page CURVE](docs/images/page-curve.png)

## Ce qu'il faut

- Une MPC autonome sous **MPC OS 3.10.1** ou plus récent.
- **Preferences → Enhancements (Beta)** : **Enable Enhancements** et **External Plugin Support** activés.
- C'est un plugin **instrument** (seuls les instruments reçoivent les notes) : il ne tourne pas sur la MPC Sample.
- Il ne marche pas dans le logiciel MPC sur ordinateur : son port MIDI n'existe que sur les MPC autonomes.

## Installation

1. Télécharge [`midisidechain-0.2.0-mpc.zip`](https://github.com/transistor2441/MIDIsidechain/raw/main/download/midisidechain-0.2.0-mpc.zip) et décompresse-le.
2. Copie le dossier `transistor2441 - VST - MIDIsidechain` dans le dossier `VST2 Plugins`, à la racine d'un disque de
   la MPC (disque interne, SSD, carte SD ou clé USB).
3. Redémarre la MPC. MIDIsidechain apparaît dans Sounds, rubrique **External Plugins**, avec sa vignette.

Pour mettre à jour, copie le nouveau dossier par-dessus l'ancien.

## Mise en route rapide

1. Charge MIDIsidechain sur une nouvelle piste plugin et place une **C-2** à chaque kick.
2. Dans **Preferences → MIDI / Sync**, mets l'entrée **MIDIsidechain** en **Control**.
3. Ouvre le MIDI Learn, choisis le **volume** de la piste de basse, touche **LEARN**, puis active **Test** dans le plugin.
4. Sur la page **LEVEL**, règle **Max** pour le volume normal et **Min** pour la profondeur de la baisse.
5. Sur la page **CURVE**, choisis la forme et la longueur.

**Chaque réglage, les courbes, des recettes et le dépannage sont dans le [manuel d'utilisation](docs/MANUAL.fr.md).**

## Limites

- MPC autonomes seulement : pas de version pour le logiciel sur ordinateur.
- CC sur 7 bits seulement (ni 14 bits, ni NRPN).
- Une note de déclenchement et un CC par instance ; ajoute des instances pour d'autres courbes.
- Le graphique montre une mesure à pleine vélocité.
- Le port MIDI passe par une méthode communautaire (Open MPC), pas par une fonction officielle du SDK d'Akai : une
  future version de MPC OS pourrait la casser.

## Pas encore mesuré

Le plugin fonctionne sur une MPC Live III. Ces détails n'ont pas été vérifiés un par un.

- [ ] Le port apparaît dans Preferences → MIDI / Sync et le MIDI Learn accepte son CC.
- [ ] Pas de petits sauts audibles sur le volume.
- [ ] Le retard réel entre le kick et la baisse (enregistrer la sortie et mesurer).
- [ ] Deux instances : ports « MIDIsidechain » et « MIDIsidechain 2 », routage conservé au rechargement du projet.
- [ ] Le graphique suit les boutons, et ses 48 paramètres n'écrivent pas d'automation pendant un enregistrement.
- [ ] Les libellés des boutons, la vignette et l'icône Track Edit s'affichent.
- [ ] La charge processeur, sur l'indicateur de la MPC.

Tes retours sont les bienvenus dans les [issues](https://github.com/transistor2441/MIDIsidechain/issues), avec le modèle de
ta MPC et la version de MPC OS.
