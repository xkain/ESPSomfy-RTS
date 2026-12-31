# Créer une programmation

Une programmation se crée dans une fenêtre, depuis la tuile `Ajouter une programmation` de la
[liste des plannings](index.md#list) ou de l'onglet **Plannings** d'une fiche (voir
[Ailleurs dans l'interface](index.md#elsewhere)). Chaque horaire s'y règle dans une seconde
fenêtre, par-dessus la première.

## Pas à pas { #step-by-step }

L'exemple ci-dessous ouvre le séjour à 7 h 30 et le ferme un quart d'heure avant le coucher du
soleil, tous les jours.

1. **Ouvrir la fenêtre.** Cliquez sur `Ajouter une programmation`, en tête de la liste. La fenêtre
    **Créer une programmation** s'ouvre sans horaire ni jour coché.

    ![Étape 1 : la fenêtre Créer une programmation, vide](v3/img/plannings-etape-1){ .on-glb }

2. **Choisir la cible, le nom et les jours.** Ici, le groupe **Séjour**, le nom *Séjour* et
    `Tous les jours`. Le côté de la fenêtre rappelle la cible choisie.

    ![Étape 2 : cible, nom et jours renseignés](v3/img/plannings-etape-2){ .on-glb }

3. **Ajouter les horaires.** `Ajouter un horaire` ouvre la fenêtre **Nouvel horaire**. Pour le
    soir : **Référence horaire** `Au coucher du soleil`, **Décalage** à `Oui` et `-15` minutes (la
    phrase dessous donne l'heure qui en résulte aujourd'hui), position `Fermer`, puis
    `Confirmer`. Recommencez pour le matin : `Heure fixe` à 07:30 et `Ouvrir`.

    ![Étape 3 : un horaire au coucher du soleil, 15 minutes avant](v3/img/plannings-etape-3){ .on-glb }

4. **Créer.** Les deux horaires apparaissent dans l'ordre de la journée, et le pied de la
    fenêtre indique les horaires qui resteront disponibles. `Créer` envoie la programmation à
    l'appareil : rien ne part avant ce clic.

    ![Étape 4 : deux horaires, prêts à être créés](v3/img/plannings-etape-4){ .on-glb }

La nouvelle programmation apparaît aussitôt dans la liste. Le détail de chaque champ suit ; la
même fenêtre sert à [modifier une programmation](edit.md).

## La fenêtre de programmation { #schedule-window }

Titre **Créer une programmation** (*Définissez un ou plusieurs déclenchements horaires pour un
équipement ou un groupe.*) ou **Modifier la programmation** (*Ajustez les paramètres de cette
programmation.*). Le côté de la fenêtre rappelle la **Cible**, mise à jour quand on en change,
et porte un badge **Désactivée** quand aucun horaire n'est actif.

| Champ | Contenu |
|---|---|
| **Cible** | liste déroulante en sections, **Équipements**, **Groupes** et, s'il en existe, **Scènes**. Une nouvelle programmation propose d'abord le premier équipement. Ouverte depuis une fiche ou une fenêtre de commande, la cible est affichée sans pouvoir être changée |
| **Nom** | facultatif, 20 caractères au plus (*Entrer un nom de programmation*). Sans nom, la tuile prend l'heure du premier horaire |
| **Jours de répétition** | sept boutons, un par jour, de lundi à dimanche, et le lien `Tous les jours`, qui coche les sept, ou les décoche s'ils l'étaient tous |
| **Horaires** | la liste des horaires, avec à droite du titre un interrupteur `Oui` / `Non` qui active ou désactive tous les horaires d'un coup (grisé tant qu'il n'y en a aucun) ; puis le bouton `Ajouter un horaire` |

Une nouvelle programmation démarre **sans horaire** et **sans jour** coché.

Chaque horaire de la liste, rangé dans l'ordre de la journée, montre son heure, une icône
d'action, l'action en clair (avec **Désactivée** s'il est coupé) et une phrase : *S'ouvrira à
08:00*, *Se fermera à 21:15*, *Ouvrira les ajours à 22:30*, *Se positionnera à 40 % à 12:00*, *Se positionnera sur Ma position à
07:00*, *Inclinera ses lames à 30 % à 13:30*, *Appliquera la scène à 07:30* ; pour un horaire au soleil, suivie de *· Lever* ou *· Coucher*
et du décalage.

| Geste | Effet |
|---|---|
| Clic sur un horaire | ouvre la [fenêtre de l'horaire](#trigger) |
| Corbeille d'un horaire | le retire de la liste, sans confirmation |
| `Ajouter un horaire` | ouvre la fenêtre de l'horaire, vierge |
| `Fermer` ou la croix | ferme la fenêtre ; s'il y a des modifications, **Modifications non enregistrées** propose `Quitter sans enregistrer` ou `Rester sur la page` |
| `Créer` / `Enregistrer` | envoie la programmation à l'appareil |

Le pied de la fenêtre rappelle le nombre d'horaires encore disponibles sur l'appareil (*18
horaire(s) restant(s)*) une fois la programmation enregistrée ; il suit les horaires ajoutés ou
retirés.

!!! note "Rien ne part avant l'enregistrement"

    Ajouter, régler ou retirer un horaire ne modifie que la fenêtre. L'appareil n'est touché
    qu'au clic sur `Créer` ou `Enregistrer` ; seuls les horaires modifiés sont alors réécrits.

### Enregistrer { #save }

L'enregistrement est refusé, avec un message, dans ces cas :

| Message | Cause |
|---|---|
| *Ajoutez au moins un horaire à cette programmation.* | la liste des horaires est vide |
| *Sélectionnez au moins un jour de la semaine.* | aucun jour coché |
| *Sélectionnez un équipement ou un groupe valide.* | aucune cible choisie |
| *Deux horaires sont réglés sur le même déclenchement (08:00). Modifiez l'un des deux avant d'enregistrer.* | deux horaires ont la même heure fixe, ou la même référence solaire avec le même décalage |
| *Limite maximale d'horaires atteinte. Supprimez un horaire avant d'en ajouter un nouveau.* | l'enregistrement porterait le total au-delà de 30 horaires |

Si la cible et les jours choisis sont déjà ceux d'une autre programmation, l'interface demande
**Réunir les deux programmations ?** — *Séjour a déjà une programmation sur ces jours. Les deux
n'en formeront plus qu'une seule, de 2 horaires.* — avec le bouton `Réunir`. Annuler laisse la fenêtre
ouverte, rien n'est envoyé.

Après un enregistrement réussi, la fenêtre se ferme sur *Ajouté avec succès* ou *Enregistré avec
succès*. Si l'appareil refuse une étape en cours de route, une partie des horaires peut être
déjà enregistrée : la liste est rechargée pour montrer l'état réel avant que l'erreur
s'affiche.

## La fenêtre de l'horaire { #trigger }

Elle s'ouvre par-dessus la fenêtre de programmation : **Nouvel horaire** ou **Modifier
l'horaire**, avec le nom de la programmation en sous-titre. Un nouvel horaire est préréglé à
**09:00**, heure fixe, `Ouvrir`, sans répétition, actif.

### Heure de déclenchement { #trigger-time }

| Réglage | Contenu |
|---|---|
| **Référence horaire** | `Heure fixe`, `Au lever du soleil` ou `Au coucher du soleil`. Sans position géographique, les deux derniers portent la mention *(non configuré)* |
| **Heure fixe** | l'heure, pour la référence **Heure fixe** seulement |
| **Décalage** | pour le lever ou le coucher : `Oui` / `Non`. À `Oui`, un curseur et un champ en minutes, de −720 à +720 (douze heures avant ou après) |

Pour une référence solaire, la fenêtre affiche l'heure du jour (*Lever du soleil aujourd'hui :
07:42*) puis, sous le décalage, la phrase qui en résulte et se met à jour en direct :

| Décalage | Phrase |
|---|---|
| nul | *Se déclenchera exactement au coucher du soleil, soit à 18:05.* |
| positif | *Se déclenchera 20 minute(s) après le coucher du soleil, soit à 18:25.* |
| négatif | *Se déclenchera 20 minute(s) avant le coucher du soleil, soit à 17:45.* |

Sans position géographique, ces lignes sont remplacées par l'avertissement *Position
géographique non configurée. Réglez-la dans Préférences › Langue & région pour utiliser le
lever/coucher du soleil.* L'horaire peut tout de même être enregistré, mais il ne se déclenchera
pas (voir [Sur l'appareil](index.md#controller)). Aux latitudes où le soleil ne se lève ou ne se couche pas
ce jour-là, la fenêtre l'indique : *Le soleil ne se lève ni ne se couche aujourd'hui à cette
latitude (nuit ou jour polaire).*

### Position { #position }

Six choix au plus, un seul actif à la fois :

| Choix | Action envoyée | Proposé |
|---|---|---|
| `Ouvrir` | position 0 % | sauf cas ci-dessous |
| `Fermer` | position 100 % | sauf cas ci-dessous |
| `Ajours` | position 99 % : le bas est posé, les petits trous entre les lames restent ouverts | si la cible gère les [ajours](../devices/calibration.md#slots) ; pour un groupe, dès qu'un membre les gère |
| `Personnalisée` | la **Position souhaitée**, de 0 à 100 % au curseur | sauf cas ci-dessous |
| `Inclinaison seule` | la **Position d'inclinaison cible** seule, hauteur inchangée | si la cible gère l'inclinaison |
| `Ma position` | la commande **My** : le moteur rejoint sa position favorite, telle qu'elle est mémorisée au moment du déclenchement. Un équipement seul déjà en mouvement est amené à la position favorite que l'appareil connaît ; s'il n'en connaît pas, il s'arrête | si le type de la cible a une position favorite |

![Fenêtre de l'horaire, choix Ajours](v3/img/plannings-horaire-ajours){ .on-glb }

Sur une cible à lames, le curseur **Position d'inclinaison cible** s'ajoute aussi à `Ouvrir`,
`Fermer` et `Personnalisée` : la position et l'inclinaison sont visées ensemble. Il disparaît
avec `Ma position`, qui gère sa propre inclinaison.

Les choix s'adaptent à la cible :

| Cible | Choix proposés |
|---|---|
| Équipement sans inclinaison | `Ouvrir`, `Fermer`, `Personnalisée`, `Ma position` |
| Volet dont le tassement est mesuré | les mêmes, plus `Ajours` |
| Équipement à lames | ceux d'un équipement sans inclinaison, plus `Inclinaison seule` |
| Équipement de type d'inclinaison **Inclinaison seule** | `Inclinaison seule` et `Ma position` |
| **Garage (1 bouton)**, **Portail 1 bouton** | `Ouvrir`, `Fermer`, `Personnalisée` (pas de position favorite) |
| **Interrupteur (1 bouton)** | un seul choix, `Actionner` |
| **Interrupteur (2 boutons)** | `Arrêt` et `Marche` |
| Groupe | `Ouvrir`, `Fermer`, `Personnalisée`, `Ma position` ; `Ajours` si au moins un membre gère les ajours ; `Inclinaison seule` si au moins un membre gère l'inclinaison |

Pour un groupe, un avertissement peut apparaître sous les choix :

- avec `Ajours`, si un membre ne les gère pas : *Les équipements du groupe sans ajours
  s'arrêteront à 99 %, presque fermés.*
- avec `Ma position`, si un membre n'a pas de position favorite : *Les équipements du groupe ne
  supportant pas la position MY (ex: portes de garage) ignoreront cette commande.*
- avec `Inclinaison seule`, si un membre ne gère pas l'inclinaison : *Les équipements du groupe
  ne gérant pas l'inclinaison ignoreront cette commande ; leur hauteur restera inchangée.*

Pour un [groupe appairé](../groups/index.md#principle), `Ouvrir`, `Fermer` et `Ma position` partent
en une seule commande, sauf pour certains équipements ; une position `Personnalisée` est envoyée à
chaque membre, qui rejoint la cible de son côté. Pour un
[groupe libre](../groups/index.md#free), chaque membre reçoit toujours sa propre commande. Avec
`Ma position`, ceux qui sont en mouvement à ce moment-là finissent leur course.

### Une scène pour cible { #scene }

![Fenêtre de l'horaire d'une programmation qui vise une scène](v3/img/plannings-horaire-scene){ .on-glb }

Quand la cible est une scène, la section **Position** et **Répéter commandes** disparaissent :
*Chaque équipement va à la position réglée dans la scène. La répétition des commandes ne
s'applique pas à une scène.* L'horaire n'a donc qu'un moment, et l'interrupteur **Horaire**.
L'action s'affiche **Appliquer la scène**.

Pour changer ce que fait l'horaire, modifiez la scène elle-même : l'horaire lance toujours sa
version enregistrée au moment du déclenchement.

### Options { #options }

| Réglage | Contenu |
|---|---|
| **Répéter commandes** | `Aucune répétition`, ou de `1 fois` à `10 fois` : renvois de fiabilité après le déclenchement (voir [Sur l'appareil](index.md#controller)). Absent pour un **Interrupteur (1 bouton)** : chaque renvoi le basculerait de nouveau |
| **Horaire** | `Oui` / `Non` — *Désactivé, l'horaire reste dans la programmation mais ne se déclenche plus.* |

`Confirmer` reporte l'horaire dans la fenêtre de programmation (rien n'est encore envoyé à
l'appareil) ; il est refusé si un autre horaire de la programmation a le même déclenchement
(*Deux horaires sont réglés sur le même déclenchement…*). `Annuler` referme sans rien reporter,
après confirmation s'il y avait des modifications.

## Pages liées { #related }

* [Plannings](index.md)
* [Modifier une programmation](edit.md)
* [Scènes](../scenes/index.md)
* [Préférences › Position géographique](../../controller/preferences/index.md#position)
