# Temps de course et lames

Pour afficher une **position juste**, ESPSomfy-RTS doit connaître la **durée d'une course
complète**. On la **chronomètre ensemble** : vous lancez, vous cliquez quand l'équipement arrive
en butée.

Ces mesures sont des étapes de la [mise en service](create.md), où l'assistant les enchaîne.
Elles se refont ensuite une par une depuis l'onglet [Réglages](edit.md#setup) de la fiche. Les
temps de course ont alors [leur propre fenêtre](#window), avec un onglet par réglage.

!!! tip "Placez-vous bien"

    *Placez-vous de façon à bien voir l'équipement du début à la fin.*

## Temps de course { #travel-time }

L'étape mesure la montée et la descente, ou l'ouverture et la fermeture, le repli et le
déploiement, selon le type. Deux cases en tête affichent les deux temps au fur et à mesure.

1. `Commencer`.

    ![Temps de course : l’introduction](v3/img/calibration-course-1){ .on-glb }

2. L'équipement doit être **complètement fermé** : `Descendre d'abord` l'y amène. `Démarrer`,
    puis `L'équipement est ouvert` **dès qu'il arrive en butée**.

    ![Temps de course : la montée chronométrée](v3/img/calibration-course-2){ .on-glb }

3. Le temps s'affiche, ajustable de ± 0,1 s si le clic est parti trop tôt ou trop tard. `Refaire`,
    ou `Mesurer : descente`.

    ![Temps de course : la montée mesurée](v3/img/calibration-course-3){ .on-glb }

4. Même chose dans l'autre sens, puis `Suivant`.

    ![Temps de course : les deux sens mesurés](v3/img/calibration-course-4){ .on-glb }

Pendant le chrono, `Annuler la mesure` arrête l'équipement, et `Je connais les temps : les saisir`
passe à la saisie. Une durée de moins de 0,5 s ou de plus de 180 s est refusée : *Durée trop
courte pour un mouvement réel -- mesure ignorée, recommencez.*

Si vous **connaissez déjà les temps**, `Je connais déjà les temps`, dès l'introduction, ouvre la
saisie : de **0,5 à 180 secondes** par sens. Sous les deux temps, deux réglages fins se règlent
par `Oui` / `Non` : **Tassement des lames** (type Volet) et **Vitesse variable** (Volet, Store
enrouleur, Store banne, Store vénitien). Sur `Oui`, leurs champs apparaissent ; ils sont décrits
ci-dessous. `Valider` enregistre.

![Temps de course : la saisie des temps, avec tassement et vitesse variable](v3/img/calibration-course-5){ .on-glb }

Quand l'assistant est relancé sur un équipement déjà réglé, l'étape montre les temps enregistrés,
avec `Modifier les temps`, `Mesurer à nouveau` et, si le type s'y prête, `Réglage fin : vitesse
variable`.

### Depuis la fiche { #window }

Une fois l'équipement en service, il y a deux façons de reprendre ses temps :

* **les corriger à la main** : ils sont tous dans la tuile
  [Temps de course](edit.md#travel-time) de l'onglet **Réglages** ;
* **les mesurer** : `Mesurer à nouveau`, dans cette tuile, ou la ligne **Temps de course** de la
  mise en service ouvrent la fenêtre ci-dessous.

![Fenêtre Temps de course, onglet Temps de course](v3/img/calibration-fenetre-course){ .on-glb }

| Onglet | Pour quels types | Ce qu'on y règle |
|---|---|---|
| **Temps de course** | tous | la durée d'une course complète, dans chaque sens |
| **Tassement** | Volet | [le tassement des lames](#slat-packing), à la montée et à la descente |
| **Vitesse variable** | Volet, Store enrouleur, Store banne, Store vénitien | [le passage à mi-course](#variable-speed), dans chaque sens |

Chaque onglet a ses deux champs et son bouton `Mesurer`, ou `Mesurer à nouveau` si une valeur
existe déjà. La mesure se déroule comme dans l'assistant, pour ce seul réglage, puis remplit les
champs de l'onglet. **Rien n'est enregistré avant** `Enregistrer`, qui vaut pour les trois onglets
à la fois ; fermer la fenêtre avant demande confirmation. Pendant le chrono, les onglets sont
grisés.

Le bandeau rappelle les temps **enregistrés** de l'onglet ouvert, *non réglé* s'il n'y en a pas, ou
*à faire* si l'équipement n'a jamais été mesuré. Dans ce dernier cas, commencez par les temps de
course : les deux autres onglets s'appuient dessus.

Mesurer le tassement refait la course complète : les temps de course sont mis à jour en même temps.

### Le tassement des lames { #slat-packing }

Pour un équipement de type **Volet**, après la mesure, l'assistant demande : **Les lames se
tassent-elles en fin de fermeture ?**

Sur beaucoup d'équipements, à la fin de la descente, le moteur continue quelques secondes une fois
le bas posé : **les lames se tassent** et les jours entre elles se ferment. Au début de la montée,
c'est l'inverse : **les lames se détassent** d'abord, puis le bas décolle. *Le mesurer permet d'arrêter l'équipement à la bonne hauteur quand
vous lui demandez une position.* Si les lames restent espacées une fois en bas, il n'y a rien à
mesurer.

![Tassement des lames : la question](v3/img/calibration-tassement-1){ .on-glb }

* `Non, terminer` : aucun tassement n'est enregistré.
* `Oui, le mesurer` : on refait chaque sens, **en deux temps**.
    * Pour la **montée** : un premier clic, `Le bas décolle`, **quand les lames ont fini de se
      détasser**, puis un second quand il arrive en butée.
    * Pour la **descente** : un premier clic, `Le bas se pose`, **quand les lames commencent à se
      tasser**, puis un second, `Le moteur s'est arrêté`.
    * `Pas de tassement dans ce sens` si le moteur s'arrête en même temps que l'équipement se
      pose.

    ![Tassement des lames : la montée, premier repère posé](v3/img/calibration-tassement-2){ .on-glb }

* `Valider les temps` termine la mesure. La ligne de la fiche affiche alors *tassement 1,3 s* à
  côté du temps concerné.

Pour le reprendre plus tard, ouvrez l'onglet **Tassement** de la [fenêtre Temps de
course](#window). `Retirer le tassement` y vide les deux champs, et `Enregistrer` le supprime : le
bouton **Ajours** disparaît avec lui.

![Fenêtre Temps de course, onglet Tassement](v3/img/calibration-fenetre-tassement){ .on-glb }

### Les ajours { #slots }

Les **ajours** sont les petits trous entre les lames : l'équipement est en bas, mais il laisse
encore passer un peu d'air et de lumière. Une fois le tassement mesuré **à la montée et à la
descente**, l'appareil sait s'arrêter à cet endroit, et distingue deux positions en bas de course :

| Position | L'équipement | État affiché |
|---|---|---|
| **99 %** | le bas est posé, les lames sont espacées | *Ajours ouverts* |
| **100 %** | les lames sont serrées, plus rien ne passe | *Fermé* |

Il n'y a rien à activer : le bouton **Ajours** apparaît de lui-même.

| Où | Ce qu'il fait |
|---|---|
| [Fenêtre de commande](../../dashboard/control-window.md#controls) et [bandeau de la fiche](edit.md#banner) | ouvre les ajours, que l'équipement soit fermé ou ouvert ; si les ajours sont déjà ouverts, ferme complètement |
| [Plannings](../schedules/create.md#position) | ouvre les ajours à l'heure choisie |
| [Scènes](../scenes/edit.md#devices) | donne les ajours pour consigne à l'équipement |

Les ajours sont aussi disponibles en [MQTT](../../home-automation/mqtt/topics.md).

Les ajours sont réservés au type **Volet**, sans inclinaison. Si l'un des deux temps de tassement
manque ou revient à 0, le bouton disparaît.

!!! tip "Les ajours s'ouvrent trop ou pas assez"

    La radio RTS ne renvoie rien : l'appareil arrête le moteur au temps mesuré. Corrigez
    **Tassement montée** et **Tassement descente** dans la tuile
    [Temps de course](edit.md#travel-time) de la fiche, ou refaites la mesure.

### La vitesse variable { #variable-speed }

Un tablier, une toile ou les rubans d'un store à lames s'enroulent sur un axe et n'avancent pas à
vitesse constante : le moteur tourne à vitesse fixe, mais **plus le rouleau est gros, plus
l'équipement va vite**. Il descend donc vite au départ et ralentit en approchant du bas ; à la montée, il démarre lentement et accélère. Avec une vitesse
supposée constante, une consigne à 50 % l'arrête trop bas.

Pour un **Volet**, un **Store enrouleur**, un **Store banne** ou un **Store vénitien**, l'assistant
pose une dernière question, **facultative** : **Réglage fin : sa vitesse change-t-elle en cours de
route ?**

![Vitesse variable : la question](v3/img/calibration-vitesse-1){ .on-glb }

* `Non, terminer` : la vitesse reste supposée constante.
* `Oui, la mesurer` : on chronomètre le **passage à mi-course** dans chaque sens.
    * Partez d'une butée (**fermé** pour la montée, **ouvert** pour la descente), `Démarrer`,
      puis `À mi-course` quand l'équipement a parcouru **la moitié de sa course**. Il continue
      ensuite jusqu'en butée.
    * Ajustez le repère de ± 0,1 s si besoin, `Mi-course : descente`, puis `Valider les temps`.

    ![Vitesse variable : la montée chronométrée jusqu’à mi-course](v3/img/calibration-vitesse-2){ .on-glb }

Une seule mesure par sens suffit : ESPSomfy-RTS en déduit la courbe complète, et la position
affichée suit le vrai rythme de l'équipement sur toute la course.

Le réglage se reprend **à tout moment** dans l'onglet **Vitesse variable** de la [fenêtre Temps de
course](#window) : mesurer à nouveau, corriger **Mi-course montée** et **Mi-course descente**, en
secondes depuis le départ du moteur en butée, ou `Revenir à une vitesse constante`, qui vide les
deux champs. `Enregistrer` applique. Tant qu'une mi-course est réglée, la ligne de la fiche affiche
*vitesse variable*.

![Fenêtre Temps de course, onglet Vitesse variable](v3/img/calibration-fenetre-vitesse){ .on-glb }

!!! note "Mi-course et tassement"

    Sur un volet qui a un tassement, le chrono de la montée part toujours du démarrage du moteur :
    le temps de détassement est compris dans la mesure, ESPSomfy-RTS le retire lui-même. Le
    passage à mi-course doit tomber **après** ce temps et **avant** l'arrivée en butée, sinon :
    *Le passage à mi-course doit tomber pendant le mouvement : après le détassement des lames et
    avant l'arrivée en butée.*

## Orientation des lames { #slat-tilt }

Pour un **store vénitien** qui oriente ses lames, l'étape **Orientation des lames** mesure le temps
qu'elles mettent à pivoter complètement, dans chaque sens : **Ouverture des lames** et
**Fermeture des lames**. Un moteur 80 bits peut aussi les orienter [par pas](#tilt-steps), sans mesure
de temps.

![Orientation des lames : la mesure de l’ouverture](v3/img/calibration-lames-1){ .on-glb }

1. Les lames doivent être **complètement fermées** : `Fermer les lames d'abord` les y amène.
   `Démarrer`, puis `Arrêter` **dès que les lames sont à plat**.
2. Puis l'inverse : `Mettre les lames à plat d'abord`, `Démarrer`, et `Arrêter` **dès que les
   lames sont complètement fermées**.

Pour un store à **moteur unique (intégré)**, le moteur fait pivoter les lames **avant** de
déplacer l'équipement : on clique **dès que les lames s'arrêtent de bouger et que l'équipement
commence à se déplacer**. `Je connais déjà les temps` permet de les saisir.

Un store à **orientation seule** n'a pas de course : seule cette mesure est faite.

### Par pas { #tilt-steps }

Certains moteurs savent faire pivoter les lames **par petits pas**, comme avec la molette d'une
télécommande. ESPSomfy-RTS leur envoie alors un nombre de pas, et le moteur s'arrête seul : c'est
plus précis qu'un temps, surtout pour une petite inclinaison.

Pour un store en **80 bits**, protocole `RTS`, à **moteur unique (intégré)**, l'étape commence donc
par un essai :

1. Arrêtez l'équipement à mi-hauteur, puis appuyez sur `▲ 6 pas` et sur `▼ 6 pas` en regardant les
   lames.
2. **Les lames ont-elles pivoté un peu, puis se sont-elles arrêtées seules ?** Si rien ne bouge,
   appuyez encore une ou deux fois sur `▲ 6 pas` avant de répondre : après une descente, les
   premiers pas peuvent ne rien faire.
    * `Non` : l'étape mesure un temps, comme ci-dessus.
    * `Oui` : elle compte les pas avec vous.

Mettez d'abord les lames bien à plat, puis comptez, un appui sur `Un pas` à la fois :

| Compteur | Ce que vous faites | Quand vous arrêter |
|---|---|---|
| **Fermer** | `▼ Un pas` | toutes les lames sont fermées, celles du bas comprises |
| **Rouvrir** | `▲ Un pas` | les lames sont de nouveau à plat. Un pas de plus qu'à la fermeture est normal |
| **Sans effet** | faire descendre l'équipement deux ou trois secondes, l'arrêter, puis `▲ Un pas` | les lames commencent à pivoter. Le pas qui les fait bouger n'est pas compté |

`Un appui de trop : retirer 1` corrige le compteur, sans rien envoyer au moteur. `Valider`
enregistre, `Corriger les nombres` les modifie à la main. Si vous les avez déjà, `Je connais déjà les
nombres de pas` saute le comptage.

Les nombres se retrouvent dans la tuile [Orientation des lames](edit.md#slat-tilt) de la fiche, où
l'on repasse aussi d'une méthode à l'autre.

!!! note "Ce qui change avec les pas"

    * L'inclinaison va au pas le plus proche. Avec 13 pas, un pas vaut environ 8 %.
    * Après une ouverture ou une fermeture complète, l'inclinaison attend que le moteur soit au
      repos, jusqu'à une quinzaine de secondes sur un store lent.
    * Pour fermer ou ouvrir complètement les lames, ESPSomfy-RTS envoie quelques pas de plus, afin
      de les amener en butée. À mi-hauteur, l'équipement peut alors bouger un peu.

#### Affiner le rapport entre fermeture et ouverture { #tilt-steps-ratio }

Facultatif. Un pas vers le haut fait souvent pivoter les lames un peu moins qu'un pas vers le bas, et
le comptage ne donne que des pas entiers : un moteur qui a besoin de 13,9 pas pour rouvrir affiche 14.
Pour trouver la décimale, on cumule l'écart sur plusieurs allers-retours des lames.

1. Arrêtez l'équipement à mi-hauteur. Ouvrez la
   [télécommande virtuelle](../../dashboard/virtual-remote.md#advanced), onglet **Avancé**, section
   **Pas à pas**.
2. Avec un **Nombre de pas** de 1, mettez les lames **bien à plat** avec `Monter par pas`, sans
   dépasser. Réglez ensuite le **Nombre de pas** sur 10.
3. Cinq fois de suite : `Descendre par pas`, puis `Monter par pas`. Attendez l'arrêt des lames avant
   chaque appui, sinon le moteur s'interrompt. Les lames ne doivent **jamais se fermer
   complètement** : si elles y arrivent, recommencez avec moins de pas.
4. Les lames sont maintenant un peu fermées. Remettez le **Nombre de pas** à 1 et comptez les
   `Monter par pas` qu'il faut pour les remettre à plat.
5. Dans la tuile [Orientation des lames](edit.md#slat-tilt), corrigez **Pour les rouvrir** :

    **Pour les rouvrir** = **Pour fermer les lames** × (pas descendus + pas comptés) ÷ pas descendus

Exemple : 13 pas pour fermer les lames, 5 × 10 = 50 pas descendus et 3 pas comptés à la fin donnent
13 × 53 ÷ 50 = 13,8.

### Délai avant pivotement { #tilt-delay }

Sur certains moteurs intégrés, le moteur tourne un instant avant d'entraîner les lames.
ESPSomfy-RTS calcule l'inclinaison au chronomètre : sans réglage, ce temps est compté comme du
pivotement, et une petite inclinaison s'arrête avant que les lames aient vraiment bougé. Avec des
lames qui pivotent en 1,3 s, une inclinaison à 25 % fait tourner le moteur 0,3 s : sur un moteur
qui met 0,5 s à entraîner les lames, rien ne bouge.

Pour un store à **moteur unique (intégré)**, l'assistant pose la question après la mesure de
**Fermeture des lames** : **Le moteur tourne-t-il un instant avant d'entraîner les lames ?** `Oui`
affiche le champ **Délai avant pivotement (s)**, `Valider` enregistre. Le même choix figure dans la
saisie de `Je connais déjà les temps`, et le champ dans la tuile
[Orientation des lames](edit.md#slat-tilt) de la fiche. Il ne sert pas quand les lames s'orientent
[par pas](#tilt-steps).

![Orientation des lames : le délai avant pivotement](v3/img/calibration-pivotement-1){ .on-glb }

Le délai est **compris** dans les temps des lames, comme le tassement dans les temps de course :
le chrono de la mesure part au démarrage du moteur, et ESPSomfy-RTS retire lui-même le délai. Il
s'applique au début de chaque pivotement des lames, y compris avant ou après un déplacement ;
pendant ce temps, l'inclinaison affichée ne bouge pas. 0 par défaut, 5 s au plus, et au moins une
demi-seconde de moins que les temps des lames.

Pour le régler, partez de lames fermées et demandez une petite inclinaison, 10 ou 20 %. Si les
lames ne bougent pas, augmentez le délai par pas de 0,1 s jusqu'à ce qu'elles commencent tout juste
à pivoter.

## Ordre lames / course { #slats-travel-order }

Sur un store à **moteur unique (intégré)**, l'assistant doit savoir **ce qui bouge en premier** :
*Certains moteurs à tilt intégré inclinent les lames avant de déplacer l'équipement, d'autres font
l'inverse selon le sens.*

![Ordre lames / course : la question](v3/img/calibration-ordre-1){ .on-glb }

1. *Appuyez sur **Monter** et regardez ce qui bouge **en premier**.* `■ Arrêter` l'arrête.
2. **Qu'est-ce qui a bougé en premier ?** `Les lames ont pivoté`, ou `L'équipement s'est déplacé`.
3. *Même chose dans l'autre sens.*

La ligne affiche ensuite **lames d'abord** ou **course d'abord**, pour chaque sens. Rouverte depuis
la fiche, l'étape montre deux interrupteurs, **Inclinaison avant l'ouverture** et **Inclinaison
avant la fermeture**, avec `Retester` et `Enregistrer`.

## Pages liées { #related }

* [Créer un équipement](create.md)
* [Modifier un équipement](edit.md)
* [La position favorite](options.md#favorite-position) : sa mesure demande les temps de
  course
