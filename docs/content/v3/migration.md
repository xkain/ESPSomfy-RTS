---
title: Passer de la v2 à la v3
---

# Passer de la v2 à la v3

Vous avez un appareil en **v2.x** et vous voulez passer à la **v3.x**&nbsp;? Le
chemin tient en trois temps&nbsp;: **sauvegarder, flasher, restaurer**. Votre
installation, codes tournants compris, se retrouve intacte.

## Pourquoi migrer { #why }

La v3 apporte une interface repensée, simplifiée et avec bon nombre de fonctionnalités en plus. Le
firmware a aussi beaucoup évolué, vous apportant un gain significatif de performance. Ce qu'elle
ajoute :

- **Les plannings** : l'appareil fait bouger seul ses équipements et ses groupes, sans domotique,
  à heure fixe ou au lever et au coucher du soleil, avec plusieurs horaires par planning.
  → [Plannings](home/schedules/index.md)
- **Les scènes** : plusieurs équipements, chacun à sa position, en une seule commande.
  → [Scènes](home/scenes/index.md)
- **Une interface repensée** : un tableau de bord de cartes, des commandes pour toute la maison ou
  une pièce, une page Habitation qui réunit pièces, groupes et équipements, et une télécommande
  virtuelle dessinée comme une vraie.
  → [Tableau de bord](dashboard/index.md) · [Habitation](home/index.md) ·
  [Télécommande virtuelle](dashboard/virtual-remote.md)
- **Quatorze langues** au lieu de quatre.
  → [Gérer les langues](controller/preferences/languages.md)
- **Un firmware de secours** : il installe les mises à jour et remet à zéro, élément par élément,
  même quand le firmware principal ne démarre plus.
  → [Firmware de secours](controller/system/rescue-firmware.md)
- **Des mises à jour depuis le navigateur**, vérifiées avant d'être écrites et confirmées après
  60 secondes de bon fonctionnement. Toute version v3 reste installable.
  → [Mises à jour](controller/system/updates.md)
- **Les contacts secs deviennent des interrupteurs** : Marche/Arrêt au lieu d'un pourcentage, et
  un mode impulsion.
  → [Les types d'équipements](home/devices/create.md#types)
- **Les télécommandes écoutées** : les appuis des télécommandes Somfy non appairées sont transmis
  à Home Assistant.
  → [Déclencheurs](home-automation/triggers.md)
- **Le dépannage dans l'interface** : la sortie série du firmware, le dernier plantage et un
  redémarrage préventif.
  → [Dépannage](controller/system/index.md#troubleshoot)
- **L'ESP32-C6** rejoint les cartes prises en charge.
  → [Composants](../hardware/components.md)
- **Home Assistant** : l'intégration accepte la v2 comme la v3 ; avec la v3, elle ajoute les
  scènes, les plannings, la commande de toute la maison et les télécommandes écoutées.
  → [Firmware v2 ou v3](../home-assistant/index.md#v2-or-v3)

## Ce qu'il faut savoir avant { #before }

!!! warning "Ce n'est pas une mise à jour en un clic"

    Ce changement de version majeure n'est **pas** proposé par la page
    [Mises à jour du firmware](controller/system/updates.md)&nbsp;: la structure des
    partitions a changé entre les deux. La migration passe par un **flash USB
    complet**, avec l'[Installateur web](../tools/web-installer.md), qui
    **efface toute la mémoire** de l'appareil. D'où la sauvegarde d'abord.

Il vous faut&nbsp;:

- l'appareil **branché en USB** à un ordinateur, avec le pilote de son
  convertisseur USB-série (CP2102 ou CH340 selon la carte)&nbsp;;
- un navigateur compatible, comme pour l'Installateur web.

## 1. Sauvegarder (avant tout) { #backup }

Dans l'interface v2, page [Firmware](../v2/configuration/firmware.md#backup-restore),
le bouton `Sauvegarder` produit un fichier `.backup`. Gardez-le précieusement&nbsp;: il contient
vos équipements, groupes, pièces, répéteurs et réglages, **et les codes tournants**, sans
lesquels vos moteurs cesseraient de répondre.

!!! tip "Une sauvegarde v2 se restaure en v3"

    Vos sauvegardes v2 sont compatibles avec la v3, y compris celles du firmware d'origine de
    rstrouse (à partir de la v2.4.6).

!!! danger "Notez ce qui n'est jamais sauvegardé"

    Le **nom et le mot de passe du Wi-Fi**, l'**identifiant et le mot de passe MQTT**, et le
    **code PIN ou le mot de passe** de l'interface ne sont **jamais inclus** dans une
    sauvegarde. Notez-les avant de flasher&nbsp;: il faudra les ressaisir.

## 2. Flasher la v3 { #flash }

Suivez la page de l'[Installateur web](../tools/web-installer.md)&nbsp;:
connexion de la carte, choix de la version, écriture. Deux points à retenir&nbsp;:

- l'installation commence par un **effacement complet** de la mémoire&nbsp;;
- sur le **boîtier Wi-Fi & Ethernet**, maintenez le bouton poussoir sous le
  boîtier enfoncé jusqu'au début de l'effacement (le détail est sur la page de
  l'installateur).

Si l'installateur ne fonctionne pas pour vous, l'[installateur de
secours](../tools/esphome-installer.md) écrit la même image avec un outil tiers.

À la fin, l'appareil redémarre. N'ayant plus d'identifiants Wi-Fi, il ouvre son
**point d'accès de secours** : connectez-vous-y pour lancer l'assistant de
premier démarrage (voir [Assistant de connexion](controller/network/connection-wizard.md)).

## 3. Restaurer la sauvegarde { #restore }

Le plus simple est de restaurer dès l'assistant de premier démarrage&nbsp;: son lien
`Restaurer une sauvegarde` ouvre la restauration réglée pour tout reprendre sauf le réseau, que
l'assistant vient de régler. Plus tard, la même fenêtre s'ouvre depuis la page **Système**,
onglet **Sauvegarde**, bouton `Restaurer une sauvegarde`. Le détail des lignes est sur la page
[Restaurer le système](controller/system/restore.md).

- Une sauvegarde v2 est marquée `Ancien format`&nbsp;: la fenêtre n'en montre pas le contenu,
  c'est l'appareil qui la lit.
- Mettez à `Oui` ce que vous voulez retrouver&nbsp;: équipements, MQTT, radio…
- L'appareil **redémarre** une fois les parties choisies appliquées.
- **Ressaisissez ensuite** l'identifiant et le mot de passe MQTT, et réactivez la sécurité de
  l'interface si vous l'utilisiez. Si votre code PIN v2 contenait des lettres, choisissez-en un
  en chiffres&nbsp;: la v3 n'accepte que des chiffres.

!!! note "Sauvegarde antérieure à la v2.5.0"

    Les réglages de broches radio d'un fichier plus ancien ne sont pas
    restaurés correctement&nbsp;: vérifiez-les dans
    [Configurer la radio](controller/radio/index.md).

## Après la migration { #after }

- **Vérifiez vos équipements** dans l'interface&nbsp;: positions, noms, etc.
- Si vous utilisez **Home Assistant**, consultez la page de l'
  [intégration dédiée](../home-assistant/index.md) et son
  [installation par le Marketplace (anciennement HACS)](../home-assistant/installation.md#marketplace).
- En cas de souci, [l'aide](../help/index.md) rassemble les pages de diagnostic.

La [documentation v2.x](../v2/index.md) reste disponible tant que vous avez des
appareils en v2.
