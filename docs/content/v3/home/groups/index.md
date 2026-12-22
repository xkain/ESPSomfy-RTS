# Groupes

Un groupe commande plusieurs équipements d'un seul geste. Il a **sa propre adresse radio**, que
chacun de ses moteurs apprend en plus de la sienne : c'est l'appairage au groupe. **14 groupes** au
plus ; un groupe peut réunir tous vos équipements.

## Ce qu'est un groupe { #principle }

Un groupe a **sa propre adresse radio**, comme une télécommande de plus. Chaque moteur du groupe
apprend cette adresse **en plus** de la sienne et de celles de ses télécommandes : c'est
l'appairage au groupe, qui se fait équipement par équipement avec le bouton Prog (voir
[Créer un groupe](create.md)).

Une commande du groupe part alors en **une seule trame**, avec l'adresse du groupe, et tous les
moteurs qui la connaissent la reçoivent en même temps.

| Commande | Ce que l'appareil envoie |
|---|---|
| `Ouvrir`, **My**, `Fermer` (fiche, tableau de bord, télécommande virtuelle) | une seule trame, avec l'adresse du groupe ; l'appareil met ensuite à jour l'état de chaque membre |
| Une position en pourcentage (planning, Home Assistant) | une commande **par membre**, chacun avec sa propre adresse : chaque équipement part de sa position et rejoint la cible pour son compte |

Un équipement câblé sur l'appareil (`IO-Relay`, `IO_Remote`) n'entend pas la trame du groupe et
n'apprend aucune adresse : il rejoint le groupe sans appairage. À chaque commande du groupe,
l'appareil le pilote directement : il actionne ses relais, ou appuie sur les touches de la
télécommande câblée.

Le réglage **Commandes inversées** du groupe vaut pour **tout le groupe** : il échange Haut et Bas
dans la trame du groupe. Il n'existe pas de réglage d'inversion par membre, sauf pour une
télécommande câblée (`IO_Remote`) : l'appareil appuie sur ses touches selon son propre réglage
**Commandes inversées**.

Un même équipement peut appartenir à plusieurs groupes. Un équipement qui appartient à un groupe
ne peut pas être supprimé : retirez-le d'abord du groupe.

!!! note "Des adresses toujours uniques"

    Chaque équipement et chaque groupe doit avoir son propre ID : sinon les deux répondent à la
    même commande. L'interface refuse un ID déjà pris, en nommant l'équipement ou le groupe qui
    le porte.

## La liste { #list }

![Liste des groupes](v3/img/groupes-liste){ .on-glb }

L'entrée **Groupes** de la barre latérale ouvre la page [Habitation](../index.md) filtrée sur les
groupes : une liste à plat, de A à Z. Chaque ligne montre le nom du groupe, sa pièce (ou **Toute
la maison** s'il n'en a pas), puis *Commande :* et ses membres en pastilles, six au plus, suivis de
*+n* s'il en a davantage.

| Clic sur | Effet |
|---|---|
| la ligne, ou *+n* | ouvre la fiche du groupe : voir [Modifier un groupe](edit.md) |
| la pastille d'un membre | revient à l'arbre par pièce, déplie la pièce de cet équipement et le montre |
| `Choisir des équipements`, sur un groupe qui *Ne commande encore rien* | ouvre la fiche du groupe sur l'onglet [Équipements](edit.md#devices) |

La recherche et les filtres de la page Habitation restent disponibles ; `Tout` revient à l'arbre
par pièce, où chaque groupe se range dans sa pièce. Voir [Les filtres](../index.md#filters).

## Ajouter un groupe { #add }

Le bloc `Ajouter Groupe`, en tête de la liste, ouvre l'assistant de création. Il s'ouvre aussi par
la ligne `Ajouter ici` d'une pièce, qui la choisit d'avance, et depuis le tableau de bord. Voir
[Créer un groupe](create.md).

## Supprimer un groupe { #delete }

Par `Supprimer le groupe…`, dans la tuile **Zone sensible** de sa fiche. Pour en supprimer
plusieurs à la fois, le bloc `Supprimer` de la liste des groupes : voir
[Supprimer plusieurs éléments](../index.md#delete).

| Cas | Ce qui se passe |
|---|---|
| Le groupe a encore des membres | refus : *Vous ne pouvez pas supprimer ce groupe tant que tous les équipements n'en ont pas été retirés.* |
| Le groupe est vide | confirmation **Supprimer « Cuisine » ?** — *Cette action est définitive.* —, avec en plus *2 horaire(s) qui le visent seront aussi supprimés.* s'il est la cible de plannings ; le bouton `Supprimer le groupe` le supprime et ramène à la liste |

Retirer les membres passe par une vraie commande radio à chaque moteur, pour qu'il oublie
l'adresse du groupe (voir [Retirer un équipement](edit.md#remove)). Supprimer le
groupe ne supprime pas ses équipements.

## Pages liées { #related }

* [Habitation](../index.md)
* [Créer un groupe](create.md)
* [Modifier un groupe](edit.md)
* [Équipements](../devices/index.md)
* [Pièces](../rooms.md)
* [Plannings](../schedules/index.md)
* [Tableau de bord](../../dashboard/index.md) : la colonne **Groupes** et la carte de chaque
  groupe
* [Entités Home Assistant](../../../home-assistant/entities.md) : un groupe y devient un appareil
  avec son entité `cover`
