# Créer une scène

La tuile `Nouvelle scène`, en tête de la [liste des scènes](index.md#tiles), ou la tuile
**Scènes** du panneau [Créer et gérer](../../dashboard/index.md#create-manage) du tableau de
bord, ouvre la fiche d'une scène vide. Il n'y a pas d'assistant : on choisit un nom, on ajoute les
équipements, on règle la position de chacun, puis on enregistre.

![Création d'une scène](v3/img/scenes-creer){ .on-glb }

## Une seule page { #page }

À la création, la fiche n'a pas d'onglets : tout tient sur une page, de haut en bas **Nom et
pièce**, **Comportement**, **Ce que fait la scène** et **Bon à savoir**. L'onglet **Plannings**
n'existe qu'une fois la scène enregistrée.

| Élément du bandeau | Contenu |
|---|---|
| **Icône** | l'icône des scènes |
| **Titre** | **Nouvelle scène** |
| **Sous-titre** | *Choisissez les équipements, puis la position de chacun.* |
| `Appliquer la scène` | grisé : la scène n'est pas encore enregistrée |
| **Pastille** | la pièce choisie, ou **Toute la maison**. Masquée sur tablette et téléphone |

Les tuiles **Nom et pièce** et **Comportement** sont celles de l'onglet
[Général](edit.md#general) d'une scène enregistrée ; **Ce que fait la scène** et **Bon à
savoir**, celles de l'onglet [Équipements](edit.md#devices). Une scène neuve est affichée au
tableau de bord, sans confirmation.

## Ajouter des équipements { #add }

![Panneau Ajouter des équipements](v3/img/scenes-ajouter){ .on-glb }

`Ajouter des équipements`, sous la liste, ouvre le panneau du même nom : *Ils entrent dans la
scène à leur position actuelle, à régler ensuite.*

Il liste tous les équipements, rangés par pièce, **Sans pièce** en dernier ; une pièce sans
équipement n'y figure pas. Chaque équipement montre son icône, son nom et son état actuel
(*Ouvert*, *Fermé*, *40 %*). Ceux qui sont déjà dans la scène sont cochés et grisés, marqués
*Déjà dans la scène*.

| Bouton | Effet |
|---|---|
| `Ajouter` | grisé tant que rien n'est coché ; devient `Ajouter (2)` avec deux équipements cochés, et les place en fin de liste, chacun à sa position actuelle |
| `Annuler` ou la croix | ferme sans rien ajouter |

Chaque ligne de la liste se règle ensuite : voir [La liste des équipements](edit.md#devices).
Les lignes sont envoyées dans l'ordre de la liste.

## Enregistrer { #save }

Dès qu'un réglage change, la barre d'enregistrement apparaît, avec `Annuler` et `Enregistrer`.
Le nom doit compter de 1 à 20 caractères, sinon : *Vous devez fournir un nom pour l'équipement
compris entre 1 et 20 caractères.*

`Enregistrer` crée la scène (*Ajouté avec succès*) et rouvre sa fiche, cette fois avec ses trois
onglets : voir [Modifier une scène](edit.md). Quitter la page avec des modifications en
attente demande confirmation ; rien n'est alors créé.

## Pages liées { #related }

* [Scènes](index.md)
* [Modifier une scène](edit.md)
* [Tableau de bord](../../dashboard/index.md#scenes)
