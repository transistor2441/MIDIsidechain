# MIDIsidechain : guide d'utilisation

Version 0.2.0 · pour MPC autonome (cible : MPC Live III) · par transistor2441 · [README en anglais](../README.md)

> **Testé sur une MPC Live III** (Gen 2, 64 bits), où il fonctionne. La version 32 bits pour les MPC Gen 1 est fournie,
> mais n'a pas été essayée sur une machine. Quelques détails n'ont pas été mesurés : voir
> [Pas encore mesuré](#pas-encore-mesuré).

## En deux phrases

Une note MIDI (**C-2** par défaut) déclenche une courbe, et le plugin envoie un **control change (CC)** qui suit
cette courbe sur son propre port MIDI, **MIDIsidechain**. Avec le **MIDI Learn** de la MPC, ce CC pilote le volume
d'une piste (ou tout autre paramètre que le MIDI Learn peut piloter) : c'est un sidechain déclenché par une note, sans
signal audio, avec la courbe de ton choix.

![Page CURVE](images/page-curve.png)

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

![Vignette et icône](images/tile.png)

## Mise en route : faire pomper la basse sur le kick

1. **Piste plugin.** Crée une piste plugin avec MIDIsidechain. Elle ne produit aucun son.
2. **Notes de déclenchement.** Place une **C-2** à chaque kick, sur cette piste ou sur ta piste MIDI dédiée envoyée
   vers elle. Pour une autre note : page **MIDI**, **Learn** sur On, puis joue la note.
3. **Activer le port.** Dans **Preferences → MIDI / Sync**, l'entrée **MIDIsidechain** doit apparaître. Mets-la en
   **Control** : le MIDI Learn n'écoute que les entrées réglées ainsi.
4. **MIDI Learn.** Ouvre le MIDI Learn, choisis la cible (le **volume** de la piste de basse), touche **LEARN**, puis
   active **Test** dans MIDIsidechain (page LEVEL ou MIDI). Le plugin envoie une courbe et la MPC apprend le **CC 20**.
5. **Régler les niveaux.** Le MIDI Learn étale toujours les valeurs 0 à 127 sur toute la plage du volume (de -∞ à
   +6 dB), sans réglage possible. Sur la page **LEVEL**, règle **Max** pour que la basse soit au bon niveau entre les
   kicks (commence à 100, puis ajuste à l'oreille ou en regardant le fader), et **Min** pour la profondeur de la baisse.
6. **Choisir la courbe.** Sur la page **CURVE**, choisis la forme et la longueur ; le graphique montre le résultat sur
   une mesure.

## Les pages

Les pages **CURVE** et **LEVEL** affichent la courbe sur **une mesure**, au tempo de la MPC, pour une note jouée au
début de la mesure à pleine vélocité. Le graphique suit tous les réglages des deux pages. En mode **Held**, il montre
une note relâchée tout de suite, et il ne tient pas compte de Vel Sens.

### CURVE : forme et durée

| Réglage | Valeurs | Rôle |
|---|---|---|
| **Curve** | Linear, Exp, Log, S-Curve, Sine, Gate | Forme de la remontée, du point bas jusqu'au repos. |
| **Tension** | -100 … +100 | Courbe le temps : en dessous de 0, la remontée est plus rapide ; au-dessus, la piste reste baissée plus longtemps. Sans effet sur Gate. |
| **Attack** | 0 … 200 ms | Descente jusqu'au point bas. 2 ms par défaut, pour éviter les clics. |
| **Hold** | 0 … 1000 ms | Temps passé au point bas avant la remontée (One Shot seulement). |
| **Len Mode** | **ms** / **Sync** | ms : la longueur est une durée. Sync : la longueur est une valeur de note, au tempo. |
| **Length** | 10 … 4000 ms | Longueur totale (attaque + maintien + remontée), affichée en mode ms. |
| **Len Sync** | 1/64 … 1 Bar (avec triolets T et pointées D) | Longueur totale, affichée en mode Sync. |

### LEVEL : seuils et dynamique

![Page LEVEL](images/page-level.png)

*S-Curve, 1/2, Min 30, Max 110, Depth 80 % : la courbe ne descend pas sous 46 environ, à cause de Depth.*

| Réglage | Valeurs | Rôle |
|---|---|---|
| **Min** | 0 … 127 | Seuil bas : valeur du CC au point le plus bas. |
| **Max** | 0 … 127 | Seuil haut : valeur du CC au repos, renvoyée dès qu'elle change. Si Min est au-dessus de Max, la courbe s'inverse : elle monte à chaque note. |
| **Depth** | 0 … 100 % | Jusqu'où, de Max vers Min, descend chaque coup. |
| **Vel Sens** | 0 … 100 % | 0 : chaque coup descend à fond. 100 : la profondeur suit la vélocité. |
| **Trig Mode** | **One Shot** / **Held** | One Shot : la longueur décide. Held : la piste reste baissée tant que la note est tenue, puis remonte sur la durée réglée. |
| **Aud Out** | **Off** / **Key Tone** | Key Tone : la courbe sort en son grave (55 Hz) sur la sortie audio du plugin, pour piloter le Mother Ducker. |
| **Test** | On / Off | Envoie une courbe puis se remet sur Off. Sert pendant le MIDI Learn. |

### MIDI : entrée et sortie

![Page MIDI](images/page-midi.png)

*Image faite sans MPC, d'où « Opening ». Sur la MPC, Port affiche « OK » suivi de deux numéros, ou « No port ».*

| Réglage | Valeurs | Rôle |
|---|---|---|
| **In Ch** | Omni, 1 … 16 | Canal de la note de déclenchement. Omni : tous les canaux. |
| **In Note** | C-2 … G8 | Note de déclenchement. Convention MPC : note 0 = C-2, 60 = C3. |
| **Learn** | On / Off | La prochaine note jouée devient In Note, puis Learn repasse sur Off. |
| **Out Ch** | 1 … 16 | Canal du CC envoyé. |
| **Out CC** | CC 0 … CC 119 | Numéro du CC envoyé. CC 20 par défaut, un numéro libre dans la norme MIDI. |
| **Port** | lecture seule | `OK client:port` si le port MIDI est ouvert, `No port` sinon. |
| **Test** | On / Off | Comme sur LEVEL. |

## Les courbes

![Les six courbes](images/curves.png)

| Courbe | Caractère | Usage |
|---|---|---|
| **Linear** | Remontée régulière. | Neutre, prévisible. |
| **Exp** | Remonte vite, longue fin douce. | Le pompage classique (par défaut). |
| **Log** | Reste en bas, remonte tard et vite. | Pompage marqué, qui « respire ». |
| **S-Curve** | Douce aux deux bouts. | Ducking discret. |
| **Sine** | Quart de sinus : départ doux, fin plus rapide. | Entre Linear et Log. |
| **Gate** | En bas pendant toute la longueur, puis ouverture d'un coup. | Gate franc, effets hachés. À utiliser en 1/16 ou 1/8 : en 1/4 avec un kick à chaque temps, la piste ne remonte jamais. |

## Presets intégrés

| Preset | Courbe | Longueur | Remarque |
|---|---|---|---|
| Pump 1/4 | Exp | 1/4 | Réglage par défaut. |
| Tight 1/8 | Exp, Tension -30 | 1/8 | Court, pour les kicks rapprochés. |
| Smooth 1/4 | S-Curve | 1/4 | Depth 90 %, Attack 10 ms. |
| Late 1/2 | Log | 1/2 | Hold 20 ms. |
| Gate 1/16 | Gate | 1/16 | Gate franc. |
| Vel Duck | Linear | 1/4 | Vel Sens 100 % : les coups doux baissent moins. |
| Held Duck | Exp | remontée 150 ms | Mode Held : baissé tant que la note est tenue. |

Les presets ne touchent qu'aux réglages de courbe. Ils ne modifient jamais **Min**, **Max** ni la page **MIDI** :
ton calibrage et ton routage restent en place.

## Recettes

- **Plusieurs pistes, une seule courbe.** Fais le MIDI Learn du même CC sur le volume de chaque piste.
- **Une courbe différente par piste.** Ajoute un deuxième MIDIsidechain sur une autre piste plugin : son port
  s'appelle **MIDIsidechain 2**. Donne-lui un autre Out CC, active Control pour ce port, puis fais le MIDI Learn de ce
  CC sur les autres pistes.
- **Ouvrir un filtre sur le kick.** Mets **Min** au-dessus de **Max** (par exemple Min 110, Max 20) et fais le MIDI
  Learn sur la fréquence de coupure d'un filtre : la courbe monte à chaque note au lieu de descendre.
- **Ne pomper que sur certains kicks.** Utilise une autre note (Learn) ou un autre canal (In Ch) pour ces kicks-là.
- **Solution de secours avec le Mother Ducker.** Si la MPC refuse le port pour le MIDI Learn : règle **Aud Out** sur
  **Key Tone**, mets **Mother Ducker Input** sur la piste de MIDIsidechain et **Mother Ducker** sur les pistes à
  baisser, avec le même numéro de bus. Le son suit la courbe, donc le Mother Ducker baisse les pistes avec ta courbe.
  Garde la sortie de la piste MIDIsidechain hors du mix (sortie inutilisée, ou niveau baissé après l'insert, si la
  MPC route le signal ainsi).

## Délais et précision

- La note est prise en compte à l'échantillon près. La courbe est recalculée toutes les 0,7 ms, et un CC n'est envoyé
  que si sa valeur change.
- La MPC reçoit le CC avec au plus un bloc audio de retard (2,9 ms pour 128 échantillons), plus 0,5 ms environ, plus le
  temps que met la MPC à appliquer le MIDI Learn. Si le ducking semble en retard, avance un peu les notes de
  déclenchement.
- Un CC n'a que 128 valeurs. Une baisse lente et profonde du volume peut faire de petits sauts audibles si la MPC ne
  lisse pas les changements. Pour les réduire : rapproche Min de Max, ou raccourcis la courbe.

## Limites

- MPC autonomes seulement : pas de version pour le logiciel sur ordinateur.
- CC sur 7 bits seulement (ni 14 bits, ni NRPN).
- Une note de déclenchement et un CC par instance ; ajoute des instances pour d'autres courbes.
- Le graphique montre une mesure à pleine vélocité.
- Le port MIDI passe par une méthode communautaire (Open MPC), pas par une fonction officielle du SDK d'Akai : une
  future version de MPC OS pourrait la casser.

## Dépannage

| Problème | À vérifier |
|---|---|
| MIDIsidechain n'apparaît pas dans Sounds | MPC OS 3.10.1 ou plus ; Enable Enhancements et External Plugin Support activés ; le dossier est directement dans `VST2 Plugins` ; la MPC a redémarré. |
| Port affiche `No port` | Le port n'a pas pu être créé. Note le modèle et la version de MPC OS. En attendant : Aud Out = Key Tone avec le Mother Ducker. |
| Port affiche `OK` mais MIDIsidechain n'est pas dans Preferences → MIDI / Sync | Redémarre la MPC avec le projet chargé. |
| Le MIDI Learn n'apprend rien | Control activé pour l'entrée MIDIsidechain ; toucher LEARN **avant** d'activer Test. |
| Rien ne baisse | In Note et In Ch correspondent à tes notes (utilise Learn) ; Depth au-dessus de 0 ; Min différent de Max ; le CC appris est bien Out CC. |
| La piste est trop forte ou trop faible entre les kicks | Ajuste **Max** : le MIDI Learn utilise toute la plage du volume. |
| Petits sauts ou clics sur le volume | Attack entre 2 et 10 ms ; une courbe plus douce ; Min plus proche de Max. |
| Le ducking arrive en retard | Avance les notes de déclenchement de quelques ms. |

## Pas encore mesuré

Le plugin fonctionne sur une MPC Live III. Ces détails n'ont pas été vérifiés un par un.

- [ ] Le port apparaît dans Preferences → MIDI / Sync et le MIDI Learn accepte son CC.
- [ ] Pas de petits sauts audibles sur le volume.
- [ ] Le retard réel entre le kick et la baisse (enregistrer la sortie et mesurer).
- [ ] Deux instances : ports « MIDIsidechain » et « MIDIsidechain 2 », routage conservé au rechargement du projet.
- [ ] Le graphique suit les boutons, et ses 48 paramètres n'écrivent pas d'automation pendant un enregistrement.
- [ ] Les libellés des boutons, la vignette et l'icône Track Edit s'affichent.
- [ ] La charge processeur, sur l'indicateur de la MPC.
