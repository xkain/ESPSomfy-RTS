# Équipements

Un équipement, c'est l'« identité numérique » d'un de vos moteurs : son adresse radio, son type,
ses temps de course. ESPSomfy-RTS en a besoin pour parler au moteur **et** pour rester synchronisé
avec vos télécommandes physiques, car le protocole RTS ne lui permet jamais d'interroger le moteur.

---

<img class="on-glb" width="100%" src="../img/equipements-1-clair.webp#only-light" /><img class="on-glb" width="100%" src="../img/equipements-1-sombre.webp#only-dark" />

## 1. Ce qu'il faut savoir avant de commencer { #before-you-start }

| | |
| --- | --- |
| **Nombre d'équipements** | 30 au maximum |
| **Télécommandes liées** | 7 par équipement |
| **Adresse radio** | 24 bits, générée depuis l'adresse MAC de l'ESP32 |

!!! important "Important"

    **Le moteur ne répond jamais.** Le RTS n'émet que dans un sens : aucun moteur ne confirme quoi
    que ce soit, et aucun ne dit où il se trouve. Tout ce que l'interface affiche — position,
    pourcentage, mouvement en cours — est **calculé** à partir des temps de course que vous
    renseignez. D'où l'importance des deux chapitres qui suivent.

## 2. Créer l'équipement { #create-device }

`AJOUTER ÉQUIPEMENT` ouvre la fiche. Renseignez-la, puis `CRÉER`.

!!! note "Note"

    Tant que vous n'avez pas cliqué sur `CRÉER`, rien n'est enregistré et les boutons de la zone de
    visualisation restent grisés. Les options `APPAIRER`, `LIER TÉLÉCOMMANDE` et `DÉFINIR CODE`
    n'apparaissent qu'après.

Une fois l'équipement créé, `CRÉER` devient `ENREGISTRER` pour vos modifications ultérieures.

### Identification et type { #identification }

* **Nom** — jusqu'à 20 caractères, n'importe quel caractère imprimable.
* **Pièce** — range l'équipement dans une pièce, **Accueil** par défaut. C'est ce qui alimente le
    filtre du [Tableau de bord](../dashboard.md) — voir [Pièces](rooms.md).
* **Type** — détermine l'icône, les boutons disponibles et les fonctions offertes. Seuls les
    stores vénitiens ont une inclinaison, seuls les garages ont une lumière.

    | Icône | Nom | Description | Fonctions |
    | :---: | :--- | :--- | :--- |
    | ![Roller Shade](hardware/img/type-roller) | **Store enrouleur** | Toile pleine qui s'élève ou s'abaisse via un tube rotatif supérieur. | Haut, Bas, My |
    | ![Shutter](hardware/img/type-shutter) | **Volet** | Tablier composé de lames articulées s'enroulant dans un coffre. | Haut, Bas, My, Soleil |
    | ![Blind](hardware/img/type-blind) | **Store Vénitien** | Lames reliées par des cordons. Inclut souvent un mécanisme d'inclinaison (Tilt). | Haut, Bas, My, Tilt, Soleil |
    | ![Drapery Left](hardware/img/type-drapery-left) | **Rideau (Gauche)** | Tringle coulissante qui s'ouvre de la droite vers la gauche (fixé à gauche). | Haut, Bas, My, Soleil |
    | ![Drapery Right](hardware/img/type-drapery-right) | **Rideau (Droite)** | Tringle coulissante qui s'ouvre de la gauche vers la droite (fixé à droite). | Haut, Bas, My, Soleil |
    | ![Drapery Center](hardware/img/type-drapery-center) | **Rideau (Central)** | Rideau à deux panneaux s'ouvrant depuis le centre vers les côtés. | Haut, Bas, My, Soleil |
    | ![Awning](hardware/img/type-awning){ width="60" } | **Store banne** | Mécanisme horizontal qui se déploie pour couvrir une zone (terrasse). | Haut, Bas, My, Soleil |
    | ![Garage 1](hardware/img/type-garage1) | **Garage (1 bouton)** | Moteur avec une seule fonction cyclique (Toggle). **Note :** privilégiez la version 3 boutons si possible. | Cycle, Lumière |
    | ![Garage 3](hardware/img/type-garage1) | **Garage (3 boutons)** | Porte de garage utilisant des commandes distinctes : Ouvrir, Fermer et Stop. | Haut, Bas, My, Lumière |
    | ![Switch 1](v2/img/type-switch1) | **Contact Sec** | Appareils RTS pilotant des relais simples (ON/OFF alterné). | Cycle |
    | ![Switch 2](v2/img/type-switch1) | **Contact Sec (2 boutons)** | Micro-récepteurs utilisant un bouton pour l'ouverture et l'autre pour la fermeture. | Haut, Bas |
    | ![Gate Left](hardware/img/type-gate-left) | **Portail (Gauche)** | Contrôleur où Haut ouvre et Bas ferme. Vantail représenté à gauche. | Haut, Bas, My |
    | ![Gate Right](hardware/img/type-gate-right) | **Portail (Droite)** | Contrôleur où Haut ouvre et Bas ferme. Vantail représenté à droite. | Haut, Bas, My |
    | ![Gate Center](hardware/img/type-gate-center) | **Portail (Double)** | Portail à deux battants s'ouvrant depuis le centre vers les côtés. | Haut, Bas, My |
    
   > **Conseil pour les portes de garage :** même si votre télécommande physique n'a qu'un bouton,
   > essayez le type **Garage (3 boutons)**. La plupart des moteurs récents acceptent les ordres
   > séparés, bien plus fiables pour une automatisation qu'une bascule unique.

* **Protocole** — **RTS** (standard), **RTW** (ASA Motors en Europe), **RTV** (variante calée sur
    433,92 MHz), ou **IO-Relay** / **IO-Remote** pour un pilotage filaire, décrit dans
    [Contrôle des moteurs avec GPIO](../hardware/gpio-motor-control.md).
* **Bits** — **56-bit** ou **80-bit**. Les moteurs à molette d'inclinaison utilisent souvent le
    80-bit.
* **ID Télécommande** — l'adresse 24 bits de cet équipement.

!!! note "Note"

    **Protocole** et **Bits** reprennent par défaut ce que vous avez réglé dans
    [Configurer la Radio](../radio/configure.md).

!!! warning "Avertissement"

    **Deux règles absolues sur l'adresse.**

    Elle doit être **unique** — parmi vos équipements, vos groupes, et les télécommandes physiques à
    portée. Deux équipements qui la partagent répondent aux mêmes ordres, et leurs codes tournants
    se mélangent.

    Et elle ne doit **jamais changer après l'appairage** : c'est elle que le moteur a retenue. La
    modifier revient à perdre le lien, qu'il faudra refaire.

    *Depuis la v2.6.1, l'appareil refuse une adresse déjà prise par un autre équipement ou par un
    groupe. Il ne connaît pas vos télécommandes physiques : pour elles, c'est à vous d'y veiller.*

### La zone de visualisation { #preview-area }

<img class="on-glb" height="101" src="../img/equipements-2-clair.webp#only-light" /><img class="on-glb" height="101" src="../img/equipements-2-sombre.webp#only-dark" />

Elle permet d'essayer vos réglages sans quitter la fiche. Les boutons sont **grisés** tant que
l'équipement n'a pas été créé, et ils n'obéissent qu'aux valeurs **enregistrées** : après une
modification, cliquez sur `ENREGISTRER` avant d'essayer.

## 3. Les temps de course { #travel-times }

Tout s'exprime en **millisecondes** — 1 s = 1000 ms. La valeur par défaut est 10 000, soit dix
secondes.

* **Temps montée / descente** — la durée d'une course complète, dans chaque sens.
* **Type d'inclinaison** — n'apparaît que pour un **store vénitien** :

| Type | Ce que c'est |
| --- | --- |
| **Aucun** | Pas de mécanisme d'inclinaison. |
| **Moteur inclinaison** | Un moteur séparé, piloté par appuis longs. |
| **Intégré** | Un seul moteur pour l'inclinaison et la levée : il incline à fond avant de lever. |
| **Inclinaison seule** | Seule l'inclinaison est pilotable. |
| **Inclinaison Euro** | Moteurs gérant appuis courts et longs. |

* **Pas (80-bit uniquement)** — le pas de la molette d'inclinaison, de 1 à 1000. Il demande un peu
    d'essais pour trouver le rapport entre levée et inclinaison.

<p align="center">
  <img class="on-glb" alt="Réglage Step Size" src="../img/equipements-3-clair.webp#only-light" /><img class="on-glb" alt="Réglage Step Size" src="../img/equipements-3-sombre.webp#only-dark" />
</p>

!!! important "Important"

    **Chronométrez vraiment, les deux sens séparément.** Le poids du tablier rend la montée plus
    lente que la descente. Comme la position affichée est entièrement calculée à partir de ces deux
    nombres, une valeur approximative se traduit par un pourcentage qui dérive à chaque mouvement.

## 4. Les options { #options }

### Capteurs { #sensors }

* **Capteur solaire** — fait apparaître une icône soleil sur le tableau de bord, pour activer ou
    désactiver la prise en compte du soleil par le moteur.

      <img class="on-glb" width="471" src="../img/equipements-4-clair.webp#only-light" /><img class="on-glb" width="471" src="../img/equipements-4-sombre.webp#only-dark" />

* **Capteur lumière** — réservé aux types **Garage**, fait apparaître une icône ampoule.

     <img class="on-glb" width="463" src="../img/equipements-5-clair.webp#only-light" /><img class="on-glb" width="463" src="../img/equipements-5-sombre.webp#only-dark" />

!!! note "Note"

    Ces deux options n'inventent rien : elles supposent qu'un capteur physique est réellement lié au
    moteur. Et le capteur doit aussi être lié à ESPSomfy-RTS pour que l'interface sache ce qu'il a
    déclenché — voir le chapitre 7.

### Sens et affichage { #direction-display }

* **Commandes (Inverser)** — si l'équipement descend quand vous demandez de monter.
* **Position (Inverser %)** — par défaut **100 % = fermé**, la convention Somfy. À cocher si vous
    préférez l'inverse.

!!! tip "Astuce"

    Inverser les commandes est un pansement : si le moteur descend quand on lui dit de monter, c'est
    son propre sens qu'il faudrait corriger, sur le moteur. La case est là pour les cas où ce n'est
    pas possible.

### Fiabilité { #reliability }

* **Répétitions de trame** — de **aucune répétition** à **20 fois**, une répétition par défaut.
* **Favoris (Simuler)** — si le moteur ne sait pas mémoriser une position My, l'appareil simule
    l'arrêt en calculant le temps de trajet. Cela repose entièrement sur vos temps de course.

!!! important "Important"

    N'augmentez la répétition que pour un moteur qui rate des ordres — typiquement un moteur à
    batterie, lent à se réveiller. **Pendant qu'il émet, l'appareil n'écoute pas** : chaque
    répétition inutile est du temps d'écoute perdu, et vos télécommandes physiques passent par cette
    écoute.

    Une répétition prolonge la même trame, comme une touche maintenue : sur un store vénitien ou un
    BSO, plus d'une répétition peut changer la course en petit pas d'orientation des lames.

## 5. Appairer le moteur { #pair-motor }

L'appairage écrit l'adresse d'ESPSomfy-RTS dans la mémoire du moteur. C'est exactement ce que vous
feriez pour ajouter une télécommande physique.

!!! important "Important"

    **Le va-et-vient est votre seul indicateur.** Le moteur ne renvoie aucune confirmation : la seule
    preuve qu'une étape a réussi est le bref mouvement d'aller-retour, le « jog ».

### La procédure pas à pas { #pairing-procedure }

1. **Lancez l'assistant** avec `APPAIRER`, sous la zone de visualisation de la fiche.

2. **Ouvrez la mémoire du moteur** : sur votre télécommande d'origine, maintenez le bouton `PROG`
    au dos jusqu'au va-et-vient, puis `SUIVANT`. Le moteur reste en mode programmation environ
    deux minutes : vous avez le temps de poursuivre.

    <img class="on-glb" width="729" src="../img/equipements-6-clair.webp#only-light" /><img class="on-glb" width="729" src="../img/equipements-6-sombre.webp#only-dark" />

3. **Envoyez le signal d'appairage** : cliquez sur `PROG` dans l'assistant. Le moteur effectue un
    second va-et-vient : il vient d'enregistrer l'adresse. Sur certains modèles, il faut maintenir
    le bouton appuyé. **S'il ne bouge pas, n'allez pas plus loin** : reprenez à l'étape 2. Sinon,
    `SUIVANT`.

    <img class="on-glb" width="729" src="../img/equipements-7-clair.webp#only-light" /><img class="on-glb" width="729" src="../img/equipements-7-sombre.webp#only-dark" />

4. **Validez** avec `APPAIRAGE RÉUSSI` : l'assistant se ferme et le bouton `APPAIRER` devient
    `DÉSAPPAIRER`.

    <img class="on-glb" width="729" src="../img/equipements-8-clair.webp#only-light" /><img class="on-glb" width="729" src="../img/equipements-8-sombre.webp#only-dark" />

!!! warning "Avertissement"

    **Ne confirmez pas un mouvement qui n'a pas eu lieu.** L'appairage et le désappairage sont la
    **même commande** : le moteur bascule d'un état à l'autre. Si vous validez à tort, vous ne savez
    plus dans quel état il est, et il faudra un désappairage pour repartir proprement. Un équipement
    qui fait plus d'un va-et-vient vient probablement d'être détaché.

!!! note "Note"

    **Désappairer** suit exactement la même procédure.

    **La portée n'est presque jamais le problème** : à l'émission, l'appareil porte bien plus loin
    qu'une télécommande Somfy. Un appairage qui
    échoue vient le plus souvent du mode programmation du moteur, refermé trop vite.

### Le mode expert { #expert-mode }

Un commutateur **Mode Expert** en haut de l'assistant supprime les étapes intermédiaires et
regroupe tout sur une seule page : il ne reste que `PROG`, `APPAIRAGE RÉUSSI` et `ANNULER`. Utile
quand on enchaîne beaucoup d'équipements et qu'on connaît déjà le principe du jog.

C'est le même réglage que dans l'assistant d'association d'un groupe — voir
[Groupes](groups.md) — et il revient au mode guidé au rechargement de la page.

<img class="on-glb" width="400" src="../img/equipements-9-clair.webp#only-light" /><img class="on-glb" width="400" src="../img/equipements-9-sombre.webp#only-dark" />

## 6. Lier vos télécommandes physiques { #link-remotes }

Sans cela, **la position affichée devient fausse dès que quelqu'un touche une télécommande
réelle** : l'appareil n'a aucun moyen de savoir que le moteur a bougé. Lier une télécommande, c'est
lui demander d'écouter cette adresse et de mettre son calcul à jour.

1. `LIER TÉLÉCOMMANDE` met l'interface en écoute.
2. Appuyez sur un bouton de la télécommande réelle — `MONTER` est le plus simple.
3. L'adresse est capturée et l'assistant se ferme seul.

<img class="on-glb" width="828" alt="Copie d&#39;écran_20260520_113543" src="../img/equipements-10-clair.webp#only-light" /><img class="on-glb" width="828" alt="Copie d&#39;écran_20260520_113543" src="../img/equipements-10-sombre.webp#only-dark" />

Un bloc apparaît alors avec l'adresse et le code tournant de la télécommande.

!!! important "Important"

    **Une télécommande de groupe doit être liée à chaque équipement qu'elle commande.** Un canal de
    Telis qui pilote quatre équipements se lie quatre fois, une fois par équipement — sinon seuls ceux que
    vous avez liés suivront l'affichage.

!!! note "Note"

    **7 télécommandes au maximum par équipement**, capteurs compris. Pour en retirer une, la croix
    rouge dans la liste des télécommandes liées.

<img class="on-glb" width="877" alt="Copie d&#39;écran_20260520_113114" src="../img/equipements-11-clair.webp#only-light" /><img class="on-glb" width="877" alt="Copie d&#39;écran_20260520_113114" src="../img/equipements-11-sombre.webp#only-dark" />

## 7. Lier un capteur { #link-sensor }

Un capteur de soleil ou de vent — **Soliris**, **Eolis** — se lie comme une télécommande, avec le
même `LIER TÉLÉCOMMANDE`. Il n'envoie pas d'ordre de bouton, mais ESPSomfy-RTS intercepte ses
trames et en déduit l'action : sans la liaison, votre interface ne saura pas que le store s'est
replié par sécurité.

La difficulté est de le faire émettre pendant l'écoute :

* faire tourner l'anémomètre vite — un sèche-cheveux ou un souffleur de feuilles suffit ;
* couvrir le capteur solaire pour simuler un changement de luminosité ;
* appuyer brièvement sur son bouton `PROG`, s'il en a un.

## 8. Définir le code tournant { #rolling-code }

<img class="on-glb" width="800" src="../img/equipements-12-clair.webp#only-light" /><img class="on-glb" width="800" src="../img/equipements-12-sombre.webp#only-dark" />

Chaque commande envoyée incrémente de 1 un compteur, côté appareil **et** côté moteur. C'est ce
qui empêche de rejouer une trame enregistrée.

!!! danger "Attention"

    **Ne modifiez cette valeur que si vous savez pourquoi.** Si le code envoyé sort de la petite
    fenêtre de tolérance que le moteur accepte, celui-ci ignore la commande — et le rattrapage passe
    souvent par une réinitialisation complète de sa mémoire.

    `DÉFINIR CODE` sert surtout à **lire** la valeur, ou à la rétablir après avoir restauré une
    configuration sur un autre module.

---

## Étape suivante { #next-step }

* [Groupes](groups.md) — commander plusieurs équipements d'une seule trame.
* [Tableau de bord](../dashboard.md) — les cartes, les boutons et les fenêtres de positionnement.
* [Télécommande virtuelle](virtual-remote.md) — émettre sans télécommande physique.

