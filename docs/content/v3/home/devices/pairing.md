# Appairage et sens de rotation

L'appairage **enregistre l'adresse d'ESPSomfy-RTS dans la mémoire du moteur**, comme on y ajoute
une nouvelle télécommande. C'est la première étape de la [mise en service](create.md) ;
elle se refait à tout moment depuis la ligne **Appairage** de l'onglet
[Réglages](edit.md#setup) de la fiche.

!!! important "Le va-et-vient est le seul retour du moteur"

    Les moteurs RTS ne renvoient aucune confirmation. Le seul signe qu'une opération a réussi est
    un **bref va-et-vient** de l'équipement.

## Appairer { #pair }

Dans l'assistant, l'étape **Appairage du moteur** tient en deux tuiles : *Le moteur n'obéit
qu'aux télécommandes qu'il connaît. On va lui apprendre à reconnaître ESPSomfy-RTS en deux temps :
d'abord en ouvrant sa mémoire, puis depuis cet écran.* Depuis la fiche, la fenêtre **Appairage**
suit les mêmes deux étapes, l'une après l'autre.

1. **Ouvrir la mémoire du moteur.** Sur la télécommande que vous venez d'utiliser à la création, ou
   sur une télécommande qui pilote déjà cet équipement, maintenez la touche **Prog** (souvent au
   dos) jusqu'à ce que l'équipement fasse un bref va-et-vient. *Le moteur passe alors en mode
   programmation pendant environ 2 minutes, le standard RTS : prenez votre temps.* Puis `Il a fait
   un va-et-vient`.
2. **Appairer depuis cet écran.** *Maintenez le bouton Prog ci-dessous environ une seconde :
   l'équipement doit refaire un va-et-vient.* Le bouton se maintient enfoncé, comme sur une vraie
   télécommande. L'assistant demande alors **Qu'a fait l'équipement ?** : `Il a fait un
   va-et-vient` ou `Rien`.

Si l'équipement ne bouge pas : *Pas de panique : la mémoire s'est peut-être refermée, ou l'appui
était trop court. Maintenez Prog un peu plus longtemps. Toujours rien ? Rouvrez la mémoire avec
votre télécommande, puis recommencez.* `Réessayer Prog` ou `Rouvrir la mémoire`.

### Porte de garage, portail, interrupteur { #per-manual }

Ces équipements ne répondent pas toujours par un va-et-vient : l'assistant s'en remet à leur
notice. Pour un interrupteur, il parle du **récepteur** plutôt que du moteur (**Appairage du
récepteur**).

1. *Ouvrez sa mémoire comme l'indique sa notice : selon les modèles, avec la touche Prog d'une
   télécommande qui le pilote déjà, ou avec un bouton sur l'équipement lui-même.* *Elle reste en
   général ouverte 2 minutes : sa notice donne la durée exacte.* Puis `La mémoire est ouverte`.
2. *Maintenez le bouton Prog ci-dessous environ une seconde. L'équipement confirme comme
   l'indique sa notice.* **L'équipement a-t-il confirmé ?** `Il a confirmé` ou `Rien`.

Un équipement relié par relais (`IO-Relay`, `IO_Remote`) n'a pas de radio : il n'a pas d'étape
d'appairage.

![Fenêtre Appairage, ouverte depuis la fiche](v3/img/equipements-tache-appairage){ .on-glb }

!!! warning "Un seul va-et-vient à chaque fois"

    L'appairage et le désappairage passent par la **même commande**. Si l'équipement fait plus d'un
    va-et-vient, vous venez peut-être de retirer l'adresse au lieu de l'ajouter. Et ne répondez pas
    `Il a fait un va-et-vient` s'il n'a pas bougé : il faudrait ensuite désappairer pour repartir
    proprement.

!!! tip "La distance est rarement en cause"

    Si l'appairage échoue, c'est le plus souvent que la mémoire du moteur s'est refermée trop vite,
    pas que l'appareil est trop loin.

## Désappairer { #unpair }

Sur un équipement appairé, la fenêtre **Appairage** s'ouvre sur **Appairage fait** : *Appairé : le
moteur reconnaît ESPSomfy-RTS.* — *Refaites l'appairage si l'équipement ne répond plus ;
désappairez-le avant de le retirer ou de le donner.* Elle propose `Refaire l'appairage` et
`Désappairer`.

**Désappairage** suit le même geste : *Le moteur oublie l'adresse d'ESPSomfy-RTS ; les autres
télécommandes restent appairées.*

1. Ouvrez la mémoire du moteur avec une télécommande appairée (**Prog** jusqu'au va-et-vient), puis
   `Il a fait un va-et-vient`.
2. **Envoyer le désappairage** : `Prog`, puis `Il a fait un va-et-vient`.

L'équipement repasse *Non appairé*, et la ligne **Appairage** de la fiche redevient à faire.

## Mode expert { #expert-mode }

Le menu ⋮ de la fenêtre (ou de la colonne de l'assistant) bascule entre `Mode guidé` et `Mode
expert`. En mode expert, la fenêtre ne garde que deux boutons : `Prog` et `Il a refait un
va-et-vient` (*Le second va-et-vient est le seul retour du moteur : ce bouton l'enregistre.*). *Prog
envoyé* confirme chaque appui. Le choix est retenu par le navigateur.

## Sens de rotation { #direction }

Juste après l'appairage, l'étape **Sens de rotation** vérifie que l'équipement part dans le bon
sens. *Si l'équipement part dans le mauvais sens, inutile de le réappairer : « L'inverse » corrige
le sens, et il se change à tout moment depuis sa fiche.*

1. *Appuyez sur **Monter** et regardez l'équipement.* (`Ouvrir` pour une porte ou un rideau,
   `Replier` pour un store banne.) `■ Arrêter` l'arrête.
2. **Qu'a fait l'équipement ?** `Il est monté` (ou `Il s'est ouvert`, `Il s'est replié`) termine
   l'étape. `L'inverse` inverse les commandes, les enregistre aussitôt, et fait refaire le test :
   *Les commandes ont été inversées. Vérifions que c'est bon maintenant.*
3. `Rien` : *L'équipement n'a pas réagi : l'appairage n'a probablement pas pris.* `Retester`, ou
   `Refaire l'appairage`.

La ligne affiche ensuite **Sens normal** ou **Sens inversé**. Rouverte depuis la fiche, l'étape
propose `Inverser le sens` et `Retester`. Le même réglage existe dans l'onglet Réglages, ligne
**Commandes inversées**.

Pour un store vénitien à orientation seule, l'étape s'appelle **Sens des lames** : on teste
`Ouvrir les lames`, et la réponse est `Les lames se sont ouvertes`.

### Test de commande { #command-test }

Une porte ou un portail à une touche, et un interrupteur, n'ont pas de sens : l'étape devient un
**Test de commande**. *Appuyez sur le bouton et regardez l'équipement.* Le bouton s'appelle
`Actionner`, ou, pour un interrupteur, selon ce qu'il commande : `Mettre en marche`, `Allumer`,
`Ouvrir`, `Activer`. Puis `Rien ne s'est passé`, ou `Il a réagi` (`C'est allumé`…). La ligne
affiche ensuite **répond**.

## Pages liées { #related }

* [Créer un équipement](create.md)
* [Modifier un équipement](edit.md)
* [Télécommande virtuelle](../../dashboard/virtual-remote.md) : sa touche **Prog** sert aussi à appairer
* [Groupes](../groups/edit.md#link) : appairer un équipement à un groupe
