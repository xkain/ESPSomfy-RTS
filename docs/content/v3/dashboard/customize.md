# Personnaliser le tableau de bord

La fenêtre **Personnaliser le tableau de bord** règle *l’ordre des cartes et ce qu’elles montrent*.
Elle s'ouvre par `Personnaliser`, en bas de la colonne des pièces sur ordinateur, par le crayon en
haut de la page sur tablette, ou par le menu **⋯** de l'en-tête sur téléphone. Elle se lit en deux
onglets, **Ordre** et **Affichage**.

Ces réglages sont enregistrés **sur l'appareil** : ils valent pour tous les navigateurs qui s'y
connectent.

## Le volet de gauche { #left-panel }

À gauche, un **Aperçu** schématise la disposition du tableau de bord sur ordinateur : les blocs
visibles, leur ordre, leur agencement et la marge des scènes. Il suit les réglages de
[Disposition](#layout) en direct, avant même l'enregistrement.

En bas, `Annuler` ferme sans rien changer ; `Enregistrer` s'active dès qu'un réglage a changé.
Fermer la fenêtre avec des changements non enregistrés demande confirmation.

## Ordre { #order }

![Personnaliser, onglet Ordre](v3/img/tableau-de-bord-personnaliser-ordre){ .on-glb }

**Trier** choisit l'ordre des cartes :

| Choix | Effet |
|---|---|
| **Mon ordre** | l'ordre que vous réglez ici : *Maintenez un badge puis faites-le glisser.* |
| **A → Z** | l'ordre alphabétique. Les badges sont alors verrouillés ; votre ordre est gardé pour le jour où vous reviendrez à **Mon ordre**. |

Dessous, chaque élément est un **badge** :

* la rangée **Scènes** fixe l'ordre des scènes au tableau de bord ; une scène barrée d'un œil n'y
    figure pas (option de sa fiche) ;
* la rangée **Pièces** fixe l'ordre des pièces dans la colonne (ou la rangée) des pièces ;
* puis un bloc par pièce, avec ses **groupes** et ses **équipements**. Le premier bloc, **Toute la
    maison**, réunit les groupes sans pièce ; le dernier, **Pas encore rangés**, les équipements
    sans pièce.

*Dans chaque pièce, les groupes restent au-dessus des équipements.* Glisser un badge dans un autre
bloc **change sa pièce** (le déposer dans **Pas encore rangés** le sort de sa pièce) ; une
notification le confirme (*« Fenêtre rue » est maintenant dans « Cuisine »*), et rappelle si
l'équipement reste commandé par un groupe. Déplacer un groupe ne déplace pas les équipements qu'il
commande.

Toucher un badge ouvre un petit menu : **En premier**, **En dernier**, **Avant**, **Après** (un
autre badge), et **Ranger dans** une autre pièce.

Les cartes **masquées** du tableau de bord ont un badge barré d'un œil, et une note les compte
(*Masqués du tableau de bord : 3 équipement(s) · 1 groupe(s).*) : *Pour les réafficher, ouvrez
leur édition* (option **Afficher sur le tableau de bord** de leur fiche).

!!! note "Depuis la page Habitation"

    La même fenêtre s'ouvre par `Réorganiser` sur la page [Habitation](../home/index.md#reorder),
    sous le titre `Réorganiser` : sans l'onglet Affichage, ni le choix **Trier**, ni la rangée
    **Scènes**, ni l'Aperçu. Si le tableau de bord est trié **A → Z**, les badges y restent
    verrouillés et une note le rappelle.

## Affichage { #display }

![Personnaliser, onglet Affichage](v3/img/tableau-de-bord-personnaliser-affichage){ .on-glb }

L'onglet se lit en quatre parties.

### Logement { #home }

| Réglage | Ce qu'il fait |
|---|---|
| **Nom du logement** | *Remplace « Maison » sur le tableau de bord : appartement, chalet…* 20 caractères au plus ; vide, le nom d'origine revient. |

### Cartes { #cards }

| Réglage | Ce qu'il fait |
|---|---|
| **Cartes compactes** | *Moins de détails pour faire tenir plus de cartes.* Trois cases, **Scènes**, **Groupes** et **Équipements**, à cocher séparément. Une carte de groupe compacte remplace les dessins de ses membres par une barre à un segment par membre ; une scène compacte devient une pastille. |
| **Témoin de mouvement** | *Souligne la carte qui bouge.* `Oui` / `Non` |
| **Ciel jour et nuit** | le ciel dessiné sur les cartes suit le lever et le coucher du soleil. Il faut la position géographique, réglée dans [Préférences › Langue & région](../controller/preferences/index.md#region). `Oui` / `Non` |

### Disposition { #layout }

| Réglage | Ce qu'il fait |
|---|---|
| **Blocs et leur ordre** | les blocs **Groupes**, **Équipements** et **Scènes**, du premier au dernier : *en haut ou à gauche sur ordinateur, premier onglet sur mobile*. On les réordonne en les faisant glisser ; l'œil retire un bloc du tableau de bord. |
| **Scènes dans la marge** | `Oui` : sur ordinateur, les scènes passent en pastilles dans la colonne de gauche, au-dessus des pièces. `Non` : un bloc comme les autres. Voir [Les scènes](index.md#scenes) |
| **Sur ordinateur** | la disposition des blocs, en vignettes : **Empilés** ou **Côte à côte** avec deux blocs ; avec trois, aussi **1 \| 2**, **2 \| 1** et **Trois colonnes**. En colonnes, chacune défile seule. Avec un seul bloc, il prend toute la largeur. |
| **Sur mobile** | téléphone et tablette en portrait : **Onglets** (un onglet par bloc, dans l'ordre) ou **Empilés** (l'un sous l'autre) |
| **Équipements groupés par pièce** | `Oui` : un titre par pièce, les équipements rangés dessous. `Non` : tous les équipements à la suite. |

### En-tête { #header }

| Réglage | Ce qu'il fait |
|---|---|
| **Activité radio** | *La case Radio s'illumine à chaque signal* ; sur téléphone, c'est le bas de l'en-tête qui s'anime. `Oui` / `Non` |

## Pages liées { #related }

* [Tableau de bord](index.md)
* [Habitation](../home/index.md)
* [Préférences](../controller/preferences/index.md)
