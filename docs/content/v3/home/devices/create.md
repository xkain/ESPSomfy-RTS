# Créer un équipement

L'assistant **Ajouter un équipement** crée l'équipement, puis le met en service : appairage, sens,
temps de course, position favorite. Il pose des questions simples, une étape à la fois, et
**enregistre chaque étape dès qu'elle est finie** : quitter en route ne fait rien perdre.

Il s'ouvre, sur la page [Habitation](../index.md), par le bloc `Ajouter équipement` en tête de la
liste ou par la ligne `Ajouter ici` d'une pièce, qu'il choisit alors d'avance. Il s'ouvre aussi par
la tuile **Équipements** du panneau [Créer et gérer](../../dashboard/index.md#create-manage) du
tableau de bord, ou depuis la [page d'accueil](../../start-page.md).

![Assistant Ajouter un équipement, page de création](v3/img/equipements-assistant-creer){ .on-glb }

## La fenêtre { #window }

| Zone | Contenu |
|---|---|
| **Colonne** | à gauche sur ordinateur, en bandeau sur tablette et téléphone : le titre **Ajouter un équipement**, le nom et le type de l'équipement, puis les étapes : **Créer l'équipement**, et sous **Mettre en service**, celles que son type demande |
| **Menu ⋮** de la colonne | `Mode guidé` (*Étape par étape*) ou `Mode expert` (*Les commandes seules, sans étapes*), à la création et à l'appairage. Voir [Mode expert](#expert-mode) |
| **Pied** | `Retour`, une indication de ce qui manque, `Passer cette étape`, `Annuler` (puis `Finir plus tard` une fois l'équipement créé) et le bouton principal |

La liste des étapes suit le type dès qu'il est choisi : un store vénitien à moteur unique y fait
paraître les étapes des lames avant même la création. Une étape faite ou passée se rouvre d'un clic
dans la colonne. Sur téléphone, la colonne ne montre que l'étape précédente, la courante et la
suivante, avec une barre pour l'ensemble et *Étape 2 sur 6 · Appairage*.

## Décrire l'équipement { #describe }

La première page, **Décrivez l'équipement**, tient en trois sections. Les deux dernières restent
grisées tant que le type n'est pas complet : le nom proposé et la suite en dépendent.

### 1. Quel type d'équipement ? { #type }

Une grille de familles, chacune dessinée comme sur le tableau de bord, puis, pour certaines, une
ou plusieurs questions :

| Famille | Ce que l'assistant demande |
|---|---|
| **Volet**, **Store enrouleur**, **Store banne** | rien de plus |
| **Store vénitien** | **Comment ses lames s'orientent-elles ?** Voir ci-dessous |
| **Rideau** | **De quel côté s'ouvre-t-il ?** `Vers la gauche`, `Par le centre`, `Vers la droite` |
| **Porte de garage** | **Combien de touches sur sa télécommande ?** `3 touches (monter, stop, descendre)` ou `1 seule touche` |
| **Portail** | **Comment s'ouvre-t-il ?** `Un vantail, à gauche`, `Deux vantaux`, `Un vantail, à droite`, puis le nombre de touches |
| **Interrupteur** | **Combien de touches ?** `2 touches (marche / arrêt)` ou `1 touche (bascule)` ; **Que commande-t-il ?** `Une lumière`, `Un appareil`, `Un ouvrant`, `Autre chose`, qui choisit les mots de l'état (*Son état s'affichera « Allumé » ou « Éteint ».*) ; **Comment le contact réagit-il ?** |

**Pour un store vénitien**, il n'y a pas de réponse par défaut : un mauvais type d'orientation
fausserait toute la mesure.

| Réponse | Signification |
|---|---|
| `Moteur unique (intégré)` | le même moteur oriente les lames puis déplace l'équipement, ou l'inverse ; l'assistant demandera dans quel ordre |
| `Moteur d'orientation séparé` | un second moteur oriente les lames ; course et orientation sont mesurées séparément |
| `Mode Euro` | course et orientation gérées ensemble par le même moteur, sans ordre à détecter |
| `Orientation seule` | pas de course : seule l'orientation des lames est mesurée |
| `Course uniquement` | l'équipement n'oriente pas ses lames |

**Pour un interrupteur**, le contact peut rester dans l'état (`Il reste dans l'état` : *Le contact
reste fermé jusqu'à la commande suivante (bistable).*) ou donner une impulsion (`Il donne une
impulsion` : *Le contact se ferme brièvement puis se rouvre, comme un bouton poussoir.*), avec une
**Durée de l'impulsion (ms)**, 200 par défaut. Voir
[Contrôle des moteurs avec GPIO](../../hardware/gpio-motor-control.md) pour le câblage.

#### Les types d'équipements { #types }

Le type décide du dessin, des commandes proposées et des réglages de la fiche. Chaque type est
dessiné comme sur le tableau de bord, ici à mi-course. Ci-dessus, il se choisit par
familles ; il se change ensuite dans l'onglet [Général](edit.md#general) de la fiche.

| Dessin | Type | Ce qu'il représente | Commandes du bandeau |
| :---: | :--- | :--- | :--- |
| ![Volet](v3/img/equipements-type-volet){ .on-glb width="120" } | **Volet** | tablier à lames qui s'enroule dans un coffre | Ouvrir, My, Fermer |
| ![Store enrouleur](v3/img/equipements-type-store-enrouleur){ .on-glb width="120" } | **Store enrouleur** | toile qui s'enroule sur un tube | Ouvrir, My, Fermer |
| ![Store vénitien](v3/img/equipements-type-store-venitien){ .on-glb width="120" } | **Store vénitien** | lames orientables ; seul type à inclinaison | Ouvrir, My, Fermer, et **Orientation des lames** sauf en *Inclinaison seule* |
| ![Store banne](v3/img/equipements-type-store-banne){ .on-glb width="120" } | **Store banne** | toile qui se déploie au-dessus d'une terrasse | Ouvrir, My, Fermer |
| ![Rideau](v3/img/equipements-type-rideau){ .on-glb width="120" } | **Rideau (gauche)**, **(centre)**, **(droit)** | rideau sur tringle, selon le côté d'ouverture | Ouvrir, My, Fermer |
| ![Garage](v3/img/equipements-type-garage){ .on-glb width="120" } | **Garage (3 boutons)** | porte à commandes séparées ; **My** l'arrête | Ouvrir, My, Fermer |
| ![Garage](v3/img/equipements-type-garage){ .on-glb width="120" } | **Garage (1 bouton)** | porte à une seule touche, qui enchaîne les mouvements | Actionner |
| ![Portail](v3/img/equipements-type-portail){ .on-glb width="120" } | **Portail coulissant (gauche)**, **Portail battant**, **Portail coulissant (droit)** | portail à commandes séparées, selon son ouverture ; **My** l'arrête | Ouvrir, My, Fermer |
| ![Portail 1 bouton](v3/img/equipements-type-portail){ .on-glb width="120" } | **Portail coulissant 1 bouton (gauche)**, **Portail battant 1 bouton**, **Portail coulissant 1 bouton (droit)** | portail à une seule touche | Actionner |
| ![Interrupteur (2 boutons)](v3/img/equipements-type-interrupteur-2){ .on-glb width="120" } | **Interrupteur (2 boutons)** | contact sec : une commande de marche, une d'arrêt | Ouvrir, Fermer |
| ![Interrupteur (1 bouton)](v3/img/equipements-type-interrupteur-1){ .on-glb width="120" } | **Interrupteur (1 bouton)** | contact sec qui bascule à chaque commande | Actionner |

Un interrupteur est soit un récepteur radio, soit un relais câblé sur l'appareil : voir
[Contrôle des moteurs avec GPIO](../../hardware/gpio-motor-control.md).

!!! tip "Porte de garage ou portail à une touche"

    Même si votre télécommande n'a qu'une touche, essayez d'abord le type à 3 boutons : beaucoup
    de moteurs récents le comprennent, et l'état affiché est alors bien plus fiable.

### Copier un équipement existant { #copy }

Sous la grille, **Ou copier un équipement existant** : *Type, protocole, sens, temps de course et
options sont repris ; nom, pièce, ID, télécommandes et position My ne le sont pas.* Le choix d'un
équipement demande **Créer une copie de « Baie vitrée » ?** ; `Créer` crée la copie tout de suite, sous un
nom tiré du type (*Volet 3*), et ouvre sa fiche. L'appairage et la position favorite restent à
faire.

### 2. Avez-vous déjà une télécommande physique pour cet équipement ? { #remote }

![Télécommande reconnue, puis le nom et la pièce](v3/img/equipements-assistant-creer-2){ .on-glb }

*Appuyez sur une de ses touches : l'appareil reconnaît tout seul le protocole, et la télécommande
reste utilisable.*

| Choix ou résultat | Ce qui se passe |
|---|---|
| `Oui, écouter ma télécommande` | **En écoute…** pendant 30 secondes : *Appuyez brièvement sur n'importe quelle touche de la télécommande de cet équipement, près de l'appareil.* |
| **Télécommande reconnue** | *Le protocole a été réglé d'après elle.* Le protocole, la longueur de trame, l'adresse et le signal s'affichent |
| **Cette télécommande pilote déjà « Fenêtre rue »** | *Elle peut piloter plusieurs équipements à la fois. Le protocole a quand même été repris.* |
| **Aucune télécommande entendue** | *Vérifiez sa pile ou rapprochez-vous de l'appareil, puis réessayez.* `Réessayer`, ou continuer sans |
| `Non, je n'en ai pas` | *Les réglages par défaut conviennent à la plupart des moteurs Somfy RTS. Il faudra quand même une télécommande déjà appairée pour ouvrir la mémoire du moteur au moment de l'appairage.* |

Une fois la télécommande entendue, une case, cochée par défaut, propose de **l'associer à cet
équipement, pour que ses appuis mettent à jour la position affichée** : elle sera liée dès la
création (voir [Télécommandes liées](edit.md#remotes)).

Dessous, **À quoi ressemble-t-elle ?** — *Facultatif. La télécommande virtuelle de l'équipement
prendra son allure et ses touches.* — propose trois modèles qui conviennent au type, puis `Autres
modèles` (voir [Choisir la télécommande](../../dashboard/virtual-remote.md#choose)).
`Écouter une autre télécommande` recommence l'écoute.

**Options avancées** (*— protocole RTS, 56 bits, ID 123456*) : **Protocole** (`RTS`, `RTW`,
`RTV`), **Bit** et **ID Équipement**, marqués *détecté* quand une télécommande les a donnés. *Les
valeurs par défaut conviennent à la grande majorité des moteurs Somfy RTS. Ne changez l'ID que pour
reprendre celui d'un ancien appareil.*

### 3. Quel nom lui donner ? { #name }

Le **Nom** (20 caractères au plus) est *proposé d'après le type : changez-le librement. C'est le
nom affiché sur le tableau de bord et dans votre système domotique.* La **Pièce** se choisit dans la liste ;
`Ajouter Pièce` en crée une sans quitter l'assistant.

*« Créer l'équipement » l'enregistre tout de suite : il apparaît dans la liste, et la mise en
service commence ici même. Vous pourrez vous arrêter à tout moment.* `Créer l'équipement` reste
grisé tant qu'il manque le type, une réponse ou le nom, ou pendant l'écoute.

## La mise en service { #setup }

![Assistant, étape Appairage](v3/img/equipements-assistant-appairage){ .on-glb }

L'équipement est créé (*« Volet 12 » est créé. La suite s'enregistre au fur et à mesure.*). L'assistant
enchaîne les étapes que son type demande :

| Étape | Quand | Page |
|---|---|---|
| **Appairage** (**Appairage du moteur**, ou **du récepteur** pour un interrupteur) | sauf pour un relais (`IO-Relay`, `IO_Remote`), qui n'a pas de radio | [Appairage](pairing.md) |
| **Sens de rotation** (**Sens des lames** pour un store à orientation seule, **Test de commande** pour un type à une touche ou un interrupteur) | toujours | [Sens de rotation](pairing.md#direction) |
| **Temps de course** | équipement qui a une course | [Temps de course](calibration.md) |
| **Orientation des lames** | store vénitien qui oriente ses lames | [Orientation des lames](calibration.md#slat-tilt) |
| **Ordre lames / course** | store vénitien à moteur unique | [Ordre lames / course](calibration.md#slats-travel-order) |
| **Options** | toujours | [Options et position favorite](options.md) |

Dans la colonne, chaque étape affiche sa description (*Il reconnaît ESPSomfy-RTS*, *Pour une
position juste*…), puis ce qu'elle a réglé une fois faite, ou *passée*. `Continuer` passe à la
suivante une fois l'étape faite ; `Passer cette étape` la met de côté.

Chaque étape a sa page, qui la décrit telle qu'elle se présente ici comme quand on la rouvre seule
depuis la tuile [Mise en service](edit.md#setup) de la fiche.

### Reprendre plus tard { #resume }

`Finir plus tard` ferme l'assistant : tout ce qui est fait est déjà enregistré. Un équipement dont
la mise en service n'est pas finie se repère :

* sur la page [Habitation](../index.md), par *Mise en service à finir* et un point orange sur sa
  ligne, *n à finir* sur sa pièce, et le filtre `Mise en service à finir` ;
* sur le [tableau de bord](../../dashboard/index.md), dans l'onglet
  [Options](../../dashboard/control-window.md#options) de sa fenêtre de commande, à la
  ligne **Réglages** (*n étapes à finir*), qui rouvre l'assistant (titré **Mise en service**) sur
  les étapes restantes ;
* dans l'onglet [Réglages](edit.md#setup) de sa fiche, où
  `Reprendre avec l'assistant` relance l'assistant et où chaque étape se refait seule d'un clic.

## Mode expert { #expert-mode }

Le menu ⋮ de la colonne bascule entre `Mode guidé` et `Mode expert`. Le choix est retenu par le
navigateur et vaut aussi pour l'appairage depuis la fiche et pour les [groupes](../groups/create.md#expert-mode).

En mode expert, la page de création perd ses textes d'aide et ouvre les **Options avancées**.
`Créer l'équipement` ouvre directement la fiche, sur l'onglet **Réglages**, avec la fenêtre
d'appairage par-dessus : `Prog` et `Il a refait un va-et-vient` (*Le second va-et-vient est le seul
retour du moteur : ce bouton l'enregistre.*). Le sens et les options sont tenus pour faits ; les
autres étapes se règlent depuis la fiche.

## Pages liées { #related }

* [Équipements](index.md)
* [Modifier un équipement](edit.md)
* [Appairage et sens de rotation](pairing.md)
* [Temps de course et lames](calibration.md)
* [Options et position favorite](options.md)
* [Télécommandes liées](edit.md#remotes)
* [Pièces](../rooms.md)
