# Scènes

Une scène met plusieurs équipements **chacun à la position que vous voulez, en une seule
commande**. Par exemple, une scène *Cinéma* ferme le séjour, baisse le store de la baie à 20 % et
laisse la cuisine ouverte à moitié. Une scène *Canicule* ferme les fenêtres au sud et entrouvre
celles au nord. Une fois la scène réglée, un seul appui suffit.

Vous pouvez la lancer à la main, depuis le
[tableau de bord](../../dashboard/index.md#scenes) ou sa fiche. Elle peut aussi partir toute
seule, à l'heure ou au soleil, par un [planning](../schedules/index.md), ou depuis votre système
domotique.

Une scène ne commande que les équipements que vous y mettez, les autres ne bougent pas. Cette page
décrit ce que fait une scène et la liste des scènes. La création et la modification ont chacune
leur page : [Créer une scène](create.md), [Modifier une scène](edit.md).

## Ce que fait une scène { #principle }

Une scène est une liste d'équipements, chacun avec sa consigne. La lancer met ces commandes dans
la file d'émission de l'appareil, **l'une après l'autre**, dans l'ordre de la liste, avec le
**délai entre commandes** réglé dans [Radio](../../controller/radio/index.md). Les équipements absents
de la liste ne bougent pas.

| Consigne | Commande envoyée |
|---|---|
| **Position** | l'équipement rejoint le pourcentage réglé, et l'inclinaison réglée s'il a des lames |
| **Ajours** | l'équipement descend, le bas posé et les petits trous entre les lames ouverts : pour un volet qui gère les [ajours](../devices/calibration.md#slots) |
| **My** | la commande **My** : le moteur rejoint la position favorite mémorisée dans le moteur. Si l'équipement est déjà en mouvement, l'appareil l'amène à la position favorite qu'il connaît ; s'il n'en connaît pas, l'équipement s'arrête |
| **Inclinaison** seule | pour un équipement de type d'inclinaison **Inclinaison seule** : les lames rejoignent l'inclinaison réglée |

| Point | Comportement |
|---|---|
| **Pendant la scène** | un arrêt envoyé à l'un de ses équipements le stoppe, et la scène ne lui envoie plus rien ; la suite continue pour les autres |
| **Équipement supprimé** | il est retiré des scènes qui le contenaient ; la scène reste |
| **Pièce supprimée** | une scène rangée dans cette pièce passe dans **Toute la maison** |
| **Retour du moteur** | aucun : comme toute commande RTS, la scène part sans accusé de réception. Les positions affichées sont celles que l'appareil calcule |

Une scène ne contient que des équipements, pas de groupe : pour qu'un groupe en fasse partie,
ajoutez ses équipements un à un, chacun avec sa position.

Avec la découverte MQTT active, chaque scène apparaît dans Home Assistant comme une scène, à lancer
depuis un tableau de bord ou une automatisation : voir
[Topics MQTT](../../home-automation/mqtt/topics.md#scenes).

**14 scènes** au plus.

## La liste { #list }

On arrive sur la page **Scènes** par l'entrée **Scènes** de la barre latérale, qui rappelle leur
nombre (*5 scène(s)*), ou par le crayon de la tuile **Scènes** du panneau
[Créer et gérer](../../dashboard/index.md#create-manage) du tableau de bord.

![Page Scènes](v3/img/scenes-page){ .on-glb }

### Le bandeau { #banner }

Le bandeau est à gauche sur ordinateur, en haut de la page sur tablette et téléphone (sous
1000 px).

| Élément | Contenu |
|---|---|
| **Icône** | l'icône des scènes |
| **Titre** | **Scènes** |
| **Description** | *Une scène place plusieurs équipements, chacun à sa propre position, d'une seule commande.* |
| **Jauge** | les scènes créées et les places libres, par exemple *5 sur 14* et *9 places libres*, avec une barre de remplissage |

Sur tablette, la description est masquée. Sur téléphone (sous 768 px), la jauge se réduit à
*5 sur 14*, et les outils passent derrière le bouton ⋮ (`Rechercher et trier`) du bandeau.

### Rechercher et trier { #tools }

| Outil | Effet |
|---|---|
| **Recherche** (*Rechercher une scène, un équipement…*) | garde les scènes dont le nom, la pièce ou le nom d'un équipement contient le texte tapé |
| **Trier** `A → Z` | une seule liste, dans l'ordre alphabétique |
| **Trier** `Par pièce` | un intertitre par pièce (icône, nom, nombre de scènes), les pièces dans l'ordre alphabétique, **Toute la maison** en dernier |

### Liste vide { #empty }

Sans aucune scène, la page affiche **Aucune scène pour l'instant** — *Créez « Matin », « Cinéma »
ou « Nuit » : chaque équipement de la scène va à la position que vous lui donnez, d'un seul
geste.* — et la seule tuile d'ajout.

### Les tuiles { #tiles }

En tête de liste, `Nouvelle scène` (*Plusieurs équipements, chacun à sa position*) : voir
[Ajouter une scène](#add).

Une tuile par scène :

| Zone | Contenu |
|---|---|
| **Icône** et **menu ⋮** (**Options**) | l'icône des scènes ; le menu propose `Dupliquer` et `Supprimer` |
| **Nom** | le nom de la scène, puis sa pièce (ou **Toute la maison**) et *3 équipement(s)* |
| **Équipements** | les trois premiers, chacun avec l'icône de son type, son nom et sa consigne (*Fermé*, *40 %*, *Ajours ouverts*, *My*, ou l'inclinaison, *30 %* précédé de l'icône des lames) ; au-delà, *9 autre(s)* |
| `Appliquer` | lance la scène, sans confirmation. Grisé tant que la scène n'a aucun équipement |

Un clic ailleurs sur la tuile ouvre la [fiche de la scène](edit.md).

`Dupliquer` crée une copie, nommée d'après l'original suivi de *2* (*Sieste 2*), avec les mêmes
équipements et réglages, et ouvre sa fiche. Il est refusé quand les 14 scènes sont créées :
*Limite maximale de scènes atteinte. Supprimez-en une avant d'en créer une nouvelle.*

### Le lancement { #start }

Pendant l'envoi, le bouton qui a lancé la scène se remplit au fil des commandes et affiche
*Envoi 2/3*, puis *Envoyée* une seconde et demie, avant de reprendre son libellé. Tous les
boutons de cette scène suivent la progression, sur cette page, sur sa fiche et au tableau de
bord, quel que soit l'endroit d'où elle est partie, plannings et domotique compris.

*Envoyée* veut dire que toutes les commandes sont parties, pas que les équipements sont arrivés.

## Ajouter une scène { #add }

La tuile `Nouvelle scène`, ou la tuile **Scènes** du panneau
[Créer et gérer](../../dashboard/index.md#create-manage), ouvre la fiche d'une scène vide :
voir [Créer une scène](create.md). Une fois les 14 scènes créées, la tuile est grisée.

## Supprimer une scène { #delete }

`Supprimer`, dans le menu ⋮ d'une tuile, demande **Supprimer « Sieste » ?** — *Cette action est
définitive.* —, en ajoutant *1 horaire(s) qui le visent seront aussi supprimés.* si des plannings
lancent la scène. Le bouton `Supprimer` supprime la scène et ces horaires ; les équipements ne
sont pas touchés.

## Pages liées { #related }

* [Créer une scène](create.md)
* [Modifier une scène](edit.md)
* [Tableau de bord](../../dashboard/index.md#scenes)
* [Plannings](../schedules/index.md)
* [Équipements](../devices/index.md)
* [Topics MQTT](../../home-automation/mqtt/topics.md#scenes)
