# Modifier une programmation

Un clic sur la tuile d'une programmation, dans la [liste des plannings](index.md#list) ou dans
l'onglet **Plannings** d'une fiche (voir [Ailleurs dans l'interface](index.md#elsewhere)), l'ouvre
dans la même fenêtre que la création : titre **Modifier la programmation** (*Ajustez les
paramètres de cette programmation.*), bouton `Enregistrer` au lieu de `Créer`.

![Fenêtre Modifier la programmation](v3/img/plannings-modifier){ .on-glb }

## Ce qui se modifie { #fields }

Tout ce qui se règle à la création : cible, nom, jours, et la liste des horaires. Chaque champ
est décrit dans [La fenêtre de programmation](create.md#schedule-window), chaque horaire dans
[La fenêtre de l'horaire](create.md#trigger).

| Geste | Effet |
|---|---|
| Clic sur un horaire | ouvre **Modifier l'horaire**, avec le nom de la programmation en sous-titre |
| Corbeille d'un horaire | le retire de la liste, sans confirmation ; il n'est supprimé de l'appareil qu'à l'enregistrement |
| `Ajouter un horaire` | ajoute un horaire, préréglé à 09:00 |
| Interrupteur `Oui` / `Non` des **Horaires** | active ou désactive tous les horaires d'un coup |

Ouverte depuis une fiche ou une fenêtre de commande, la fenêtre affiche la cible sans permettre
d'en changer.

Pour suspendre ou supprimer toute la programmation, sans ouvrir la fenêtre, le menu ⋮ de sa tuile
propose `Pause`, `Reprendre` et `Supprimer` (voir [La tuile d'une
programmation](index.md#tile)).

## Enregistrer { #save }

`Enregistrer` applique les mêmes contrôles qu'à la création (voir
[Enregistrer](create.md#save)) et n'envoie à l'appareil que ce qui a changé :

| Horaire | Ce qui part |
|---|---|
| retiré de la liste | une suppression |
| ajouté | une création |
| modifié, ou dont la programmation a changé de nom, de cible ou de jours | une réécriture |
| inchangé | rien |

Si rien n'a changé, la fenêtre se ferme sans rien envoyer. Après un enregistrement réussi, elle
se ferme sur *Enregistré avec succès*.

La limite de 30 horaires se compte sans les horaires actuels de la programmation : en passer une
de 2 à 3 horaires demande une seule place libre.

### Changer la cible ou les jours { #merge }

Une programmation est l'ensemble des horaires qui partagent une cible et des jours. En donner à
une programmation la cible et les jours d'une autre les réunit : l'interface demande d'abord
**Réunir les deux programmations ?** — *Séjour a déjà une programmation sur ces jours. Les deux
n'en formeront plus qu'une seule, de 4 horaires.* — avec le bouton `Réunir`. Annuler laisse la
fenêtre ouverte, rien n'est envoyé.

## Fermer sans enregistrer { #close }

`Fermer` ou la croix ferment la fenêtre ; s'il y a des modifications, **Modifications non
enregistrées** propose `Quitter sans enregistrer` ou `Rester sur la page`. Rien n'a alors été
envoyé à l'appareil.

## Pages liées { #related }

* [Plannings](index.md)
* [Créer une programmation](create.md)
