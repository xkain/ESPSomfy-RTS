# Modifier un groupe

Un clic sur un groupe, dans la [liste des groupes](index.md#list) ou la page
[Habitation](../index.md), ouvre sa fiche. On y commande
le groupe, on change ses réglages, on lui ajoute ou retire des équipements et on gère ses
plannings. Elle se lit en un bandeau et trois onglets : **Général**, **Équipements** et
**Plannings**.

![Fiche d'un groupe, onglet Général](v3/img/groupes-fiche){ .on-glb }

## Le bandeau { #banner }

Le bandeau est à gauche sur ordinateur, en haut de la page sur tablette et téléphone (sous
1000 px).

| Élément | Contenu |
|---|---|
| **Icône** | l'icône des groupes |
| **Titre** | **Groupe** |
| **Sous-titre** | la pièce et le nombre de membres : *Salon · 3 équipement(s)* |
| **Commandes** | `Ouvrir`, **My**, `Fermer` et `Télécommande` |
| **Pastilles** | la pièce, le type du groupe avec son maillon, puis, pour un groupe appairé, le protocole, la longueur de trame et l'ID : *RTS · 56 bits · ID 123456* |
| **Aide** | sur téléphone (sous 768 px), le bouton **?** (*Aide sur cette page*) en haut à droite ouvre cette page de documentation |

Les commandes d'un groupe appairé envoient une seule trame ; celles d'un groupe libre, une par
équipement (voir [Groupe appairé ou groupe libre](index.md#types)). `Télécommande` ouvre la
[télécommande virtuelle](../../dashboard/virtual-remote.md) du groupe. Les quatre boutons
sont grisés tant que le groupe n'a aucun membre.

Le sous-titre et les pastilles suivent les champs de l'onglet **Général** pendant la saisie, avant
même l'enregistrement. Sur tablette et téléphone, les pastilles sont masquées.

## Enregistrer { #save }

Les champs de l'onglet **Général** ne s'appliquent pas tout de suite. Dès qu'un champ change, il
est marqué et une barre d'enregistrement apparaît : *2 modification(s) non enregistrée(s)*, la
liste des changements (*Nom : Salon → Séjour*), `Annuler` qui remet les valeurs enregistrées, et
`Enregistrer`.

Avant d'enregistrer, l'interface vérifie :

| Vérification | Message |
|---|---|
| **Nom** de 1 à 20 caractères | *Vous devez fournir un nom pour l'équipement compris entre 1 et 20 caractères.* |
| **ID Groupe** entre 1 et 16777215 | *L'adresse de la télécommande doit être un nombre compris entre 1 et 16777215. Ce nombre doit être unique pour tous les équipements.* |
| **ID Groupe** libre | *L'ID est déjà celui de l'équipement « Baie vitrée ».* ou *… du groupe « Séjour ».*, suivi de *Chaque équipement et chaque groupe doit avoir son propre ID, sinon les deux répondent à la même commande.* |

Un enregistrement réussi affiche *Enregistré avec succès*.

Quitter la fiche avec des modifications en attente demande confirmation : **Modifications non
enregistrées** — *Si vous quittez maintenant, vos modifications seront perdues.* —, avec
`Quitter sans enregistrer` et `Rester sur la page`.

Les onglets **Équipements** et **Plannings** ne passent pas par cette barre : chaque appairage,
retrait ou planning est enregistré à sa propre confirmation.

## Général { #general }

| Tuile | Ce qu'elle montre ou permet |
|---|---|
| **Nom et pièce** | **Nom** (20 caractères au plus) et **Pièce**. `Ajouter Pièce` crée une pièce sans quitter la fiche et la choisit (voir [Pièces](../rooms.md#from-a-page)). Puis la **Télécommande virtuelle** et **Afficher sur le tableau de bord** |
| **Comportement** | **Commandes inversées**, **Répétitions de trame**, **Retour lumineux** |
| **Communication** | **Protocole**, **Bit**, **ID Groupe** |
| **Zone sensible** | **Code Tournant** et la suppression du groupe |

Un groupe libre n'émet rien en son nom : sa fiche n'a ni **Comportement**, ni **Communication**, ni
**Code Tournant**. Le sens, les répétitions et le retour lumineux sont ceux de chaque équipement.

### Nom et pièce { #name-room }

| Réglage | Effet |
|---|---|
| **Télécommande virtuelle** | la ligne montre la télécommande choisie, en vignette avec son nom, et ouvre la fenêtre **Choisir la télécommande** : voir [Choisir la télécommande](../../dashboard/virtual-remote.md#choose). Seules celles qui conviennent à tous les membres sont proposées ; le choix ne change que le dessin, pas les trames envoyées |
| **Afficher sur le tableau de bord** | `Oui` / `Non` : *Non : la carte n'apparaît plus sur le tableau de bord, mais reste pilotable par les plannings et les systèmes domotiques connectés.* |

### Comportement { #behavior }

| Réglage | Effet |
|---|---|
| **Commandes inversées** | `Oui` / `Non` : *Inverse la direction des commandes*. Haut et Bas sont échangés dans la trame du groupe, pour tous ses membres à la fois |
| **Répétitions de trame** | de *1 fois* à *7 fois* : combien de fois la trame de chaque commande du groupe est réémise d'affilée, comme une touche tenue plus longtemps. À augmenter si un membre éloigné ne répond pas toujours ; à laisser à *1 fois* si le groupe contient un store vénitien, qui prendrait l'appui long pour une orientation des lames |
| **Retour lumineux** | `Oui` / `Non` : *Fait clignoter la LED de statut une fois par commande de groupe*, et non une fois par membre. Présent seulement si une LED d'état est configurée sur l'appareil |

### Communication { #communication }

| Réglage | Contenu |
|---|---|
| **Protocole** | `RTS`, `RTW` ou `RTV` |
| **Bit** | `56-BIT` ou `80-BIT` |
| **ID Groupe** | l'adresse radio du groupe, de 1 à 16777215 |

*Le groupe a sa propre adresse : chaque équipement appairé l'a apprise. La changer oblige à les
appairer de nouveau.*

### Zone sensible { #sensitive-area }

| Élément | Effet |
|---|---|
| **Code Tournant** | *Dernier code envoyé : n.* *Chaque commande l'augmente ; les moteurs ignorent un code plus ancien que le dernier reçu. À n'utiliser que pour reprendre le code d'un autre appareil.* Un groupe qui [reprend une télécommande](create.md#rolling-code) suit de lui-même le code de celle-ci. Saisir une valeur de 0 à 65535 active `Définir…` |
| `Définir…` | demande **Définir le code tournant du groupe ?** — *Le code passera de ancien à nouveau. S'il est plus bas que celui connu des moteurs, ils ignoreront le groupe jusqu'à ce que le compteur le dépasse ou jusqu'à un nouvel appairage.* —, puis l'applique avec `Appliquer`, hors de la barre d'enregistrement |
| `Supprimer le groupe…` | *Supprimer le groupe ne supprime pas ses équipements : ils restent pilotables un par un. Retirez-les d'abord du groupe.* La dernière phrase n'apparaît que si des moteurs ont appris l'adresse du groupe par appairage. Voir [Supprimer un groupe](index.md#delete) |

## Équipements { #devices }

Cette partie décrit l'onglet d'un groupe **appairé** ; pour un groupe libre, voir
[Les équipements d'un groupe libre](#free-devices).

*Appairer un équipement au groupe lui apprend l'adresse du groupe : il doit être à portée, et
l'opération passe par sa mémoire (Prog).*

![Fiche d'un groupe, onglet Équipements](v3/img/groupes-fiche-devices){ .on-glb }

La liste commence par la tuile `Associer un Équipement` (*Choisir, puis appairer pas à pas*).
Suit une tuile par membre :

| Zone | Contenu |
|---|---|
| **Icône** | celle de son type |
| **Menu ⋮** (**Options**) | `Retirer du groupe` |
| **Nom** | le nom de l'équipement et son type |
| **Pied** | *appairé* et l'ID de l'équipement |

Un clic sur la tuile d'un membre ouvre la fiche de cet [équipement](../devices/edit.md).

Les deux procédures ci-dessous s'ouvrent dans la même fenêtre que l'assistant de création, avec
ses étapes à gauche sur ordinateur et en bandeau sur tablette et téléphone. Le menu ⋮ de la
colonne y propose aussi le **Mode expert** (voir
[Créer un groupe](create.md#expert-mode)). Si un membre a été ajouté ou retiré, la
fiche se recharge à la fermeture.

### Associer un équipement { #link }

Seuls les équipements qui ne sont pas encore dans **ce** groupe sont proposés : un équipement peut
appartenir à plusieurs groupes. Un équipement radio non appairé est grisé, marqué *non appairé*.
S'il n'en reste aucun à choisir : *Aucun équipement disponible à associer à ce groupe.*

La fenêtre **Associer un Équipement** compte trois étapes. L'exemple ajoute *Rideau gauche* au
groupe *Séjour*.

1. **Équipement.** **Quel équipement appairer à ce groupe ?** — *Seuls ceux qui ne sont pas
    encore dans « Séjour » sont proposés.* Un clic choisit l'équipement, puis `Continuer`.

    ![Étape 1 : choisir l'équipement à appairer](v3/img/groupes-associer-1){ .on-glb }

2. **Mémoire.** **Ouvrir la mémoire de « Rideau gauche »**, tuile **Appui long sur Prog** :
    `Ouvrir la mémoire`, puis la question du va-et-vient, comme dans
    l'[assistant](create.md#pairing). `Continuer` reste grisé tant que la mémoire
    n'est pas ouverte (*Ouvrez la mémoire pour continuer*) ; `Retour` revient au choix.

    ![Étape 2 : ouvrir la mémoire de l'équipement](v3/img/groupes-associer-2){ .on-glb }

3. **Appairage.** **Appairer « Rideau gauche » au groupe**, tuile **Appui long sur Prog du groupe** :
    maintenir `Maintenir pour appairer`, relâcher au va-et-vient, puis `Oui, il est appairé`. Le
    message devient *« Rideau gauche » répond au groupe*.

    ![Étape 3 : appairer l'équipement au groupe](v3/img/groupes-associer-3){ .on-glb }

L'équipement est enregistré comme membre dès `Oui, il est appairé`. `Terminer` ferme la fenêtre
(*« Rideau gauche » ajouté au groupe*).

Un équipement câblé (`IO-Relay`, `IO_Remote`) n'a pas ces deux étapes : `Continuer`, après l'avoir
choisi, l'ajoute au groupe et ferme la fenêtre. De même pour un équipement qui obéit déjà à la
télécommande [reprise par le groupe](create.md#existing-remote) : il est en tête de la liste, marqué
*Sans appairage*.

Pour un tel groupe, un message prévient avant l'appairage de tout autre équipement : le groupe utilise
l'adresse de la télécommande, donc celle-ci le commandera aussi. Associez-la ensuite à cet équipement,
pour que sa position affichée suive les appuis.

### Retirer un équipement { #remove }

`Retirer du groupe`, dans le menu ⋮ d'un membre, ouvre une fenêtre de deux étapes. Retirer n'est
pas un simple effacement : le moteur doit oublier l'adresse du groupe, sinon il continuerait d'y
répondre.

| Étape | Ce qu'on y fait |
|---|---|
| **Mémoire** | *ESPSomfy-RTS envoie un appui long sur Prog avec l'adresse de cet équipement. Son moteur doit faire un bref va-et-vient : il est alors prêt à oublier l'adresse du groupe.* Mêmes boutons et mêmes réponses que pour l'appairage |
| **Retrait** | **Retirer Rideau gauche du groupe**, tuile **Appui court sur Prog du groupe** : *Le groupe envoie un appui court sur Prog avec sa propre adresse : le moteur oublie le groupe et fait un nouveau va-et-vient.* Un clic sur `Retirer du groupe`, puis **« Rideau gauche » a-t-il refait un va-et-vient ?** : `Oui, il est retiré` ou `Non, réessayer` |

L'équipement quitte la liste des membres dès `Oui, il est retiré` (*« Rideau gauche » ne répond
plus au groupe*). `Terminer` ferme la fenêtre (*« Rideau gauche » retiré du groupe*).

Pour un équipement câblé, il n'y a pas de mémoire à vider : `Retirer du groupe` demande seulement
**Retirer Éclairage terrasse du groupe**, puis le retire.

Un membre d'un groupe qui [reprend une télécommande](create.md#existing-remote) ne peut pas partir
seul : son moteur obéit à la télécommande, donc au groupe. `Retirer du groupe` l'explique et ne change
rien. Pour le retirer, désappairez son moteur de la télécommande, puis dissociez celle-ci de
l'équipement : il quitte alors aussi le groupe. Associer de nouveau la télécommande à l'équipement
l'y remet.

!!! tip "Si le moteur ne répond plus"

    `J'ai ouvert la mémoire autrement` permet d'ouvrir la mémoire avec la télécommande d'origine
    de l'équipement (appui long sur Prog), puis de poursuivre.

### Les équipements d'un groupe libre { #free-devices }

La tuile `Choisir des équipements` (*Ajouter ou retirer, sans appairage*) ouvre une seule liste,
où les membres sont déjà cochés. Cochez, décochez, puis `Enregistrer` : aucune commande radio n'est
envoyée. `Retirer du groupe`, dans le menu ⋮ d'un membre, le retire tout de suite, sans
confirmation. Un équipement supprimé de l'appareil quitte de lui-même ses groupes libres.

### Appairer un groupe libre { #pair-free }

La tuile `Appairer ce groupe` (*Une seule commande radio, tous partent en même temps*) transforme un
groupe libre en groupe appairé, sans changer son nom, sa pièce ni ses plannings. Elle ouvre les
étapes [Appairage](create.md#pairing) et [Options](create.md#options) de l'assistant.

* Le groupe **reste libre, et fonctionne, jusqu'au dernier équipement appairé** : il change de type
  à ce moment-là.
* Vous pouvez vous arrêter en route. La tuile affiche alors *2/5 appairés* et reprend où vous en
  étiez.
* Un équipement déjà appairé est marqué *appairé* dans la liste. Le retirer passe par la
  [procédure de retrait](#remove), pour que son moteur oublie le groupe. Tant qu'il en reste un, le
  groupe ne peut pas non plus être supprimé.

La tuile est grisée si les membres ne peuvent pas suivre une même commande radio : *Impossible avec
un contact sec ou un équipement à un seul bouton*, ou *Impossible : protocoles ou longueurs de trame
différents*. Un groupe appairé ne redevient pas libre : créez un nouveau groupe.

### Des membres de types différents { #mixed-types }

La fiche n'avertit pas d'un groupe qui mêle des types d'équipements. La différence se voit
ailleurs :

* dans la fenêtre d'un [planning](../schedules/index.md) visant le groupe, une note prévient que les
  membres sans **Ma position** ignoreront cette action (*ex: portes de garage*), et que ceux sans
  inclinaison ignoreront une **Inclinaison seule** ;
* une position en pourcentage, hors 0 et 100 %, est envoyée à chaque membre séparément, chacun
  selon sa propre course (voir [Le groupe appairé](index.md#principle)).

## Plannings { #schedules }

L'onglet reprend les tuiles de la page [Plannings](../schedules/index.md), limitées aux programmations
qui visent ce groupe. La tuile `Ajouter une programmation` vient en tête, avec le nombre
d'horaires encore disponibles sur l'appareil (*18 horaire(s) restant(s)*) ; elle est grisée quand
il n'en reste aucun.

![Fiche d'un groupe, onglet Plannings](v3/img/groupes-fiche-schedules){ .on-glb }

Un clic ouvre la fenêtre de programmation, avec ce groupe comme cible imposée. La fiche reste
ouverte derrière, avec ses modifications en cours (voir
[Plannings](../schedules/index.md#elsewhere)).

!!! note "Une fiche vierge"

    L'adresse de la fiche d'un nouveau groupe reste joignable directement : la fiche s'ouvre
    alors sous le titre **Créer un groupe** (*Enregistrer les paramètres de base pour créer
    votre groupe*), sans commandes, sans onglets ni **Zone sensible**. Le chemin normal reste
    l'[assistant](create.md).

## Pages liées { #related }

* [Groupes](index.md)
* [Créer un groupe](create.md)
* [Équipements](../devices/index.md)
* [Pièces](../rooms.md)
* [Plannings](../schedules/index.md)
* [Tableau de bord](../../dashboard/index.md)
* [Entités Home Assistant](../../../home-assistant/entities.md)
