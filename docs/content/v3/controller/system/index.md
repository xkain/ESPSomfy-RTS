# Système

La page **Appareil › Système** dit quelle version du firmware tourne sur l'appareil et dans quel
état il se trouve, et rassemble tout ce qui sert à l'entretenir : mise à jour, sauvegarde,
dépannage. Elle se lit en cinq onglets.

## Le bandeau { #banner }

Le bandeau, à gauche sur ordinateur et en haut de la page sur tablette et téléphone, reste
affiché quel que soit l'onglet. Son titre dit où en est la mise à jour ; la ligne en dessous
rappelle la version installée et le canal (par exemple *v3.0.0 · Stable*).

| Titre | Signifie |
|---|---|
| **À jour** | aucune version plus récente n'est publiée |
| **Mise à jour disponible** | une version plus récente est publiée : voir l'onglet [Mises à jour](#update) |
| **Vérification désactivée** | la vérification automatique est coupée ; l'icône passe au gris |
| **Impossible de vérifier** | le navigateur n'atteint pas la liste des versions publiées ; l'icône passe à l'orange |

Le bouton `Vérifier maintenant` relance la recherche. Sur tablette et téléphone, il n'est plus
dans le bandeau : celui de la tuile **Version installée** fait la même chose.

Les détails donnent le canal, la durée de fonctionnement, la raison du dernier redémarrage, la
mémoire libre et la version du [firmware de secours](rescue-firmware.md) : affichés directement
sur ordinateur, derrière **Détails** sur tablette.

Sur téléphone, le bandeau ne garde qu'une ligne de résumé : son menu ⋮ propose **Détails**, qui
ouvre ces informations dans un panneau, et **Aide sur cette page**.

## Mises à jour { #update }

![Système, onglet Mises à jour](v3/img/systeme-update){ .on-glb }

Un encadré **Bon à savoir** rappelle d'abord de faire une [sauvegarde](#backup) avant toute mise à
jour ou restauration.

| Tuile | Ce qu'elle montre ou permet |
|---|---|
| **Version installée** | Le numéro de version, l'état (*Votre système est à jour*, *Mise à jour disponible*…), l'heure de la dernière vérification et la version du **firmware de secours**. Quand une version est disponible, la tuile affiche la version proposée, un lien vers ses **notes de version** et un bouton pour l'installer. La ligne **Choisir une autre version** permet de réinstaller, de revenir en arrière ou de passer en version de développement. |
| **Vérification automatique** | **Me prévenir des mises à jour** : `Oui` / `Non`. La vérification a lieu à chaque ouverture de l'interface ; rien n'est installé sans votre accord. |
| **Canal** | **Version stable** (une version publiée) ou **Version de développement** (construite à chaque modification du code, sans être éprouvée). |
| **Installation manuelle** | Sans passer par Internet, avec un fichier téléchargé au préalable. **Installer depuis un fichier** envoie une image `.bin` faite pour votre carte (son nom est rappelé sous le bouton). **Redémarrer sur le firmware de secours** demande confirmation, puis redémarre l'appareil sur ce firmware minimal, qui sert à installer un fichier ou à réinitialiser des réglages. |

C'est **votre navigateur**, et non l'appareil, qui va chercher les versions publiées : c'est lui qui
doit avoir accès à Internet.

Chaque mise à jour, en ligne ou par fichier, passe par le [firmware de secours](rescue-firmware.md) :
l'appareil y redémarre, reçoit l'image, puis revient sur le nouveau firmware. Votre configuration
n'est pas touchée.

Pour aller plus loin : [Mises à jour du firmware](updates.md) et
[Firmware de secours](rescue-firmware.md).

## Sauvegarde { #backup }

![Système, onglet Sauvegarde](v3/img/systeme-backup){ .on-glb }

| Tuile | Ce qu'elle montre ou permet |
|---|---|
| **Sauvegarde** | `Sauvegarder` télécharge un fichier `.backup` avec toute la configuration de l'appareil. La tuile énumère ce qu'il contient (équipements, groupes et pièces, plannings, répéteurs, télécommandes écoutées, paramètres système, réseau, MQTT et radio) et ce qu'il ne contient jamais. |
| **Restauration** | `Restaurer une sauvegarde` réinstalle tout ou partie d'un fichier `.backup`, celui de cet appareil ou celui d'un ancien appareil qu'il remplace. Avant l'envoi, la fenêtre montre ce que contient le fichier et ce qu'il remplacera. Les sauvegardes v3 et les anciennes sauvegardes v2 (v2.4.6 et suivantes) sont acceptées. |
| **Remise à zéro** | `Remettre à zéro` efface la configuration pour repartir comme un appareil neuf. La connexion réseau et la radio peuvent être gardées. |

Ne figurent **jamais** dans une sauvegarde : le nom et le mot de passe du Wi-Fi, l'identifiant et le
mot de passe MQTT, le code PIN ou le mot de passe de l'interface, les packs de langue. Ils restent
ceux de l'appareil sur lequel vous restaurez.

!!! warning "Ne publiez jamais un fichier de sauvegarde"

    Il ne contient aucun mot de passe, mais il contient les adresses radio et les codes tournants
    de vos équipements. Ne le joignez pas à un message de forum ni à une demande d'aide.

La remise à zéro ouvre une fenêtre qui liste ce qui sera effacé : les équipements, groupes, pièces,
plannings et télécommandes liées ; les réglages, la sécurité (PIN, mot de passe, jeton d'API) et
MQTT ; les langues et modèles de télécommande téléchargés ; l'appairage avec les moteurs, qui ne répondront plus tant qu'ils ne
sont pas appairés à nouveau ou qu'une sauvegarde n'est pas restaurée. Elle propose une sauvegarde,
puis deux boutons, actifs une fois la case de confirmation cochée :

* `Garder réseau et radio` : l'appareil redémarre et revient sur votre réseau, sous le même nom
    d'hôte ;
* `Tout effacer` : l'appareil redémarre sur son point d'accès de secours.

![Panneau Remettre l'appareil à zéro](v3/img/systeme-fen-remise-a-zero){ .on-glb }

!!! danger "Rien ne pourra être annulé"

    Seule une sauvegarde faite avant permet de revenir en arrière.

Pour aller plus loin : [Restaurer le système](restore.md) et
[Anatomie du fichier de sauvegarde](backup-anatomy.md).

## État du système { #status }

![Système, onglet État du système](v3/img/systeme-status){ .on-glb }

| Tuile | Ce qu'elle montre ou permet |
|---|---|
| **Matériel** | La puce, le processeur et le profil matériel (voir ci-dessous). Le bouton **Témoin LED de statut** règle le voyant d'état de la carte : voir [Témoin LED de statut](status-led.md). |
| **Fonctionnement** | Depuis combien de temps l'appareil tourne, depuis combien de temps sa connexion réseau (Wi-Fi ou Ethernet) est établie, et la raison du dernier redémarrage. Les deux durées peuvent différer : une reconnexion réseau ne redémarre pas l'appareil. |
| **Mémoire Vive (RAM)** | La mémoire libre, avec le plus bas observé depuis le démarrage et le plus grand bloc d'un seul tenant. Ce dernier compte plus que le total pour la stabilité : une mémoire morcelée peut refuser une grosse demande même avec beaucoup de libre. |
| **Mémoire Flash** | La part occupée du système de fichiers (packs de langue, sauvegarde interne), puis la taille et la vitesse de la puce flash. |
| **Espace des firmwares** | La part occupée de la partition qui reçoit le firmware, c'est-à-dire la marge qui reste pour les versions à venir. En dessous, la même mesure pour le **firmware de secours**. S'il est marqué *Absent ou invalide*, le bouton `Réinstaller` le remet en place depuis les versions publiées : sans lui, ni les mises à jour ni les trois coupures d'alimentation ne fonctionnent. |
| **Redémarrage préventif** | Redémarre l'appareil de lui-même pour lui rendre toute sa mémoire : **Déclenchement** `Jamais`, `À heure fixe` ou `Mémoire basse`. Voir [ci-dessous](#preventive-restart). |

### Redémarrage préventif { #preventive-restart }

Un changement fait apparaître la barre d'enregistrement en bas de l'écran : rien ne part vers
l'appareil avant `Enregistrer`, et `Annuler` remet ses valeurs. Le redémarrage attend un moment
calme : aucun équipement en mouvement, aucune commande radio en attente, aucune écriture de
fichier ni installation en cours.

| Déclenchement | Ce que l'écran ne dit pas |
|---|---|
| `À heure fixe` | L'**Heure** est celle de l'appareil, dans le fuseau choisi dans les [Préférences](../preferences/index.md). Sans heure connue (serveur de temps injoignable), rien ne se déclenche. La **Fréquence** se compte depuis le dernier démarrage, pas au calendrier : avec `Tous les 3 jours` et 03:30, un appareil redémarré un lundi soir le sera le jeudi à 03:30. Si aucun moment calme ne se présente dans l'heure qui suit, ce créneau est sauté. |
| `Mémoire basse` | Le seuil va de 12 à 40 Ko (16 par défaut). Après un redémarrage préventif pour mémoire basse, l'appareil attend 6 heures avant de surveiller à nouveau : il ne redémarre pas en boucle si la mémoire reste basse. |

**Prochain** (heure fixe seulement) n'est qu'un affichage, calculé par le navigateur dans son
propre fuseau : il peut se tromper d'heure si le navigateur n'est pas dans le même fuseau que
l'appareil. Le redémarrage, lui, est décidé par l'appareil, que l'interface soit ouverte ou non. **Dernier préventif** donne la
date, la cause et, pour la mémoire basse, le plus grand bloc au moment du redémarrage ; il est
oublié à la prochaine coupure d'alimentation. Un redémarrage préventif s'affiche aussi comme
raison du dernier redémarrage.

### Profil matériel { #hardware-profile }

| Profil | Signifie |
|---|---|
| **Générique** | N'importe quelle carte ESP32 qui n'est pas un [boîtier officiel](../../../boitiers/fiche-v3.md). Radio, LED et sorties se configurent à la main (voir [Radio](../radio/index.md)). C'est le cas de la grande majorité des installations. |
| **BOX Édition Wi-Fi** | Un boîtier officiel, variante Wi-Fi seul : radio et LED sont câblées et déjà reconnues. |
| **BOX Édition Ethernet & Wi-Fi** | La même chose, avec port Ethernet et repli Wi-Fi. |

!!! note "Note"

    Le profil n'est **pas un réglage** : il dépend du firmware installé, chaque boîtier ayant son
    propre fichier. Si vous ne possédez pas l'un de ces boîtiers, n'installez pas leurs firmwares.

### Raison du dernier redémarrage { #restart-reason }

| Raison affichée | Signifie |
|---|---|
| Coupure d'alimentation | démarrage normal après une mise sous tension |
| Bouton de réinitialisation | le bouton RESET de la carte a été pressé |
| Redémarrage demandé (interface ou mise à jour) | redémarrage volontaire |
| Redémarrage préventif (heure fixe) ou (mémoire basse) | le [redémarrage préventif](#preventive-restart) s'est déclenché |
| Erreur interne | le firmware a rencontré une exception et a redémarré pour s'en protéger |
| Redémarrage de sécurité, seul ou suivi de *(interruptions)* ou *(tâche bloquée)* | le chien de garde (watchdog) est intervenu : une partie du code est restée bloquée trop longtemps |
| Sortie de veille | réveil après une mise en veille profonde |
| Tension d'alimentation insuffisante | l'alimentation était trop faible ou instable |
| Cause inconnue | la puce n'a pas enregistré de raison |

Les quatre premières sont normales. Pour les autres, l'onglet [Dépannage](#troubleshoot) montre le
journal du firmware et, après une erreur interne, la trace du dernier plantage.

## Dépannage { #troubleshoot }

![Système, onglet Dépannage](v3/img/systeme-troubleshoot){ .on-glb }

| Tuile | Ce qu'elle montre ou permet |
|---|---|
| **Journal du firmware** | Les derniers messages de l'appareil, les mêmes que sur son port série : de quoi comprendre un échec sans câble USB. **Logs de debug** (`Oui` / `Non`) rend le journal détaillé (trames radio envoyées, requêtes réseau…), ainsi que la console du navigateur ; à n'activer que pour un dépannage, car l'appareil en est légèrement ralenti. `Pause` fige le défilement, `Copier` et `Télécharger` récupèrent le journal. |
| **Dernier plantage** | *Aucun plantage enregistré*, ou bien la trace laissée par le dernier plantage : la tâche en cours, l'adresse où le firmware s'est arrêté, et si c'était cette version ou une autre. La trace est gardée jusqu'à ce que vous l'effaciez ; `Copier`, `Télécharger` et `Effacer` sont sous la trace. |
| **Navigateur** | **Recharger l'interface** recharge la page dans ce navigateur, si un défaut d'affichage persiste après une mise à jour. Les réglages de l'appareil ne changent pas. |

Le journal ne garde que les messages les plus récents : les plus anciens s'effacent, et tout repart
de zéro au redémarrage. Avec les logs de debug, ils défilent bien plus vite. Une ligne
*messages effacés avant d'avoir pu être lus* signale un trou, une ligne *l'appareil a redémarré*
un redémarrage pendant la lecture.

!!! tip "Signaler un plantage"

    Joignez la trace du dernier plantage (`Copier`) à votre signalement sur GitHub (onglet
    [À propos](#about)) : elle dit où le firmware s'est arrêté.

Si l'interface ne répond plus du tout, ou si le firmware lui-même ne démarre plus, voir le
[firmware de secours](rescue-firmware.md#three-power-cuts) (trois coupures d'alimentation).

## À propos { #about }

![Système, onglet À propos](v3/img/systeme-about){ .on-glb }

| Tuile | Ce qu'elle montre ou permet |
|---|---|
| **Aide** | **Documentation** ouvre le guide. **Signaler un problème** ouvre un rapport de bug pré-rempli sur GitHub ; l'infobulle `?` rappelle que les tickets sont réservés aux vrais bugs du firmware et propose de poser plutôt une question dans les Discussions GitHub (voir aussi [Aide](../../../help/index.md)). |
| **Crédits du projet** | Les auteurs, le copyright et la licence. |
| **Contributeurs du projet** | Celles et ceux qui ont apporté du code, des traductions, des tests ou des signalements. Un clic sur un nom ouvre son profil GitHub. |

Les crédits s'affichent **dans cet ordre** :

1. **rstrouse**, *auteur du projet d'origine* : Robert Strouse a créé ESPSomfy-RTS, sa radio et
    son protocole. Cette version repose sur son travail : **un grand merci à lui**.
2. **xkain**, *auteur de cette version* : l'interface et la refonte du cœur du firmware.

Cette version est fournie **sans aucune garantie** et peut être redistribuée et modifiée selon les
conditions de l'AGPL-3.0.

!!! important "Ces deux crédits sont intangibles"

    Les noms de **rstrouse** (en premier) et de **xkain** (en second) doivent **toujours**
    figurer dans les crédits de l'interface, **avec les mêmes intitulés, le même rang et dans le
    même ordre**. C'est une condition de la licence (clause additionnelle de la section 7(b)
    de l'AGPL-3.0) : qui redistribue ce projet, ou une œuvre qui en dérive, ne peut ni les
    retirer, ni les renommer, ni changer leur ordre, ni les rétrograder. Il peut en revanche
    **ajouter son propre nom**, pour ses propres modifications, dans une entrée supplémentaire.

## Pages liées { #related }

* [Mises à jour du firmware](updates.md)
* [Firmware de secours](rescue-firmware.md)
* [Témoin LED de statut](status-led.md)
* [Restaurer le système](restore.md)
* [Anatomie du fichier de sauvegarde](backup-anatomy.md)
