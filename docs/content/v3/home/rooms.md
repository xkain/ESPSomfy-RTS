# Pièces

Les pièces rangent vos équipements et vos groupes, sur la page [Habitation](index.md) comme sur le
[tableau de bord](../dashboard/index.md). Une pièce n'a qu'un nom : ce qu'elle contient,
c'est la pièce choisie sur chaque équipement et chaque groupe. Un élément n'est que dans une pièce
à la fois.

Ranger par pièce permet aussi des noms courts : dans la pièce **Cuisine**, un équipement peut
s'appeler simplement *Évier*, les noms étant limités à 20 caractères. Les pièces sont facultatives.

**30 pièces** au plus. À la limite, le bloc `Ajouter Pièce` est grisé et le bandeau de la page
Habitation affiche *Pièces · complet*.

## Sans pièce { #no-room }

Ce qui n'est rangé dans aucune pièce n'en a pas moins sa place :

| Élément | Où il apparaît sur la page Habitation |
|---|---|
| Un groupe sans pièce | **Toute la maison**, en tête : souvent une commande de toute la maison |
| Un équipement sans pièce | **Pas encore rangés**, en fin |

Dans les fiches, la fenêtre d'une pièce et la confirmation de suppression, cette absence de pièce
s'appelle **Sans pièce**.

## La fenêtre d'une pièce { #window }

![Fenêtre Ajouter une pièce, deux éléments cochés](v3/img/pieces-fen-ajouter){ .on-glb }

La même fenêtre sert à créer et à modifier : **Ajouter une pièce** (*Un nom suffit. Vous pouvez y
ranger tout de suite des équipements et des groupes.*) ou **Modifier la pièce**. Elle s'ouvre, sur
la page Habitation, par :

* le bloc `Ajouter Pièce`, en tête de la liste, ou le lien `ou créer d’abord vos pièces` quand
  la page est encore vide ;
* le crayon d'une pièce, `Ranger des éléments ici` dans son menu ⋮, `Ranger des éléments
  existants ici` dans sa ligne `Ajouter ici`, ou un clic sur la pièce dans la liste filtrée sur les
  pièces (filtre **Pièces**, ou entrée **Pièces** de la barre latérale).

Sur le [tableau de bord](../dashboard/index.md#create-manage), la tuile **Pièces** du panneau
**Créer et gérer** l'ouvre aussi.

| Élément | Contenu |
|---|---|
| **Nom** | de 1 à 20 caractères (*Entrer un nom de pièce*). À la création, huit suggestions le remplissent d'un clic : Salon, Cuisine, Chambre, Bureau, Terrasse, Garage, Extérieur, Jardin |
| **Dans cette pièce** | tous vos équipements et groupes, à cocher : *Cochez pour ranger ici. Un élément n'est que dans une pièce à la fois.* Sous chaque nom, son type et ce qui va se passer : *Ici*, *Viendra ici*, *Quittera Séjour*, *Dans Cuisine*, *Sortira de la pièce* |
| **Côté de la fenêtre** | à la création, le nombre de pièces sur 30 ; en modification, le contenu (*4 équipement(s) · 1 groupe(s)*), qui suit les cases cochées |

Le pied de la fenêtre résume l'effet avant d'enregistrer : *Donnez-lui un nom pour continuer.*,
*2 élément(s) y seront rangés*, *Vous pourrez y ranger des équipements plus tard.*, *1
modification(s) à enregistrer* ou *Aucune modification*. Le bouton principal reste grisé tant qu'il
n'y a pas de nom, ou rien à enregistrer.

| Bouton | Effet |
|---|---|
| `Créer` | crée la pièce, puis y range les éléments cochés |
| `Enregistrer` | enregistre le nom et les éléments déplacés ; un élément décoché quitte la pièce |
| `Supprimer` | en modification : supprime la pièce, après confirmation |
| `Annuler` (à la création) ou la croix | ferme ; s'il y a des modifications, l'interface demande confirmation |

L'ordre des pièces, et le passage d'un élément d'une pièce à l'autre par glisser-déposer, se règlent
dans la fenêtre [Réorganiser](index.md#reorder).

### Créer une pièce depuis une fiche { #from-a-page }

Le bouton `Ajouter Pièce`, sous le choix de la pièce dans la fiche d'un
[équipement](devices/edit.md) ou d'un [groupe](groups/edit.md), et
dans les assistants, ouvre la même fenêtre, réduite au nom : *« … » rejoindra cette pièce dès sa
création. Sa fiche reste ouverte derrière, avec ses modifications en cours.* `Créer et choisir`
crée la pièce et la sélectionne.

## Supprimer une pièce { #delete }

Par `Supprimer la pièce`, dans le menu ⋮ de la pièce sur la page Habitation, ou par le bouton
`Supprimer` de sa fenêtre. La confirmation le rappelle : *Les équipements et groupes qu'elle
contient se retrouvent sans pièce.* Rien d'autre n'est supprimé. Une [scène](scenes/index.md) rangée dans
cette pièce passe dans **Toute la maison**.

Pour supprimer plusieurs pièces à la fois, le bloc `Supprimer` de la liste des pièces : voir
[Supprimer plusieurs éléments](index.md#delete).

## Pages liées { #related }

* [Habitation](index.md)
* [Tableau de bord](../dashboard/index.md)
* [Entités Home Assistant](../../home-assistant/entities.md) : la pièce devient la zone proposée dans
  Home Assistant
