# Habitation

La page **Habitation** montre en un seul endroit vos équipements et vos groupes, rangés par pièce si
vous en avez créé. On y voit ce que contient chaque pièce et ce que commande chaque groupe ; on y
ajoute un équipement, un groupe ou une pièce ; un clic sur un élément ouvre sa fiche.

![Page Habitation](v3/img/habitation-page){ .on-glb }

## Le bandeau { #banner }

Le bandeau, à gauche sur ordinateur et en haut de la page sur tablette et téléphone, porte le titre
**Habitation** et la description *Vos équipements et vos groupes, rangés par pièce si vous en avez
créé. Ouvrez un élément pour le régler.* Quand une limite est atteinte, il le signale :
*Équipements · complet*, *Groupes · complet* ou *Pièces · complet*.

Dans la [barre latérale](../start-page.md#menu), l'entrée **Habitation** porte ses trois listes,
**Équipements**, **Groupes** et **Pièces**, chacune avec son nombre. Quand ces lignes sont
repliées, les trois nombres passent sous **Habitation** ; le survol d'une icône la nomme.

| Limite | Valeur |
|---|---|
| **Équipements** | 30 |
| **Groupes** | 14 |
| **Pièces** | 30 |

Ces limites valent pour toute la maison, pas par pièce.

## Les outils { #tools }

| Outil | Effet |
|---|---|
| **Recherche** (*Rechercher une pièce, un groupe, un équipement*) | garde ce dont le nom contient le texte tapé : pour un équipement, aussi son type, son ID ou sa pièce ; pour un groupe, aussi le nom d'un équipement qu'il commande ou son ID. Le nom d'une pièce garde toute la pièce |
| `Réorganiser` | ouvre la fenêtre de [réorganisation](#reorder) |

## Les filtres { #filters }

| Filtre | Effet |
|---|---|
| `Tout` | l'arbre complet, par pièce |
| **Équipements**, **Groupes**, **Pièces** | trois boutons à icône, chacun avec son nombre : une seule nature, en liste à plat de A à Z. Un second clic revient à `Tout` |
| `Mise en service à finir` | les équipements dont une étape de [mise en service](devices/create.md) reste à faire, avec leur nombre. Présent seulement s'il y en a |
| `Vides` | les pièces qui ne contiennent rien, avec leur nombre. Présent seulement s'il y en a, et avec `Tout` |
| `Tout déplier` / `Tout replier` | ouvre ou ferme toutes les pièces de l'arbre |

Dans les listes à plat, un équipement montre sa pièce, ou *Pas encore rangé* ; un groupe, sa pièce
ou *Toute la maison* ; une pièce, ce qu'elle contient (*4 équipement(s) · 1 groupe(s)*), et un clic
ouvre sa [fenêtre](rooms.md#window).

Le filtre de nature est gardé dans l'adresse de la page (`#home/rooms`, `#home/groups`,
`#home/devices`, et `#home` pour `Tout`) : un rechargement le conserve, et fermer une fiche ouverte
depuis une liste filtrée y ramène. Dans la barre latérale, l'entrée **Habitation** ouvre toujours la
vue complète, et ses lignes **Équipements**, **Groupes** et **Pièces** la liste filtrée. `Mise en service à finir` et `Vides` ne sont pas gardés.

## Ajouter { #add }

En tête de la liste, trois blocs colorés, chacun dans la couleur de sa catégorie : `Ajouter
équipement`, `Ajouter Groupe` et `Ajouter Pièce`. Une liste filtrée n'en garde qu'un, celui de sa nature,
suivi du bloc rouge `Supprimer` (voir [Supprimer plusieurs éléments](#delete)). Un bloc est
grisé quand sa limite est atteinte. Les blocs disparaissent pendant une recherche et avec les
filtres `Mise en service à finir` et `Vides`.

| Bloc | Ouvre |
|---|---|
| `Ajouter équipement` | l'[assistant de mise en service](devices/create.md) |
| `Ajouter Groupe` | l'assistant [Créer un groupe](groups/create.md) |
| `Ajouter Pièce` | la [fenêtre d'une pièce](rooms.md#window) |

Pour créer directement dans une pièce, voir [Ajouter au bon endroit](#add-here).

## Supprimer plusieurs éléments { #delete }

![Liste des équipements en mode suppression, deux cochés](v3/img/habitation-suppression){ .on-glb }

Dans une liste filtrée sur les **Équipements**, les **Groupes** ou les **Pièces**, le bloc rouge
`Supprimer`, à droite du bloc d'ajout, supprime plusieurs éléments en une fois. Sur téléphone, il
se réduit à une poubelle. Il n'apparaît pas si la liste est vide et, comme les blocs d'ajout,
disparaît pendant une recherche et avec les filtres `Mise en service à finir` et `Vides`.

Un clic sur ce bloc remplace les flèches des lignes par des cases à cocher. Un clic sur une ligne la
coche ou la décoche, au lieu d'ouvrir sa fiche. Une barre, collée au bas de la liste, compte les
éléments cochés (*n sélectionné(s)*) :

| Élément de la barre | Effet |
|---|---|
| `Tout sélectionner` / `Tout désélectionner` | coche ou décoche toutes les lignes qui peuvent être supprimées |
| `Annuler` | quitte le mode suppression ; ++esc++, ou un autre filtre, le quitte aussi |
| `Supprimer (n)` | ouvre la confirmation ; grisé tant que rien n'est coché |

Certaines lignes restent grisées, sans case utilisable, avec leur raison :

| Liste | Ligne grisée | Phrase sous la liste |
|---|---|---|
| **Équipements** | un équipement appairé à un groupe : *Appairé à un groupe* | *Un équipement appairé à un groupe ne peut pas être supprimé. Désappairez-le d'abord du groupe.* |
| **Groupes** | un groupe qui a des équipements appairés : *5 équipement(s) appairé(s)* | *Un groupe auquel un équipement est appairé ne peut pas être supprimé. Désappairez d'abord les équipements du groupe.* |
| **Pièces** | aucune : une pièce se supprime toujours | — |

La phrase ne s'affiche que s'il y a des lignes grisées. Pour libérer un élément, voir
[Retirer un équipement](groups/edit.md#remove).

La confirmation, **Supprimer 2 équipement(s) ?** (ou *groupe(s)*, *pièce(s)*), nomme les cinq
premiers éléments cochés, puis *et n autre(s)*, rappelle *Cette action est définitive.* et liste
ce qui suivra :

| Liste | Conséquences annoncées, s'il y a lieu |
|---|---|
| **Équipements** | *2 horaire(s) qui les visent seront aussi supprimés.* ; *Les équipements seront retirés de 1 scène(s).* ; *Les équipements seront retirés de 2 groupe(s) libre(s).* ; *2 sur 2 sont appairés à un moteur : leur adresse reste dans la mémoire du moteur. Pour libérer ces places, désappairez-les d'abord, un par un.* |
| **Groupes** | *3 horaire(s) qui les visent seront aussi supprimés.* |
| **Pièces** | *4 équipement(s) passeront dans « Pas encore rangés ».* ; *1 groupe(s) passeront dans « Toute la maison ».* |

`Supprimer` supprime les éléments un par un, dans l'ordre. Si l'appareil en refuse un, la suite
s'arrête et l'erreur s'affiche : ceux déjà supprimés le restent. La liste se met ensuite à jour et
quitte le mode suppression.

## L'arbre { #tree }

Par défaut, la page est un arbre : une carte par pièce, repliée.

| Carte | Contenu |
|---|---|
| **Toute la maison** | en tête, les groupes sans pièce : *3 groupe(s) · sans pièce attitrée*. Souvent des commandes de toute la maison |
| **Une par pièce** | dans l'ordre des pièces du tableau de bord. Son nom, le crayon `Modifier la pièce`, et ce qu'elle contient : *1 groupe(s) · 4 équipement(s)*, ou *Vide*, et *1 à finir* s'il reste des mises en service |
| **Pas encore rangés** | en fin, les équipements sans pièce : *2 équipement(s) · à ranger dans une pièce* |

Repliée, une carte montre au plus trois pastilles qui se chevauchent, groupes d'abord, puis *+n*
pour le reste ; elles sont masquées sur téléphone. Un clic sur l'en-tête déplie la carte. Le menu ⋮
d'une pièce propose `Ranger des éléments ici`, qui ouvre la [fenêtre de la pièce](rooms.md#window),
et `Supprimer la pièce`.

Dépliée, une carte liste ses groupes, puis ses équipements, dans leur ordre du tableau de bord :

| Ligne | Contenu |
|---|---|
| **Groupe** | son nom, son [type](groups/index.md#types) dans une pastille (violette s'il est appairé, simplement entourée s'il est libre), puis *Commande :* et une pastille par équipement commandé (six au plus, puis *+n*). Un groupe vide affiche *Ne commande encore rien :* et `Choisir des équipements`, qui ouvre l'onglet [Équipements](groups/edit.md#devices) de sa fiche |
| **Équipement** | son nom, et *Mise en service à finir* avec un point orange s'il reste une étape |

Un clic sur une ligne ouvre la fiche de l'[équipement](devices/edit.md) ou du
[groupe](groups/edit.md). À la fermeture de la fiche, la page revient avec le même
filtre.

Un clic sur une pastille de groupe montre l'équipement : sa pièce se déplie, la page l'amène à
l'écran et le fait clignoter. Si la page a dû défiler, une pastille flottante *Revenir à « Baie vitrée »*
ramène au groupe pendant quelques secondes.

### Ajouter au bon endroit { #add-here }

Chaque carte dépliée finit par une ligne d'ajout, qui indique les places restantes :

| Carte | Ligne d'ajout |
|---|---|
| **Une pièce** | `Ajouter ici` : `Ajouter équipement` ou `Ajouter Groupe`, l'assistant s'ouvrant avec cette pièce déjà choisie, ou `Ranger des éléments existants ici` |
| **Toute la maison** | `Ajouter Groupe` |
| **Pas encore rangés** | `Ajouter équipement` |

Les lignes d'ajout de **Toute la maison** et de **Pas encore rangés**, comme les choix du menu
`Ajouter ici`, indiquent les places restantes (*n place(s)*), ou *Plus de place*.

Une recherche ou un filtre déplie les cartes concernées et masque les lignes d'ajout. Si rien ne
correspond : **Rien ne correspond** — *Videz la recherche ou choisissez un autre filtre.*

### La maison vide { #empty-home }

Sans aucune pièce, aucun groupe ni aucun équipement, la page affiche **Aucun équipement pour
l'instant** — *Ajoutez votre premier équipement : l'assistant l'appaire, puis vous le pilotez depuis
le tableau de bord.* —, le bouton `Ajouter équipement` et le lien *ou créer d'abord vos pièces*.

## Réorganiser { #reorder }

![Fenêtre Réorganiser](v3/img/habitation-reorganiser){ .on-glb }

`Réorganiser` ouvre une fenêtre : *L'ordre de vos pièces, groupes et équipements, et la pièce de
chacun. Le tableau de bord suit le même ordre.*

C'est la fenêtre de [Personnaliser le tableau de bord](../dashboard/customize.md#order),
réduite à l'ordre et titrée **Réorganiser**. Elle montre une rangée de pastilles pour les
**Pièces**, puis un bloc par pièce avec une rangée de groupes et une rangée d'équipements, **Toute la maison** en tête pour les groupes sans pièce, s'il y en a, et
**Pas encore rangés** en fin pour les équipements sans pièce. *Dans chaque pièce, les groupes
restent au-dessus des équipements. Touchez une pastille, ou glissez-la dans une autre pièce pour l'y
ranger.*

| Geste | Effet |
|---|---|
| Glisser une pastille dans sa rangée | change son ordre |
| La glisser dans la rangée de même nature d'une autre pièce | la range dans cette pièce : *« Lucarne » est maintenant dans « Cuisine ».* Une rangée vide l'indique : *Aucun groupe*, *Aucun équipement* ; **Pas encore rangés** : *Déposez ici pour sortir un équipement de sa pièce* |
| La glisser dans une rangée d'une autre nature | refusé : *Un groupe se range parmi les groupes d'une pièce.* (et de même pour une pièce ou un équipement) |
| Toucher une pastille | un menu : `En premier`, `En dernier`, `Avant`, `Après`, `Ranger dans` |

*Déplacer un groupe ne déplace pas les équipements qu'il commande.* Un équipement sorti d'une pièce
le rappelle s'il reste commandé par un groupe : *Il reste commandé par …*

Une pastille barrée d'un œil est masquée du tableau de bord. Si le tableau de bord trie par nom, la
fenêtre le signale : l'ordre réglé ici ne s'y verra pas. Ce choix se change dans
[Personnaliser le tableau de bord](../dashboard/customize.md).

`Enregistrer` écrit les changements de pièce, puis les trois ordres ; `Annuler` ferme sans rien
changer.

## Pages liées { #related }

* [Pièces](rooms.md)
* [Équipements](devices/index.md)
* [Groupes](groups/index.md)
* [Télécommande virtuelle](../dashboard/virtual-remote.md)
* [Plannings](schedules/index.md)
* [Tableau de bord](../dashboard/index.md)
