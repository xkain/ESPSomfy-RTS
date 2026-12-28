# Équipements

Un équipement est ce que pilote l'appareil : un store, un rideau, une porte de garage, un portail,
un interrupteur. Chacun a **sa propre adresse radio**, qu'il faut apprendre à son moteur : c'est
l'[appairage](pairing.md). **30 équipements** au plus.

## La liste { #list }

![Liste des équipements](v3/img/equipements-liste){ .on-glb }

L'entrée **Équipements** de la barre latérale ouvre la page [Habitation](../index.md) filtrée sur
les équipements : une liste à plat, de A à Z. Chaque ligne montre l'icône du type, le nom et la
pièce, ou *Pas encore rangé*. Un équipement dont la mise en service n'est pas finie porte
*Mise en service à finir* et un point orange.

La recherche et les filtres de la page Habitation restent disponibles : `Mise en service à finir`
ne garde que les équipements à finir, `Tout` revient à l'arbre par pièce. Voir
[Les filtres](../index.md#filters).

Un clic sur une ligne ouvre la fiche de l'équipement : voir
[Modifier un équipement](edit.md).

## Ajouter un équipement { #add }

Le bloc `Ajouter équipement`, en tête de la liste, ouvre l'assistant de création. Il s'ouvre aussi
par la ligne `Ajouter ici` d'une pièce, qui la choisit d'avance, et depuis le tableau de bord ou la
page d'accueil. Voir [Créer un équipement](create.md).

## Supprimer un équipement { #delete }

Par `Supprimer l'équipement…`, dans l'onglet [Réglages](edit.md#sensitive-area) de sa
fiche. Pour en supprimer plusieurs à la fois, le bloc `Supprimer` de la liste : voir
[Supprimer plusieurs éléments](../index.md#delete).

| Cas | Ce qui se passe |
|---|---|
| L'équipement est appairé à un groupe | refus : *Impossible de supprimer cet équipement car il appartient à un groupe.* Retirez-le d'abord du [groupe](../groups/edit.md#remove) |
| Sinon | **Supprimer « Store enrouleur » ?** — *Cette action est définitive.* —, avec *2 horaire(s) qui le visent seront aussi supprimés.* s'il est la cible de plannings, *Il sera retiré de 1 scène(s).* s'il fait partie de [scènes](../scenes/index.md), *Il sera retiré de 2 groupe(s) libre(s).* s'il est dans des [groupes libres](../groups/index.md#free), et le rappel *S'il est appairé à un moteur, désappairez-le d'abord : sinon son adresse reste dans la mémoire du moteur.* `Supprimer l'équipement` le supprime |

!!! tip "Désappairer avant de supprimer"

    Supprimer l'équipement n'efface pas l'adresse d'ESPSomfy-RTS de la mémoire du moteur. Pour
    libérer cette place, désappairez-le d'abord : voir [Désappairer](pairing.md#unpair).

## Pages liées { #related }

* [Habitation](../index.md)
* [Créer un équipement](create.md)
* [Modifier un équipement](edit.md)
* [Appairage et sens de rotation](pairing.md)
* [Temps de course et lames](calibration.md)
* [Options et position favorite](options.md)
* [Télécommande virtuelle](../../dashboard/virtual-remote.md)
* [Groupes](../groups/index.md)
* [Pièces](../rooms.md)
* [Plannings](../schedules/index.md)
