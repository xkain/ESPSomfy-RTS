# Groupes

Un groupe commande plusieurs équipements d'un seul geste. Il est **appairé**, et tous ses
équipements partent en même temps, ou **libre**, sans appairage, et ils partent l'un après l'autre.
**14 groupes** au plus ; un groupe peut réunir tous vos équipements.

## Groupe appairé ou groupe libre { #types }

| | Groupe appairé | Groupe libre |
|---|---|---|
| **Mise en place** | chaque équipement radio est à appairer une fois au groupe, sauf si le groupe [reprend une télécommande existante](create.md#existing-remote) | aucune : cocher les équipements suffit |
| **Départ** | tous ensemble, sur une seule commande radio | l'un après l'autre, environ une demi-seconde d'écart par équipement radio |
| **Changer les membres** | une procédure Prog par équipement radio | une liste à cocher, à tout moment |
| **Équipements acceptés** | tout équipement appairé ou câblé | les mêmes |
| **Repère à l'écran** | un maillon de chaîne | un maillon brisé ; aucun repère sur le tableau de bord |

Un groupe libre convient aux réunions qui changent souvent ou aux moteurs difficiles d'accès. Le
groupe appairé reste conseillé pour des équipements posés côte à côte, où le décalage se voit. Un
groupe libre peut devenir un groupe appairé : voir
[Appairer un groupe libre](edit.md#pair-free). L'inverse n'existe pas.

## Le groupe appairé { #principle }

Un groupe appairé a **sa propre adresse radio**, comme une télécommande de plus. Chaque moteur du groupe
apprend cette adresse **en plus** de la sienne et de celles de ses télécommandes : c'est
l'appairage au groupe, qui se fait équipement par équipement avec le bouton Prog (voir
[Créer un groupe](create.md)).

Si une télécommande commande déjà tous ces équipements, le groupe peut aussi utiliser **son
adresse**, que les moteurs connaissent : rien n'est à appairer, mais les deux partagent un même code
tournant. Voir [Reprendre une télécommande existante](create.md#existing-remote).

Une commande du groupe part alors en **une seule trame**, avec l'adresse du groupe, et tous les
moteurs qui la connaissent la reçoivent en même temps.

| Commande | Ce que l'appareil envoie |
|---|---|
| `Ouvrir`, **My**, `Fermer` (fiche, tableau de bord, télécommande virtuelle) | une seule trame, avec l'adresse du groupe ; l'appareil met ensuite à jour l'état de chaque membre |
| **My** quand une partie seulement des membres bouge | un arrêt **par membre** en mouvement : la trame du groupe enverrait les autres en position My. Un second appui dans les 2 secondes est ignoré |
| Tout ouvrir ou tout fermer par une position, 0 ou 100 % (planning, MQTT, Home Assistant) | une seule trame aussi, si elle a le même effet pour tous les membres ; sinon une commande par membre |
| Une autre position en pourcentage | une commande **par membre**, chacun avec sa propre adresse : chaque équipement part de sa position et rejoint la cible pour son compte |

À 0 ou 100 %, l'appareil revient à une commande par membre si le groupe contient un équipement à
lames orientables, un équipement câblé, un interrupteur, une porte de garage ou un portail à un bouton, des équipements
de protocoles différents ou dont **Commandes inversées** diffère de celui du groupe, ou si une
alerte de vent date de moins de 30 secondes.

Un équipement câblé sur l'appareil (`IO-Relay`, `IO_Remote`) n'entend pas la trame du groupe et
n'apprend aucune adresse : il rejoint le groupe sans appairage. À chaque commande du groupe,
l'appareil le pilote directement : il actionne ses relais, ou appuie sur les touches de la
télécommande câblée.

Le réglage **Commandes inversées** du groupe vaut pour **tout le groupe** : il échange Haut et Bas
dans la trame du groupe. Il n'existe pas de réglage d'inversion par membre, sauf pour une
télécommande câblée (`IO_Remote`) : l'appareil appuie sur ses touches selon son propre réglage
**Commandes inversées**.

Un même équipement peut appartenir à plusieurs groupes, appairés ou libres. Un équipement appairé à
un groupe ne peut pas être supprimé : retirez-le d'abord du groupe.

## Le groupe libre { #free }

Aucun moteur ne connaît un groupe libre. L'appareil envoie à chaque membre **sa propre commande**,
avec l'adresse et les réglages de cet équipement (répétitions, sens). Rien n'est à refaire sur les
moteurs quand la liste change.

| Commande | Effet |
|---|---|
| `Ouvrir`, `Fermer` | les membres partent l'un après l'autre |
| `Ouvrir` puis `Fermer` avant la fin | la dernière commande l'emporte : les départs restants de la première sont annulés |
| **My** pendant que des équipements bougent ou attendent leur départ | arrêt : les départs restants sont annulés, puis chaque équipement en mouvement est arrêté, l'un après l'autre |
| **My** quand rien ne bouge | chaque membre rejoint sa position My ; ceux qui n'en ont pas ne bougent pas |
| **My** moins de 2 secondes après un arrêt | ignoré, pour qu'un double appui n'envoie pas tout le monde en position My |

!!! warning "Un arrêt n'est pas instantané"

    Les équipements d'un groupe libre s'arrêtent l'un après l'autre, comme ils sont partis. Pour
    arrêter d'urgence un seul équipement, utilisez sa propre commande ou sa télécommande.

Deux sortes d'équipements se comportent à part :

* un interrupteur (**contact sec**) : `Ouvrir` l'allume, `Fermer` l'éteint, **My** et l'arrêt ne
  lui font rien ;
* une porte de garage ou un portail **à un bouton** : la commande n'est envoyée que si son état
  connu diffère de celui demandé. L'appareil déduit cet état de ses propres commandes : un
  passage commandé autrement peut le fausser.

!!! note "Des adresses toujours uniques"

    Chaque équipement et chaque groupe doit avoir son propre ID : sinon les deux répondent à la
    même commande. L'interface refuse un ID déjà pris, en nommant l'équipement ou le groupe qui
    le porte. Seule exception : un groupe peut [reprendre l'adresse d'une télécommande
    physique](create.md#existing-remote), dont les équipements deviennent ses membres.

## La liste { #list }

![Liste des groupes](v3/img/groupes-liste){ .on-glb }

L'entrée **Groupes** de la barre latérale ouvre la page [Habitation](../index.md) filtrée sur les
groupes. Ils y sont réunis sous deux titres, **Groupes appairés** puis **Groupes libres**, avec leur
nombre, et rangés de A à Z ; un titre sans groupe n'apparaît pas. Chaque ligne montre le nom du
groupe, sa pièce (ou **Toute la maison** s'il n'en a pas), puis *Commande :* et ses membres en
pastilles, six au plus, suivis de *+n* s'il en a davantage.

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
| Un groupe appairé a encore des membres | refus : *Vous ne pouvez pas supprimer ce groupe tant que tous les équipements n'en ont pas été retirés.* |
| Le groupe est libre, vide, ou reprend une télécommande existante | confirmation **Supprimer « Cuisine » ?** — *Cette action est définitive.* —, avec en plus *2 horaire(s) qui le visent seront aussi supprimés.* s'il est la cible de plannings ; le bouton `Supprimer le groupe` le supprime et ramène à la liste |

Retirer les membres d'un groupe appairé passe par une vraie commande radio à chaque moteur, pour
qu'il oublie l'adresse du groupe (voir [Retirer un équipement](edit.md#remove)). Un groupe qui
reprend une télécommande se supprime directement : les moteurs continuent d'obéir à celle-ci, qui
peut demander quelques appuis avant de [refonctionner](create.md#rolling-code). Supprimer le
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
