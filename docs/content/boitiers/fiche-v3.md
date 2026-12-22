---
title: Notice v3.x
---

# Notice des boîtiers officiels (v3.x)

## À qui s'adresse cette page ?

**Utilisateurs ciblés :** Cette page d'aide s'adresse **exclusivement** aux personnes ayant acheté l'un de [mes boîtiers officiels](https://www.leboncoin.fr/profile/77a39e2a-ddb5-44c8-828a-954652c46ee7) pré-assemblés.

Les caractéristiques des deux éditions, leurs photos et le choix de l'alimentation sont
sur la page [Boîtiers officiels](index.md). Votre boîtier arrive préconfiguré et testé :
au premier démarrage, il ne reste que le réseau, puis la
[configuration de vos équipements](../v3/home/devices/index.md).

La suite de la page présente d'abord l'[édition Wi-Fi](#wifi-edition), puis l'[édition
Ethernet & Wi-Fi](#ethernet-edition), et enfin ce qui vaut pour les deux.

## Édition Wi-Fi { #wifi-edition }

### Mise en service

Au premier démarrage, l'assistant de connexion ouvre directement les réglages Wi-Fi : votre
boîtier n'a pas de prise Ethernet, il n'y a pas de mode à choisir.

### Matériel { #wifi-hardware }

La tuile **Matériel** de la page **Système**, onglet **État du système**, affiche le profil
**BOX Édition Wi-Fi** : le firmware a reconnu votre boîtier et son câblage.

![Tuile Matériel de l'édition Wi-Fi](v3/img/notice-hardware-box-wifi){ .on-glb }

La radio étant câblée d'usine, l'onglet **Matériel** de la page
[Radio](../v3/controller/radio/index.md#hardware) n'apparaît pas. Pour information, voici les
broches (GPIO) de l'ESP32 D1 Mini qu'il montrerait :

| Module radio (CC1101) | Rôle | Broche |
|---|---|---|
| **SCK** | horloge de la liaison SPI | GPIO18 |
| **MOSI** | données de l'ESP32 vers le module | GPIO23 |
| **MISO** | données du module vers l'ESP32 | GPIO19 |
| **CSN** | sélection du module | GPIO5 |
| **TX** (GDO0) | émission | GPIO21 |
| **RX** (GDO2) | réception | GPIO22 |
| **Voyant d'état** | bleu | GPIO2 |

## Édition Ethernet & Wi-Fi { #ethernet-edition }

### Mise en service

Au premier démarrage, l'assistant de connexion propose un choix entre deux modes : **Wi-Fi**, ou **Ethernet + Wi-Fi de secours**.

Le dernier est recommandé : en cas de déconnexion ou de problème sur le câble Ethernet, le boîtier bascule automatiquement après un certain temps sur votre réseau Wi-Fi pour garantir la continuité du service. En le choisissant, l'assistant vous demande directement vos identifiants Wi-Fi.

### Matériel { #ethernet-hardware }

La tuile **Matériel** de la page **Système**, onglet **État du système**, affiche le profil
**BOX Édition Ethernet & Wi-Fi** : le firmware a reconnu votre boîtier et son câblage.

![Tuile Matériel de l'édition Ethernet & Wi-Fi](v3/img/notice-hardware-box-eth){ .on-glb }

La radio et la carte réseau étant câblées d'usine, l'onglet **Matériel** de la page
[Radio](../v3/controller/radio/index.md#hardware) et l'onglet **Ethernet** de la page
[Réseau](../v3/controller/network/index.md#ethernet) n'apparaissent pas. Pour information,
voici ce qu'ils montreraient pour le WT32-ETH01 :

| Module radio (CC1101) | Rôle | Broche |
|---|---|---|
| **SCK** | horloge de la liaison SPI | GPIO14 |
| **MOSI** | données de l'ESP32 vers le module | GPIO15 |
| **MISO** | données du module vers l'ESP32 | GPIO4 |
| **CSN** | sélection du module | GPIO12 |
| **TX** (GDO0) | émission | GPIO2 |
| **RX** (GDO2) | réception | GPIO35 |
| **Voyant d'état** | vert | GPIO5 |

| Carte réseau | Valeur |
|---|---|
| **Type de puce PHY** | LAN8720 |
| **Adresse PHY** | 1 |
| **Mode d’horloge** | GPIO0 IN |
| **Broche d’alimentation** | GPIO16 |
| **Broche MDC** | GPIO23 |
| **Broche MDIO** | GPIO18 |

## Pour les deux éditions

### Les onglets cachés { #hidden-tabs }

Pour un dépannage, cinq clics sur l'icône du bandeau de la page **Radio** ou **Réseau** font
apparaître l'onglet caché, jusqu'au prochain rechargement de la page.

!!! warning "Vous n'avez pas besoin d'y toucher"

    N'y modifiez rien, sauf si on vous le demande en cas de problème.

![Radio, onglet Matériel affiché par les cinq clics](v3/img/notice-radio-hardware){ .on-glb }

### Le voyant d'état { #status-led }

Le voyant de votre boîtier, **bleu** sur l'édition Wi-Fi et **vert** sur l'édition Ethernet &
Wi-Fi, est câblé et activé d'usine. La fenêtre **Témoin LED de statut**, ouverte par le bouton du
même nom dans la tuile **Matériel** de la page **Système**, ne vous propose donc que deux choses :

| Réglage | Ce qu'il fait |
|---|---|
| `Tester la LED` | fait clignoter le voyant trois fois, pour vérifier qu'il fonctionne |
| **Témoin d'activité radio** | à `Oui`, le voyant clignote à chaque signal émis ou reçu, y compris celui des télécommandes du voisinage captées à portée |

![Fenêtre Témoin LED de statut de l'édition Wi-Fi](v3/img/notice-led-box-wifi){ .on-glb }

Pour aller plus loin : [Témoin LED de statut](../v3/controller/system/status-led.md).

### Installer un firmware à la main { #manual-install }

Vous n'en avez normalement pas besoin : la [mise à jour en
ligne](../v3/controller/system/updates.md#online) choisit d'elle-même le fichier de votre boîtier.
Si vous installez tout de même un fichier à la main, prenez celui de votre édition, reconnaissable
à la fin de son nom :

| Votre boîtier | Mise à jour, tuile **Installation manuelle** | Installation par USB, [Installateur Web](../tools/web-installer.md) |
|---|---|---|
| Édition Wi-Fi | `ESPSomfyRTS_vX.X.X_ota_esp32_BOX_wifi.bin` | `ESPSomfyRTS_vX.X.X_factory_esp32_BOX_wifi.zip` |
| Édition Ethernet & Wi-Fi | `ESPSomfyRTS_vX.X.X_ota_esp32_BOX_eth.bin` | `ESPSomfyRTS_vX.X.X_factory_esp32_BOX_eth.zip` |

La tuile **Installation manuelle** affiche d'ailleurs le nom attendu pour votre boîtier : voir
[Reconnaître le bon fichier](../v3/controller/system/updates.md#right-file).

!!! warning "Jamais le fichier d'une autre carte"

    Le fichier sans `_BOX_`, `ESPSomfyRTS_vX.X.X_ota_esp32.bin`, est celui des cartes
    génériques : il s'installe, mais votre boîtier n'est plus reconnu. Le voyant reste éteint, les
    onglets de câblage réapparaissent, et une réinitialisation d'usine ne retrouverait plus vos
    réglages d'origine.

    Le fichier de l'autre édition est pire : la broche du voyant de l'une est une broche de la
    radio de l'autre (GPIO5, GPIO2), et la radio cesse de fonctionner.

    Dans les deux cas, réinstaller le fichier de votre édition remet tout en ordre.

### En cas de besoin de remise à zéro

Le boîtier dispose d'un [firmware de secours](../v3/controller/system/rescue-firmware.md) : trois
coupures d'alimentation volontaires y mènent, avec un réseau de réparation indépendant, où
vous choisissez précisément quoi réinitialiser (réseau, sécurité, équipements, jusqu'à la
réinitialisation d'usine complète) — rien n'est effacé sans confirmation. Même
dans ce dernier cas, la langue, le fuseau horaire et les broches de la radio reviennent
d'eux-mêmes : le firmware de ces boîtiers les embarque, il n'y a rien à ressaisir.

Débranchez et rebranchez le boîtier **trois fois de suite**, chaque fois dans les 5 secondes qui
suivent le démarrage précédent. Le [voyant d'état](#status-led) vous dit où vous en êtes :

| Moment | Voyant |
|---|---|
| 1er et 2e démarrage | **allumé fixe** pendant 5 secondes : rebranchez avant qu'il s'éteigne |
| 3e démarrage | **clignotement rapide** pendant 1,5 seconde : c'est bon, le boîtier redémarre sur le firmware de secours |
| Firmware de secours | **clignotement lent**, tant que le boîtier y reste |

Si le voyant s'éteint avant que vous ayez débranché, le compteur repart de zéro : le boîtier
démarre normalement, recommencez.

Avant toute réinitialisation d'usine complète, pensez à faire une
[sauvegarde](../tools/web-installer.md#back-up-first) pour pouvoir restaurer votre
configuration ensuite.

### Lire le moniteur série { #serial-monitor }

Le plus souvent, le journal intégré suffit : la tuile **Journal du firmware**, page **Système**,
onglet [Dépannage](../v3/controller/system/index.md#troubleshoot), montre les mêmes messages que le
port série, sans câble. Il ne garde que les plus récents et repart de zéro à chaque redémarrage, et
il faut que l'interface réponde pour le lire.

Quand il ne suffit pas, parce que le boîtier ne répond plus, redémarre en boucle, ou qu'on vous
demande son démarrage complet, il reste un moniteur série externe : le boîtier branché en USB à un
ordinateur. La page [Journaux du port série](../tools/serial-logs.md) explique pas à pas comment le
lire depuis votre navigateur, sans rien installer, avec [web.esphome.io](https://web.esphome.io).

!!! important "Édition Ethernet & Wi-Fi"

    **Le journal reste vide tant que vous n'avez pas cliqué sur `Réinitialiser l'appareil`** dans la fenêtre des journaux. Ce n'est pas une panne : le module USB intégré est relié à la ligne de redémarrage du boîtier. Ce bouton le relance, puis le journal défile, démarrage compris.

    Le boîtier redémarre donc : il quitte le réseau quelques secondes, puis revient. Les autres terminaux série (moniteur de l'IDE Arduino, `screen`, `minicom`…) le font aussi redémarrer dès l'ouverture du port.

## Merci pour votre confiance !

Merci d'avoir choisi l'un de ces boîtiers. Votre achat contribue directement au temps que je consacre au développement et au maintien de ce projet.
