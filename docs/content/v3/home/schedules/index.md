# Plannings

Un planning fait bouger vos équipements tout seuls, **les jours et à l'heure que vous
choisissez** : ouvrir les équipements des chambres à 07:30 en semaine, fermer le store banne à
21:00 tous les soirs. Vous n'avez rien à faire, l'appareil envoie la commande lui-même.

Si vous avez réglé la [position géographique](../../controller/preferences/index.md#position) de
l'appareil, un planning peut aussi suivre **le lever ou le coucher du soleil** : l'heure se recale
chaque jour avec les saisons, avec un décalage si vous le voulez (fermer 15 minutes après le
coucher, par exemple).

Un planning pilote un équipement, un groupe ou une [scène](../scenes/index.md). Cette page décrit
la liste des plannings et ce que fait l'appareil. La création et la modification ont chacune leur
page : [Créer une programmation](create.md), [Modifier une programmation](edit.md).

![Page Plannings](v3/img/plannings-page){ .on-glb }

## Programmation et horaire { #schedule-trigger }

Deux mots reviennent sur toute la page :

| Terme | Ce que c'est |
|---|---|
| **Horaire** | un déclenchement : un moment (heure fixe, lever ou coucher du soleil) et une action (position, inclinaison ou Ma position). C'est l'unité que l'appareil exécute et qu'il compte |
| **Programmation** | l'ensemble des horaires qui visent **la même cible** les **mêmes jours**. Elle porte un nom facultatif, une cible et des jours ; chacun de ses horaires a son moment et son action |

La programmation n'existe que dans l'interface : l'appareil ne connaît que des horaires, et
l'interface réunit dans une même tuile ceux qui partagent cible et jours. Le nom, la cible et
les jours d'une programmation sont donc recopiés sur chacun de ses horaires à l'enregistrement.

!!! note "Deux programmations qui se rejoignent"

    Si vous donnez à une programmation la cible et les jours d'une autre, les deux n'en font
    plus qu'une : l'interface le signale avant d'enregistrer (voir
    [Enregistrer](create.md#save)).

**30 horaires** au plus, toutes cibles confondues.

## Le bandeau { #banner }

Le bandeau est à gauche sur ordinateur, en haut de la page sur tablette et téléphone (sous
1000 px).

| Élément | Contenu |
|---|---|
| **Titre** | **Plannings** |
| **Description** | *Les commandes que l'appareil envoie seul, à heure fixe ou au lever et au coucher du soleil.* |
| **Jauge** | les horaires utilisés, par exemple *12 sur 30* et *18 places libres* (*1 place libre* au singulier), avec une barre de remplissage, orange quand les 30 horaires sont pris |
| **Note de position** | *Une position géographique est nécessaire pour les plannings au soleil.*, avec le bouton `Position géographique` |

La jauge compte les **horaires**, pas les tuiles : une programmation de trois horaires occupe
trois places.

La note de position n'apparaît que si l'heure du lever et du coucher ne peut pas être calculée
aujourd'hui, c'est-à-dire tant que la position géographique de l'appareil n'est pas réglée.
`Position géographique` ouvre la page **Préférences** sur son onglet **Langue & région**, où se
trouve la tuile [Position géographique](../../controller/preferences/index.md#position) (si une
fenêtre a des modifications non enregistrées, l'interface demande d'abord confirmation).

Tant que la liste est vide, la note, les outils et le menu ⋮ sont masqués.

Ce que montre le bandeau dépend de l'écran :

| Écran | Bandeau | Outils (recherche, tri, filtre) |
|---|---|---|
| **Ordinateur** | titre, description, jauge complète, note de position | barre au-dessus de la liste ; le filtre est derrière un bouton ⋮ (`Filtrer`) au bout de la barre |
| **Tablette** (768 à 999 px) | sur une ligne : icône, titre et jauge ; description masquée ; la note de position passe dessous, sur toute la largeur | comme sur ordinateur |
| **Téléphone** (sous 768 px) | icône, jauge réduite à *12 sur 30* (sans les places libres) et un bouton ⋮ (`Rechercher et trier`) ; la note de position dessous | dans le panneau qu'ouvre le ⋮ du bandeau : recherche, **Trier**, puis les filtres à plat |

Une pastille sur le ⋮ signale qu'un réglage masque une partie de la liste : sur le ⋮ du bandeau
(téléphone) quand une recherche ou un filtre est actif, sur le ⋮ `Filtrer` (ordinateur, tablette)
quand un filtre autre que **Tous** est choisi.

## Rechercher, trier, filtrer { #tools }

| Outil | Effet |
|---|---|
| **Recherche** (*Rechercher un équipement, une heure…*) | garde les programmations dont la cible, le nom ou l'heure d'un horaire contient le texte tapé |
| **Tri** `A → Z` | regroupe les tuiles sous un intertitre par cible (icône, nom de la cible, nombre de programmations), cibles dans l'ordre alphabétique ; sous chaque cible, les programmations dans l'ordre de leur premier horaire |
| **Tri** `Par heure` | une seule liste, dans l'ordre du premier horaire de chaque programmation, sans intertitre ; chaque tuile rappelle sa cible sous son titre |
| **Filtre** **Déclenchement** | `Tous`, `Heure fixe`, `Soleil`, chacun avec son nombre |

Le tri choisi est retenu par le navigateur. Par défaut, c'est `A → Z`.

L'ordre « par heure » suit l'heure **effective du jour** : un horaire au soleil se range à
l'heure du lever ou du coucher d'aujourd'hui, décalage compris. Un horaire au soleil dont l'heure
ne peut pas être calculée (position non réglée) se range en fin de liste et s'affiche `--:--`.

Le filtre `Soleil` retient les programmations qui ont **au moins un** horaire au lever ou au
coucher, `Heure fixe` celles qui ont au moins un horaire à heure fixe : une programmation qui
mêle les deux figure sous les deux filtres. Un second clic sur le filtre actif revient à `Tous`.

Si la recherche et le filtre ne laissent rien, la liste affiche **Rien ne correspond** — *Videz la
recherche ou choisissez un autre filtre.* — et un bouton `Tout afficher` qui efface les deux.

## La liste { #list }

### Liste vide { #empty }

Sans aucune programmation, la page affiche **Aucune programmation pour l'instant** — *Une
programmation envoie une commande à heure fixe ou au lever et au coucher du soleil, les jours que vous choisissez.* —
et la seule tuile d'ajout.

### La tuile d'ajout { #add-tile }

Toujours en tête de liste : `Ajouter une programmation`, avec *Une heure ou le soleil, une action,
des jours* (ce sous-titre est masqué sur téléphone). Elle ouvre la
[fenêtre de programmation](create.md#schedule-window) avec une cible à choisir.

| Cas | Ce qui se passe |
|---|---|
| Les 30 horaires sont déjà utilisés | la tuile est grisée |
| Aucun équipement, groupe ni scène n'existe | la fenêtre ne s'ouvre pas : **Aucune cible disponible** — *Une programmation doit piloter un équipement ou un groupe. Créez-en un avant de programmer un horaire.* |

### La tuile d'une programmation { #tile }

Un clic sur la tuile ouvre la programmation pour la [modifier](edit.md).

| Zone | Contenu |
|---|---|
| **Icône** | celle du type de l'équipement visé, l'icône des groupes ou celle des scènes |
| **Menu ⋮** (**Options**) | `Pause` (ou `Reprendre`) et `Supprimer` |
| **Titre** | le nom de la programmation, ou à défaut l'heure de son premier horaire ; badge **Désactivée** si aucun de ses horaires n'est actif |
| **Horaires** | une ligne par horaire, dans l'ordre de la journée. Au-delà de deux horaires, seul le premier est montré, suivi de *+2 autres horaires* |
| **Jours** | les sept initiales, de lundi à dimanche ; les jours actifs sont pleins |

Chaque ligne d'horaire montre :

- une icône d'action (flèche haute, flèche basse, ajours, cible, **My**, lames, ou l'icône des scènes) ;
- l'heure, effective du jour pour un horaire au soleil ;
- l'action en clair : `Ouvrir`, `Fermer`, `Ajours`, un pourcentage, **Ma position**, **Inclinaison seule**
  suivie du pourcentage, ou **Appliquer la scène** ; complétée de *· inclinaison 30 %* quand une inclinaison s'ajoute à la
  position ;
- dessous, le déclenchement : *Heure fixe*, ou l'icône soleil ou lune suivie de *Lever* ou
  *Coucher* et du décalage entre parenthèses (*(+30m)*, *(-15m)*) ;
- un badge **Désactivée** si cet horaire seul est coupé dans une programmation par ailleurs
  active.

Une programmation entièrement désactivée apparaît estompée.

| Commande du menu | Effet |
|---|---|
| `Pause` | désactive tous les horaires de la programmation, tout de suite, sans confirmation et sans passer par un enregistrement |
| `Reprendre` | réactive tous ses horaires, de la même façon |
| `Supprimer` | demande **Supprimer cette programmation ?** (*07:30 · 21:15 – Séjour, avec tous ses horaires.*), puis supprime tous les horaires de la programmation avec `Supprimer la programmation`. Irréversible |

## Ailleurs dans l'interface { #elsewhere }

Les programmations d'une cible se retrouvent à deux autres endroits, d'où la même fenêtre s'ouvre.
La cible y est alors **imposée** : la fenêtre de programmation l'affiche sans permettre d'en changer.

| Endroit | Ce qu'on y trouve |
|---|---|
| Onglet **Plannings** de la fiche d'un [équipement](../devices/index.md), d'un [groupe](../groups/index.md) ou d'une [scène](../scenes/edit.md#schedules) | les tuiles des programmations de cette cible, précédées de la tuile `Ajouter une programmation` avec le nombre d'horaires restants. La fiche reste ouverte derrière la fenêtre, ses modifications en cours sont conservées |
| Onglet **Options** de la [fenêtre de commande](../../dashboard/control-window.md#options) du tableau de bord | un bloc **Plannings** en lecture seule (heure, initiales des jours, action, icône soleil ou lune ; *Aucune programmation pour l'instant* s'il n'y en a pas) et un lien `+ Ajouter`, qui ferme la fenêtre de commande et ouvre la fenêtre de programmation |

Supprimer un équipement, un groupe ou une scène supprime aussi les horaires qui le visent.

## Sur l'appareil { #controller }

C'est l'appareil qui exécute les horaires : ni le navigateur ni un système domotique n'ont besoin
d'être ouverts.

| Point | Comportement |
|---|---|
| **Vérification** | toutes les 30 secondes environ ; un horaire se déclenche une fois dans la minute prévue, les jours cochés |
| **Heure** | l'appareil a besoin de l'heure exacte, reçue du serveur NTP réglé dans les [Préférences](../../controller/preferences/index.md). Tant qu'il ne l'a pas, aucun horaire ne se déclenche |
| **Lever et coucher** | recalculés chaque jour à partir de la position géographique, et aussitôt si la position ou le fuseau horaire changent |
| **Sans position géographique** | les horaires au soleil sont ignorés, sans erreur ; de même un jour de nuit ou de jour polaire |
| **Horaire manqué** | un horaire dont la minute est passée pendant que l'appareil était éteint ou redémarrait n'est pas rattrapé |
| **Redémarrage** | les horaires sont conservés et reprennent dès que l'heure est connue |
| **Cible supprimée** | ses horaires sont supprimés avec elle |
| **Scène** | l'horaire lance la scène comme son bouton, dans la file d'émission (voir [Scènes](../scenes/index.md#principle)) ; aucun renvoi ne suit |

**Répéter commandes** fiabilise l'envoi radio, le protocole RTS n'ayant aucun retour du moteur :
les renvois sont répartis sur les deux minutes qui suivent le déclenchement. Pour un équipement
visé en pourcentage ou en inclinaison, chaque renvoi n'a lieu que si la position **estimée** par
l'appareil ne correspond pas encore à la consigne. Pour un groupe visé de
la même façon, les renvois partent sans condition.

Avec `Ma position`, un renvoi arrêterait un moteur encore en route. Chacun attend donc la course
complète de l'équipement, ou du membre le plus lent du groupe, plus 5 secondes : plus la course est
longue, moins il y a de renvois, et aucun si elle approche deux minutes. Les
[temps de course](../devices/calibration.md) doivent donc être justes.

!!! note "Ce que les plannings ne font pas"

    Pas de déclenchement unique ni de plage de dates : un horaire se répète chaque semaine, les
    jours cochés. Pas de condition (météo, état d'un capteur, position actuelle) : un horaire vise
    un équipement, un groupe ou une scène, et part à l'heure dite quoi qu'il arrive. Pour aller
    au-delà, un système domotique comme [Home Assistant](../../../home-assistant/index.md) fait
    mieux.

Les plannings sont aussi publiés en MQTT, où chacun peut être activé ou désactivé à distance
(voir [Topics MQTT](../../home-automation/mqtt/topics.md)), et l'intégration Home Assistant les expose
et les gère (voir [Plannings dans Home Assistant](../../../home-assistant/schedules.md)). Ces deux
chemins voient des **horaires**, chacun avec son numéro, et non des programmations.

## Pages liées { #related }

* [Créer une programmation](create.md)
* [Modifier une programmation](edit.md)
* [Tableau de bord](../../dashboard/index.md)
* [Équipements](../devices/index.md)
* [Groupes](../groups/index.md)
* [Scènes](../scenes/index.md)
* [Préférences › Position géographique](../../controller/preferences/index.md#position)
* [Topics MQTT](../../home-automation/mqtt/topics.md)
* [Plannings dans Home Assistant](../../../home-assistant/schedules.md)
