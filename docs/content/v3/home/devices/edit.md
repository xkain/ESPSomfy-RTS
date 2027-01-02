# Modifier un équipement

Un clic sur un équipement, dans la [liste des équipements](index.md#list) ou la page
[Habitation](../index.md), ouvre sa fiche. On y
commande l'équipement, on change ses réglages, on gère ses télécommandes et ses plannings, et on
refait une étape de sa mise en service. Elle se lit en un bandeau et quatre onglets : **Général**,
**Télécommandes liées**, **Réglages** et **Plannings**.

![Fiche d'un équipement, onglet Général](v3/img/equipements-fiche){ .on-glb }

## Le bandeau { #banner }

Le bandeau est à gauche sur ordinateur, en haut de la page sur tablette et téléphone (sous
1000 px).

| Élément | Contenu |
|---|---|
| **Dessin** | l'équipement, dessiné comme sur le tableau de bord, à sa position du moment |
| **Titre** | le type de l'équipement : *Store enrouleur*, *Volet*… |
| **Sous-titre** | l'état : *Ouvert*, *Fermé*, *Ajours ouverts*, *62 %*… ; pour un store à lames, l'inclinaison suit (*40 % · 30 %*) |
| **Description** | la pièce |
| **Commandes** | **Ouvrir**, **My** et **Fermer**, ou **Actionner** seul pour un type à une touche ; **Orientation des lames** pour un store à lames ; **Ajours** pour un volet qui les gère ; puis **Télécommande** |
| **Pastilles** | la pièce, puis le protocole, la longueur de trame et l'ID : *RTS · 56 bits · ID 123456* ; pour un relais, le protocole seul |
| **Aide** | sur téléphone (sous 768 px), le bouton **?** (*Aide sur cette page*) en haut à droite ouvre cette page de documentation |

Les commandes sont des boutons à icône ; leur nom s'affiche au survol. **My** n'apparaît pas pour
les types sans position favorite : garage et portail à une touche, interrupteurs.

**Orientation des lames** n'existe que pour un store vénitien à moteur d'orientation, à moteur
unique ou en mode Euro. Enfoncé, il fait de **Ouvrir** et **Fermer** des commandes de lames : elles
orientent les lames sans déplacer l'équipement. **My** reste une commande **My** ordinaire.
Rappuyer rend aux deux boutons la course.

**Ajours** n'existe que pour un volet dont le tassement est mesuré dans les deux sens (voir
[Les ajours](calibration.md#slots)). Il ouvre les petits trous entre les lames et reste allumé
tant qu'ils sont ouverts ; rappuyer ferme complètement.

![Bandeau d'un volet, ajours ouverts](v3/img/equipements-fiche-ajours){ .on-glb width="320" }

**Télécommande** ouvre la [télécommande virtuelle](../../dashboard/virtual-remote.md) de l'équipement.

Le titre et les pastilles suivent les champs de l'onglet **Général** pendant la saisie, avant même
l'enregistrement. Sur tablette et téléphone, la description et les pastilles sont masquées.

## Enregistrer { #save }

Les champs des onglets **Général** et **Réglages** ne s'appliquent pas tout de suite. Dès qu'un champ
change, il est marqué et une barre d'enregistrement apparaît : *2 modification(s) non
enregistrée(s)*, la liste des changements (*Nom : Salon → Séjour*), `Annuler` qui remet les
valeurs enregistrées, et `Enregistrer`.

Avant d'enregistrer, l'interface vérifie :

| Vérification | Message |
|---|---|
| **Nom** de 1 à 20 caractères | *Vous devez fournir un nom pour l'équipement compris entre 1 et 20 caractères.* |
| **ID Équipement** entre 1 et 16777215 | *L'adresse de la télécommande doit être un nombre compris entre 1 et 16777215. Ce nombre doit être unique pour tous les équipements.* |
| **ID Équipement** libre | *L'ID est déjà celui de l'équipement « Fenêtre rue ».* ou *… du groupe « Séjour ».*, suivi de *Chaque équipement et chaque groupe doit avoir son propre ID, sinon les deux répondent à la même commande.* |
| **Temps de course** et **des lames** entre 0,5 et 180 s | *Les temps de course doivent être compris entre 0,5 et 180 secondes.* (ou *Les temps des lames…*) |
| **Tassement** entre 0 et 180 s, et plus court que la course | *Le tassement des lames doit être compris entre 0 et 180 secondes.* ; *Le tassement doit être plus court que le temps de course : il doit rester au moins une demi-seconde de mouvement.* |
| **Mi-course** pendant le mouvement | *Le passage à mi-course doit tomber pendant le mouvement : après le détassement des lames et avant l'arrivée en butée.* |
| **Délai avant pivotement** entre 0 et 5 s, et plus court que les temps des lames | *Le délai avant pivotement doit être compris entre 0 et 5 secondes.* ; *Le délai avant pivotement doit être plus court que les temps des lames : il doit rester au moins une demi-seconde de pivotement.* |
| **GPIO** d'un relais distincts | *Pour les moteurs contrôlés par GPIO, les sélections GPIO de montée et de descente doivent être uniques.* (et la variante avec **My** pour IO_Remote) |

Un enregistrement réussi affiche *Enregistré avec succès*. Quitter la fiche avec des modifications
en attente demande confirmation : **Modifications non enregistrées**, avec `Quitter sans
enregistrer` et `Rester sur la page`.

Les onglets **Télécommandes liées** et **Plannings**, comme les étapes de mise en service, ne
passent pas par cette barre : chaque action y est enregistrée à sa confirmation.

## Général { #general }

| Tuile | Ce qu'elle montre ou permet |
|---|---|
| **Identité** | **Nom** (20 caractères au plus), **Type**, **Type d'inclinaison** (store vénitien seulement) et **Pièce**. `Ajouter Pièce` crée une pièce sans quitter la fiche et la choisit (voir [Pièces](../rooms.md#from-a-page)). **Afficher sur le tableau de bord** : `Oui` / `Non` |
| **Récapitulatif** | l'essentiel en lecture : type, pièce, protocole et longueur de trame (*RTS · 56 bits*), **ID Équipement** sur sa propre ligne (pas pour un relais), sens, temps de course, temps des lames, position **My**, comportement du contact, position inversée, capteur solaire, répétitions, retour lumineux, nombre de télécommandes liées (*n/15*) et de plannings. Seules les lignes utiles au type s'affichent |
| **Activité** | **Dernière commande envoyée** et **Télécommande entendue** (*il y a 12 secondes · Monter*, *à l'instant · -63 dBm*, ou *aucune depuis le démarrage*), **Appairage** (*Appairé* ou *Non appairé*) et le **Numéro interne** de l'équipement |

Le **Type d'inclinaison** propose `Aucun`, `Moteur inclinaison`, `Intégré`, `Inclinaison seule` et
`Inclinaison Euro` : voir [Mise en service](create.md#type) pour ce que chacun veut dire.

**Afficher sur le tableau de bord** à `Non` retire la carte de l'équipement du
[tableau de bord](../../dashboard/index.md) : *la carte n'apparaît plus sur le tableau de
bord, mais reste pilotable par les plannings et les systèmes domotiques connectés.* Le choix vaut
pour tous les navigateurs.

Changer le type ou le type d'inclinaison met à jour sur-le-champ, sans enregistrer, les réglages
proposés et la liste de la mise en service : un store vénitien passé en `Intégré` fait apparaître
aussitôt les étapes des lames.

L'activité est tenue en mémoire vive par l'appareil : elle couvre les commandes de l'interface,
des plannings, de MQTT, des groupes et des répétitions, et repart de zéro à chaque redémarrage.
**Télécommande entendue** n'apparaît que si l'équipement a des télécommandes liées.

## Télécommandes liées { #remotes }

![Fiche d'un équipement, onglet Télécommandes liées](v3/img/equipements-fiche-remotes){ .on-glb }

Un moteur RTS ne dit jamais où il est. Quand vous utilisez sa télécommande d'origine, ESPSomfy-RTS
ne le sait que s'il **écoute** cette télécommande : sinon, la position affichée devient fausse au
premier appui. Lier une télécommande à un équipement, c'est lui demander de suivre ses appuis.

L'onglet le rappelle en tête : *Une télécommande liée continue de piloter l'équipement ;
ESPSomfy-RTS l'écoute pour garder l'état affiché à jour.* Suivent le nombre de places prises
(*n/15*), puis, dès qu'une télécommande est liée, le rappel du
[répéteur](../../controller/radio/index.md#repeater) : *Le moteur entend mal une télécommande ?
ESPSomfy-RTS peut la répéter. n/7 places utilisées.* et `Voir tous les répéteurs`.

La liste commence par la tuile `Lier Télécommande` (*Appuyez ensuite sur une de ses touches*),
grisée quand les 15 places sont prises. Suit une tuile par télécommande. Une télécommande se lie
aussi dès la création, quand l'assistant l'a entendue : voir
[Créer un équipement](create.md#remote).

### Lier une télécommande { #link }

![Fenêtre Lier Télécommande](v3/img/equipements-tache-lier){ .on-glb }

1. Cliquez sur la tuile `Lier Télécommande`. La fenêtre s'ouvre déjà **en écoute** : *Recherche en
   cours… Appuyez sur un bouton de la télécommande à lier.* Si l'équipement a déjà des
   télécommandes liées, `Annuler` arrête l'écoute et affiche leur liste.
2. Appuyez sur une touche de la télécommande, près de l'appareil (**Monter** est la plus simple).
3. Dès que le signal est entendu, la télécommande est liée et l'écoute s'arrête : *Télécommande
   liée avec succès (signal : -63 dBm)*, avec son protocole, sa longueur de trame, son adresse et
   son signal.

| Résultat | Message |
|---|---|
| Rien entendu en 30 secondes | **Aucune télécommande entendue** — *Vérifiez sa pile ou rapprochez-vous de l'appareil, puis réessayez.* `Réessayer` |
| Déjà liée à cet équipement | *Cette télécommande est déjà liée à cet équipement.* |
| Liée aussi à un autre équipement | *Elle pilote aussi « Fenêtre rue » : une télécommande peut piloter plusieurs équipements.* La liaison se fait quand même |
| 15 places prises | *Toutes les places de télécommande de cet équipement sont prises. Déliez-en une pour en ajouter une autre.* |

Sous le résultat, la fenêtre liste les télécommandes déjà liées (*Télécommandes liées · n/15*), avec
leur nom et leur signal. `Lier une autre télécommande` relance l'écoute ; `Fermer` revient à la
fiche.

!!! important "Une télécommande qui commande plusieurs équipements"

    Une télécommande à plusieurs canaux, ou un canal qui commande plusieurs équipements à la fois,
    doit être liée à **chacun** de ces équipements dans l'interface. Sinon, seuls ceux qui
    l'écoutent suivent ses appuis.

### La tuile d'une télécommande { #tile }

![Tuile d'une télécommande liée](v3/img/equipements-tuile-telecommande){ .on-glb width="260" }

| Zone | Contenu |
|---|---|
| **Menu ⋮** | `Délier de l'équipement` |
| **Nom** | un champ libre de 20 caractères, *Émetteur 1* par défaut ; il s'enregistre seul en quittant le champ. Une télécommande liée à plusieurs équipements porte le même nom partout. L'appareil retient **64 noms** au plus, tous équipements confondus : une télécommande liée à plusieurs équipements ne compte qu'une fois, mais chaque canal d'une télécommande multicanal compte pour un |
| **ADDR** | son adresse radio |
| **Répéter** | `Oui` / `Non` : *Relayée par l'appareil*, ou *Si le moteur l'entend mal*. Appliqué tout de suite ; grisé quand les 7 places du répéteur sont prises |
| **Pied** | **Signal**, le niveau du dernier appui entendu en dBm, et **CODE**, son dernier code tournant reçu |

* **Répéter** demande à l'appareil de relayer cette télécommande, pour un moteur qui l'entend mal.
  Les places du répéteur (7) sont communes à tout l'appareil : voir
  [Répéteur](../../controller/radio/index.md#repeater).
* Le **signal** est celui du dernier appui entendu. L'appareil ne le garde pas après un
  redémarrage : le navigateur affiche alors la dernière valeur qu'il a vue.
* La ligne **Télécommande entendue** de l'onglet [Général](#general) dit quand une télécommande
  liée a été entendue pour la dernière fois.

### Délier une télécommande { #unlink }

`Délier de l'équipement`, dans le menu ⋮ d'une tuile, demande **Dissocier cette télécommande ?** —
*« Store vénitien » ne suivra plus ses appuis. Le moteur, lui, continue de lui obéir.*

### Les capteurs soleil et vent { #sensors }

Un capteur Somfy (soleil, vent) commande le moteur par radio, comme une télécommande. Pour que la
position affichée suive ce qu'il fait faire à l'équipement (le vent souffle trop fort, le store
remonte), liez-le de la même façon : il faut seulement le faire émettre pendant l'écoute.

* Faire tourner l'anémomètre rapidement (un sèche-cheveux fait l'affaire).
* Couvrir puis découvrir le capteur solaire.
* Appuyer brièvement sur la touche **Prog** du capteur, s'il en a une.

## Réglages { #settings }

![Fiche d'un équipement, onglet Réglages](v3/img/equipements-fiche-settings){ .on-glb }

| Tuile | Ce qu'elle montre ou permet |
|---|---|
| **Mise en service** | les étapes du type et leur état, *n/m* faites |
| **Temps de course** | les temps de chaque sens, le tassement, la vitesse variable, et les temps des lames |
| **Contact** | le comportement d'un interrupteur |
| **Comportement** | sens des commandes, sens de la position, capteur solaire, répétitions, retour lumineux, taille du pas |
| **Position "My"** | la position favorite |
| **Communication** | protocole, longueur de trame, ID, broches d'un relais |
| **Télécommande virtuelle** | l'allure de la télécommande virtuelle de l'équipement |
| **Zone sensible** | le code tournant et la suppression |

### Mise en service { #setup }

La tuile titre **Mise en service · n/m**, avec une barre de progression. Chaque ligne est une étape
de la [mise en service](create.md#setup) : son numéro, ou une coche quand elle est faite,
son titre et ce qu'elle a réglé (*Sens normal*, *14,2 s / 13,1 s*, *My à 62 %*), ou *à faire*.

Un clic sur une ligne ouvre cette seule étape dans sa fenêtre, sans repasser par tout l'assistant.
Une étape déjà faite montre d'abord ce qu'elle a réglé, avec de quoi la refaire ; **Temps de
course** ouvre sa [fenêtre à onglets](calibration.md#window). Si la fiche a des
modifications en attente, elles sont enregistrées avant que l'étape démarre : l'étape part ainsi
du bon type, et un enregistrement ultérieur de la fiche n'écrase pas ce qu'elle a mesuré.

Sous la liste, un bouton relance l'assistant : `Lancer l'assistant` si aucune étape n'est faite,
`Reprendre avec l'assistant` s'il en reste, `Relancer l'assistant` quand tout est fait. L'assistant
part de la première étape à faire, puis passe par toutes les suivantes, faites comprises, ouvertes
sur leur réglage du moment. La fiche se recharge à la fermeture.

Dessous, un conseil, qui dépend de l'état :

| État | Conseil |
|---|---|
| Des étapes restent à faire | *Le bouton reprend avec l'assistant là où vous en étiez ; pour ne refaire qu'une étape, cliquez sur sa ligne.* |
| Tout est fait | *Si l'équipement part dans le mauvais sens, inutile de le réappairer : la ligne « Sens de rotation » l'inverse à tout moment.* |
| Tout est fait, type à une touche | *Si cet équipement ne répond pas toujours, augmentez le nombre de répétitions dans l’onglet Réglages de sa fiche.* |

Un équipement créé avant les étapes de mise en service, et déjà appairé, n'affiche pas d'état pour
les autres lignes : rien ne dit ce qui a été fait.

### Temps de course { #travel-time }

Un tableau : une ligne par réglage, une colonne par sens (**Montée** et **Descente**, **Ouverture**
et **Fermeture**, ou **Repli** et **Déploiement** selon le type). Les champs se modifient
directement, en secondes.

| Ligne | Pour quels types | Valeurs |
|---|---|---|
| **Course** | tous ceux qui ont une course | de 0,5 à 180 s |
| **Tassement** | Volet | le [tassement des lames](calibration.md#slat-packing). Vide, il n'a aucun effet ; rempli dans les deux sens, il donne aussi le bouton [Ajours](calibration.md#slots) |
| **Vitesse variable** | Volet, Store enrouleur, Store banne, Store vénitien | le [passage à mi-course](calibration.md#variable-speed). Vide, la vitesse est supposée constante |

Vider les champs **Tassement** ou **Vitesse variable** puis enregistrer retire le réglage.
Un équipement jamais mesuré a des champs vides.

Changer le type garde les temps de course, sauf depuis ou vers un interrupteur. Le tassement
n'est gardé que pour un **Volet**, la mi-course que pour les types qui proposent la vitesse
variable. L'[orientation des lames](#slat-tilt) revient `Au temps`, à 7 s : elle est à régler à nouveau.

`Mesurer à nouveau`, ou `Mesurer les temps de course` tant qu'aucun temps n'est réglé, ouvre la
[fenêtre Temps de course](calibration.md#window), avec un onglet par réglage.

Changer un temps à la main compte comme l'étape faite : sa ligne passe cochée aussitôt.

### Orientation des lames { #slat-tilt }

Pour un store vénitien qui oriente ses lames. **Inclinaison des lames** choisit la méthode, `Au temps`
ou `Par pas`. Ce choix n'apparaît que pour un équipement en 80 bits, protocole `RTS`, à moteur unique
(intégré) ; les autres sont toujours au temps.

| Réglage | Méthode | Valeurs |
|---|---|---|
| **Ouverture des lames**, **Fermeture des lames** | `Au temps` | de 0,5 à 180 s |
| **Délai avant pivotement** | `Au temps`, moteur unique (intégré) | de 0 à 5 s, 0 par défaut : voir [Délai avant pivotement](calibration.md#tilt-delay) |
| **Pour fermer les lames** | `Par pas` | le nombre de pas entre des lames à plat et des lames fermées |
| **Pour les rouvrir** | `Par pas` | le nombre de pas dans l'autre sens, avec une décimale si besoin : voir [Affiner le rapport](calibration.md#tilt-steps-ratio) |
| **Sans effet après une descente** | `Par pas` | les premiers pas vers le haut qui ne font pas encore pivoter les lames, 0 s'il n'y en a pas |
| **Durée d'un pas** | `Par pas` | de 0,01 à 1 s, 0,1 par défaut. ESPSomfy-RTS s'en sert pour savoir quand le moteur a fini. Si une inclinaison demandée juste après une autre l'interrompt, augmentez-la |

Les pas sans effet compris, un sens ne peut pas dépasser 127 pas.

`Mesurer à nouveau`, ou `Compter à nouveau` par pas, ouvre l'étape
[Orientation des lames](calibration.md#slat-tilt). Si vous passez à `Par pas` sans avoir les nombres,
laissez les champs vides et utilisez ce bouton : il lance l'essai, puis le comptage.

### Contact { #contact }

Pour un interrupteur seulement :

| Réglage | Effet |
|---|---|
| **Comportement du contact après la commande** | `Bistable` : le contact reste dans l'état ; `Impulsion` : il se ferme brièvement puis se rouvre |
| **Durée de fermeture du contact, en millisecondes** | en impulsion seulement, de 50 à 10 000 ms |
| **Mots employés pour annoncer l'état** | `Marche`, `Allumé`, `Ouvert` ou `Actif`, avec leur contraire |

### Comportement { #behavior }

| Réglage | Effet |
|---|---|
| **Commandes inversées** | `Oui` / `Non` : *Inverse la direction des commandes*. La ligne **Sens de rotation** de la mise en service règle la même chose |
| **Position inversée** | `Oui` / `Non` : *Inverser la position (% d'ouverture)*. Par défaut, 100 % veut dire fermé. Pour un interrupteur : **État inversé** |
| **Capteur solaire** | `Oui` / `Non` : *Active le capteur solaire du moteur*. Pas pour les portes de garage, les portails et les interrupteurs |
| **Répétitions de trame** | de *1 fois* à *20 fois* : combien de fois la trame de chaque commande est réémise d'affilée, comme une touche tenue plus longtemps. À augmenter si l'équipement, éloigné ou lent à réagir, ne répond pas toujours ; à laisser à *1 fois* sur un store vénitien (voir ci-dessous) |
| **Retour lumineux** | `Oui` / `Non` : *Fait clignoter la LED de statut à chaque commande envoyée à cet équipement.* Présent seulement si une LED de statut est configurée sur l'appareil |
| **Taille du pas** | de 1 à 1 000 (100 par défaut) : la part de course qu'ESPSomfy-RTS compte pour un pas, quand l'équipement reçoit une commande par pas. Équipements en 80 bits seulement, hors garage, portail à une touche et relais. Absent quand les lames s'orientent [par pas](#slat-tilt), où **Durée d'un pas** le remplace |

!!! warning "Répétitions et lames orientables"

    Une répétition n'envoie pas une seconde commande : elle prolonge la même, et le moteur
    l'entend comme une touche maintenue. Sur un moteur qui oriente les lames à l'appui long,
    l'équipement ne bouge alors que de quelques centimètres, alors que la position affichée
    indique une course complète. Gardez *1 fois*.

    Chaque répétition retarde aussi d'autant la commande suivante : l'appareil n'écoute pas
    pendant qu'il émet.

### Position "My" { #my }

Pour les types qui ont une position favorite. La tuile montre la **Position** enregistrée et, pour un
store à lames, l'**Inclinaison**, ou *Non définie*.

| Élément | Effet |
|---|---|
| **Position favorite simulée** | `Oui` / `Non` : *Simule la position favorite*. ESPSomfy-RTS amène lui-même l'équipement à la position quand on demande **My**, pour un moteur qui n'en a pas |
| `Régler la position favorite` | ouvre la question **My** de la mise en service, seule : voir [La position favorite](options.md#favorite-position) |

### Communication { #communication }

| Réglage | Contenu |
|---|---|
| **Protocole** | `RTS`, `RTW`, `RTV`, `IO-Relay` ou `IO_Remote` |
| **Bit** | `56-BIT` ou `80-BIT` ; absent pour un relais |
| **ID Équipement** | l'adresse radio de l'équipement, de 1 à 16777215, unique parmi les équipements et les groupes |
| **Monter**, **My**, **Descendre** | pour un relais (`IO-Relay` ou `IO_Remote`) : les broches de l'appareil qui le commandent. **My** pour `IO_Remote` seulement, hors types à une touche. Un relais n'a pas de radio : sa mise en service n'a pas d'étape **Appairage** |
| **Déclenchement niveau bas** | `Oui` / `Non`, pour un relais : la broche est active à l'état bas |

`IO-Relay` et `IO_Remote` n'ont rien à voir avec le protocole Somfy io-homecontrol : ce sont deux
façons de piloter un moteur par des relais câblés sur l'appareil. Voir
[Contrôle des moteurs avec GPIO](../../hardware/gpio-motor-control.md).

!!! warning "Ne changez pas l'ID d'un équipement appairé"

    Le moteur ne connaît que l'ancienne adresse : il ignorera l'équipement jusqu'à un nouvel
    [appairage](pairing.md).

### Télécommande virtuelle { #virtual-remote }

La tuile montre la télécommande choisie, en vignette avec son nom : *Son allure et ses touches dans
la télécommande virtuelle.* `Changer` ouvre la fenêtre **Choisir la télécommande** : voir
[Choisir la télécommande](../../dashboard/virtual-remote.md#choose). Le choix ne
change que le dessin, pas les trames envoyées.

### Zone sensible { #sensitive-area }

| Élément | Effet |
|---|---|
| **Code Tournant** | *Dernier code envoyé : n.* *Chaque commande l'augmente ; les moteurs ignorent un code plus ancien que le dernier reçu. À n'utiliser que pour reprendre le code d'un autre appareil.* Saisir une valeur de 0 à 65535 active `Définir…` |
| `Définir…` | demande **Définir le code tournant de l'équipement ?** — *Le code passera de ancien à nouveau. S'il est plus bas que celui connu du moteur, il ignorera l'équipement jusqu'à ce que le compteur le dépasse ou jusqu'à un nouvel appairage.* —, puis l'applique avec `Appliquer`, hors de la barre d'enregistrement |
| `Supprimer l'équipement…` | *Un équipement membre d'un groupe doit d'abord en être retiré. Ses plannings sont supprimés avec lui.* Voir [Supprimer un équipement](index.md#delete) |

## Plannings { #schedules }

![Fiche d'un équipement, onglet Plannings](v3/img/equipements-fiche-schedules){ .on-glb }

L'onglet reprend les tuiles de la page [Plannings](../schedules/index.md), limitées aux programmations
qui visent cet équipement. La tuile `Ajouter une programmation` vient en tête, avec le nombre
d'horaires encore disponibles sur l'appareil (*18 horaire(s) restant(s)*) ; elle est grisée quand
il n'en reste aucun.

Un clic ouvre la fenêtre de programmation, avec cet équipement comme cible imposée. La fiche reste
ouverte derrière, avec ses modifications en cours (voir [Plannings](../schedules/index.md#elsewhere)).

!!! note "Une fiche vierge"

    L'adresse de la fiche d'un nouvel équipement reste joignable directement : la fiche s'ouvre
    alors sous le titre **Créer un équipement** (*Enregistrer les paramètres de base pour créer
    votre équipement*), sur une seule page : **Identité** et **Communication**, sans commandes ni
    onglets. Le chemin normal reste l'[assistant](create.md).

## Pages liées { #related }

* [Équipements](index.md)
* [Créer un équipement](create.md)
* [Appairage et sens de rotation](pairing.md)
* [Temps de course et lames](calibration.md)
* [Options et position favorite](options.md)
* [Télécommande virtuelle](../../dashboard/virtual-remote.md)
* [Pièces](../rooms.md)
* [Plannings](../schedules/index.md)
