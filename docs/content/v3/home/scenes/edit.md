# Modifier une scène

Un clic sur une scène, dans la [liste des scènes](index.md#tiles), ouvre sa fiche. On y lance la
scène, on règle ses équipements et leurs positions, son nom et son comportement, et on gère ses
plannings. Elle se lit en un bandeau et trois onglets : **Équipements**, **Général** et
**Plannings**.

![Fiche d'une scène, onglet Équipements](v3/img/scenes-fiche){ .on-glb }

## Le bandeau { #banner }

| Élément | Contenu |
|---|---|
| **Icône** | l'icône des scènes |
| **Titre** | le nom de la scène |
| **Sous-titre** | la pièce et le nombre d'équipements : *Toute la maison · 4 équipement(s)* |
| `Appliquer la scène` | lance la scène telle qu'elle est **enregistrée** sur l'appareil (voir [Le lancement](index.md#start)). Grisé tant que la liste est vide |
| **Pastille** | la pièce, ou **Toute la maison**. Masquée sur tablette et téléphone |

Le sous-titre et la pastille suivent la saisie, avant même l'enregistrement.

## Enregistrer { #save }

Rien ne s'applique tout de suite, pas même les équipements : dès qu'un réglage change, une barre
d'enregistrement apparaît, avec la liste des changements (*Nom : Matin → Réveil*,
*Équipements : 3 équipement(s) → 4 équipement(s)*, ou *Équipements : 3 équipement(s) → positions
modifiées* quand seules les consignes ont changé), `Annuler` qui remet la scène enregistrée, et
`Enregistrer`.

Le nom doit compter de 1 à 20 caractères, sinon : *Vous devez fournir un nom pour l'équipement
compris entre 1 et 20 caractères.* Un enregistrement réussi affiche *Enregistré avec succès*.
Quitter la fiche avec des modifications en attente demande confirmation.

## Équipements { #devices }

La tuile **Ce que fait la scène** : *Seuls les équipements de la liste bougent, l'un après
l'autre. Les autres restent où ils sont.* Liste vide : *Aucun équipement pour l'instant.*

Chaque ligne montre l'icône du type de l'équipement, son nom, sa pièce et sa consigne. Un clic
sur la ligne la déplie :

| Réglage | Présent | Effet |
|---|---|---|
| `Position` / `My` | si le type de l'équipement a une position favorite, et s'il n'est pas en **Inclinaison seule** | choisit la consigne. Avec `My` : *L'équipement va à la position My enregistrée dans son moteur.* |
| `Ajours` | entre `Position` et `My`, pour un volet qui gère les [ajours](../devices/calibration.md#slots) | l'équipement descend et laisse ses ajours ouverts, sans autre réglage. La consigne s'affiche *Ajours ouverts*, ou par la seule icône des ajours sur téléphone |
| **Position** | avec `Position` | un curseur de 0 à 100 %, dont la valeur et les bouts se lisent dans le vocabulaire de l'équipement (*Ouvert*, *Fermé*, un pourcentage) |
| **Inclinaison** | si l'équipement a des lames, sauf avec `My` | un curseur de 0 à 100 %. C'est le seul réglage d'un équipement en **Inclinaison seule** |
| `Retirer de la scène` | toujours | retire la ligne |

![Scène dont le premier équipement ouvre ses ajours](v3/img/scenes-fiche-ajours){ .on-glb }

Sous la liste :

| Bouton | Effet |
|---|---|
| `Ajouter des équipements` | ouvre le panneau du même nom : voir [Ajouter des équipements](create.md#add) |
| `Reprendre leurs positions actuelles` | recopie dans chaque ligne la position et l'inclinaison actuelles de l'équipement ; une consigne `My` repasse en position. Grisé tant que la liste est vide |

Les lignes sont envoyées dans l'ordre de la liste. Pour changer cet ordre, retirez une ligne puis
ajoutez l'équipement de nouveau : il revient en dernier.

La tuile **Bon à savoir** rappelle deux limites :

* *« Reprendre leurs positions actuelles » recopie les positions que l'appareil a calculées. La
  radio RTS ne renvoie rien : si un équipement a été bougé par une télécommande que l'appareil
  n'écoute pas, sa position peut être fausse.*
* *Les commandes partent l'une après l'autre, avec le délai entre commandes réglé dans Radio. Un
  arrêt envoyé pendant la scène stoppe l'équipement visé, la suite continue.*

## Général { #general }

![Fiche d'une scène, onglet Général](v3/img/scenes-fiche-general){ .on-glb }

| Tuile | Ce qu'elle montre ou permet |
|---|---|
| **Nom et pièce** | **Nom** (20 caractères au plus) et **Pièce**, ou **Sans pièce**. La pièce range la scène dans la liste et au tableau de bord ; elle ne limite pas les équipements de la scène, qui peuvent venir de toute la maison |
| **Comportement** | **Afficher sur le tableau de bord** (*Un bouton pour lancer la scène depuis le tableau de bord.*) et **Demander confirmation** (*Avant de lancer la scène depuis le tableau de bord.*), chacun `Oui` / `Non` |

**Demander confirmation** ne vaut que pour le tableau de bord : la fiche, la tuile de la liste,
les plannings et la domotique lancent la scène sans question.

## Plannings { #schedules }

![Fiche d'une scène, onglet Plannings](v3/img/scenes-fiche-schedules){ .on-glb }

Les programmations qui lancent cette scène, précédées de la tuile `Ajouter une programmation`,
qui rappelle le nombre d'horaires encore disponibles sur l'appareil (*18 horaire(s) restant(s)*) ;
elle est grisée quand il n'en reste plus. La
[fenêtre de programmation](../schedules/create.md#schedule-window) s'y ouvre avec la scène pour cible, sans
pouvoir en changer. Voir [Une scène pour cible](../schedules/create.md#scene).

## Pages liées { #related }

* [Scènes](index.md)
* [Créer une scène](create.md)
* [Plannings](../schedules/index.md)
* [Tableau de bord](../../dashboard/index.md#scenes)
