# Composants

Ce guide explique comment fabriquer un appareil ESPSomfy-RTS. Aucun fer à souder ni connaissances avancées en développement ne sont requis : il suffit de quelques composants et de connecteurs Dupont.

## Composants requis { #required-components }

* 1 - ESP32 Module
* 1 - Module Transmetteur CC1101
* 8 - Câbles connecteurs Dupont (femelle/femelle)

## Choisir son ESP32 { #choosing-esp32 }
Vous devez d'abord choisir entre une connexion Wi-Fi ou Ethernet.

**Spécifications minimales** : La carte doit impérativement avoir au moins 4 Mo de mémoire Flash.<br>
**Mise à jour** : Une fois le premier flashage effectué, les mises à jour logicielles se font à distance (OTA) sans toucher au module.


### Wifi { #wifi }
La plupart répondent aux spécifications mentionnées ci-dessus.

Les cartes supportées :

* ESP32 (ESP-WROOM-32, D1 mini) <span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span>
* ESP32-S3 <span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span>
* ESP32-C3, déconseillé <span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span>
* ESP32-C6 <span class="rts-fw rts-fw--v3">v3.x</span>
* ESP32-C5, déconseillé <span class="rts-fw rts-fw--v3">v3.x</span>
* ESP32-S2 <span class="rts-fw">v2.x</span>

### Ethernet { #ethernet }
Les cartes Ethernet supportées (PoE ou filaire) :

* Wireless Tag WT32-ETH01 <span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span>
* Olimex ESP32-POE <span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3 rts-fw--untested" title="Pas encore éprouvée sur un appareil en v3">v3.x · non testé</span>
* Olimex ESP32-EVB <span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3 rts-fw--untested" title="Pas encore éprouvée sur un appareil en v3">v3.x · non testé</span>
* LILYGO T-Internet POE <span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3 rts-fw--untested" title="Pas encore éprouvée sur un appareil en v3">v3.x · non testé</span>
* Silicognition wESP32 (toutes les versions) <span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3 rts-fw--untested" title="Pas encore éprouvée sur un appareil en v3">v3.x · non testé</span>
* Everything Smart EST-PoE-32 <span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3 rts-fw--untested" title="Pas encore éprouvée sur un appareil en v3">v3.x · non testé</span>


> Note : Les modèles Ethernet ont souvent moins de broches disponibles et peuvent nécessiter de débrancher le CC1101 lors du premier flashage série.

!!! important "Important"

    Vérifiez systématiquement la configuration de votre carte. Bien que ces paramètres soient basés sur les dernières données constructeurs, les spécifications techniques peuvent varier d'une série à l'autre. Une configuration Ethernet erronée peut provoquer des dommages matériels irréversibles sur votre ESP32.

??? note "Comparer les puces : pourquoi le C3 et le C5 sont déconseillés"

    Les puces sont notées comme dans l'[installateur web](../tools/web-installer.md#boards-tab).

    | Carte | Particularité | Note | Firmware |
    |---|---|---|---|
    | ESP32 (ESP-WROOM-32, D1 mini) | double cœur, 520 Ko de mémoire vive | 4/5 — Fonctionnel | <span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span> |
    | ESP32 + PSRAM | double cœur, 520 Ko, avec PSRAM | 5/5 — Recommandé | <span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span> |
    | ESP32-C3 | cœur unique, 400 Ko | 1/5 — Limité | <span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span> |
    | ESP32-S3 | double cœur, 512 Ko, USB natif | 5/5 — Recommandé | <span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span> |
    | ESP32-C6 | cœur unique, 512 Ko, USB natif | 3/5 — Fonctionnel | <span class="rts-fw rts-fw--v3">v3.x</span> |
    | ESP32-C5 | cœur unique, 384 Ko, USB natif | 1/5 — Limité | <span class="rts-fw rts-fw--v3">v3.x</span> |
    | ESP32-S2 | cœur unique | non noté | <span class="rts-fw">v2.x</span> |

    La note combine le nombre de cœurs et la mémoire vive interne (stabilité de la connexion réseau),
    l'USB natif (installation sans pilote) et la PSRAM. L'ESP32-S2 n'est plus pris en charge en
    v3 : il est moins bien doté que l'ESP32-C3, déjà à la limite pour le firmware.

## Choix du module CC1101 { #choosing-cc1101 }
Modèle privilégié : Le E07-M1101D-SMA (reconnaissable à son PCB bleu). C'est le module le plus fiable pour ce projet, offrant la meilleure sensibilité de réception et une portée optimale.

* **Modèles à éviter** : Les cartes marquées D-SUN. Les tests ont montré une fiabilité médiocre (pannes matérielles, réception instable et portée limitée à moins de 5 mètres).
* **Antenne** : Privilégiez les versions avec connecteur SMA (antenne "duck" amovible) plutôt que les antennes à ressort soudées pour une meilleure stabilité du signal.

!!! tip "Astuce"

    Pour identifier facilement le bon module, cherchez le PCB bleu identique à l'image ci-dessous.
![20260317_225207](img/composants-1.jpg)


### Optimisation de la portée (Antenne) { #antenna }
Bien que l'antenne "duck" de 5 cm fournie par défaut offre des performances étonnantes, certains environnements (murs épais en pierre, stuc, ou installation en rack serveur) peuvent nécessiter une amélioration du signal.

* **Antennes à éviter** : Méfiez-vous des antennes 433 MHz bon marché ou destinées à d'autres usages (ex: motorisations de portail). Des tests ont montré que certaines antennes mal calibrées peuvent littéralement "tuer" la portée de l'ESPSomfy.
* **Antennes recommandé** : L'utilisation d'une antenne 3dBi de 10 cm (4 pouces) permet de passer par exemple d'un signal de -56 dBm à -31 dBm (plus le chiffre est proche de zéro, meilleur est le signal).

Grâce à ce simple changement, l'appareil peut être placé dans une baie de brassage métallique ou derrière plusieurs murs porteurs sans aucun échec de commande.

La portée se lit dans les deux sens :

* **À l'émission**, quand l'appareil commande un moteur, elle dépend du module et de son antenne. Le fabricant du E07-M1101D-SMA annonce environ 500 mètres en champ libre ; à l'intérieur, ce sont les murs qui décident. L'appareil porte bien plus loin qu'une télécommande Somfy.
* **À la réception**, quand l'appareil écoute une télécommande, c'est la télécommande qui limite : son antenne est un simple tracé sur le circuit, sans amplificateur. Une meilleure antenne sur l'appareil l'entend de plus loin, mais ne rend pas la télécommande plus puissante.

Si vous rencontrez toujours des problèmes de réception après ce changement, l'antenne ne sera pas en cause : vérifiez plutôt vos réglages de fréquences.

!!! tip "Astuce"

    [Exemple d'antenne 3dBi adaptée](https://fr.aliexpress.com/item/1005005200440286.html)

## Assemblage du matériel { #assembly }
Le montage est extrêmement simple et ne nécessite aucune soudure ni plaque d'essai (breadboard). Huit câbles Dupont femelle-femelle (10 cm) suffisent pour relier directement le transmetteur CC1101 à l'ESP32.

Conseils de connexion :

* **Identifier les broches** : Sur de nombreux modules CC1101, les broches ne sont pas nommées mais simplement numérotées. Reportez-vous systématiquement au schéma de câblage fourni dans la section suivante.
* **Variante 10 broches** : Si vous possédez un module à 10 broches, sachez qu'il s'agit d'une version standard avec des broches VCC et GND doublées. Vous pouvez utiliser n'importe lequel des deux ports d'alimentation.
* **Modèles Ethernet (PoE)** : Le câblage diffère car le port Ethernet mobilise de nombreuses broches GPIO.
    * RX : Utilisez de préférence une broche "input-only" (typiquement GPIO 32 ou supérieur).

!!! note "Note"

    Si vous utilisez un modèle Wi-Fi classique, vous n'avez même pas besoin de débrancher la radio pour programmer l'appareil. Tout est géré de manière transparente par le logiciel.


## Configuration des broches { #pin-configuration }

Les réglages ci-dessous sont des suggestions adaptées aux modèles d'ESP32 les plus courants. La plupart sont aussi des préréglages du sélecteur de carte de la page **Radio** (en v2 depuis la v2.5.3, et en v3) : un choix dans le menu déroulant suffit, plus besoin de saisir les broches une à une.

Sous chaque carte, les badges <span class="rts-fw">v2.x</span> et <span class="rts-fw rts-fw--v3">v3.x</span> indiquent les firmwares qui la prennent en charge. Une carte Ethernet marquée <span class="rts-fw rts-fw--v3 rts-fw--untested">v3.x · non testé</span> a été éprouvée en v2 par la communauté, mais pas encore sur un appareil en v3 : rien ne laisse penser qu'elle n'y fonctionne pas.

ESPSomfy-RTS permet d'utiliser une seule et même broche pour l'émission (TX) et la réception (RX). Le logiciel bascule automatiquement l'état de la broche selon le besoin.

* **Câblage** : Connectez uniquement la broche GDO0 du CC1101 à l'ESP32.
* **Configuration logicielle** : Dans les paramètres radio, assignez le même numéro de GPIO aux champs RX et TX.
* **Avantage** : Cela libère une broche sur votre ESP32, ce qui est particulièrement utile sur les modèles Ethernet (PoE) où les pins disponibles sont limitées.

!!! note "Note"

    Cette configuration simplifiée fonctionne avec tous les modèles de cartes listés dans cette documentation.

Les schémas ci-dessous montrent, pour chaque carte, où brancher les huit fils. Chaque étiquette porte le numéro de la broche du CC1101 (le chiffre dans le rond) et, au-dessus du trait, le GPIO à saisir dans la page Radio. Les cartes y sont dessinées de façon simplifiée : leur aspect, et parfois l'ordre de leurs broches, change d'un fabricant ou d'une révision à l'autre. Ce qui compte, c'est le câblage : fiez-vous aux noms des GPIO sérigraphiés sur votre carte, pas à la position des broches sur le dessin.

![Brochage du module CC1101 E07-M1101D](hardware/img/cablage-cc1101.svg)

<sup>Module E07-M1101D vu de dessus : broche 1 en haut à gauche, antenne à droite. Le module D-SUN, déconseillé, a un autre ordre : 1 GND, 2 VCC, 3 MOSI, 4 SCK, 5 MISO, 6 GDO0, 7 GDO2, 8 CSN.</sup>

### ESP-WROOM-32 / ESP32S { #esp-wroom-32 }

<span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span>

C'est l'option la plus simple, la plus fiable et la plus économique pour une connexion Wi-Fi. Ces cartes intègrent généralement un port USB, ce qui facilite grandement la programmation initiale.

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - c'est la broche TX | GPIO 13 |
| 4 | CSN | GPIO 5 |
| 5 | SCK | GPIO 18 |
| 6 | MOSI | GPIO 23 |
| 7 | MISO | GPIO 19 |
| 8 | GDO2 - c'est la broche RX | GPIO 12 |

<sup>Note : Ce schéma est basé sur le module E07-M1101D. Si vous utilisez un autre modèle de CC1101, fiez-vous aux fonctions de la colonne centrale.</sup>

Conseils d'installation :

* **Broches Tactiles** : Ne choisissez pas de broches "Touch" (capacitives) pour les signaux radio (comme GDO0), car elles sont extrêmement sensibles aux interférences électromagnétiques dès que vous approchez la main du boîtier.
* **Redémarrages à la mise sous tension** : GPIO 12 est lue par l'ESP32 au démarrage pour choisir la tension de sa mémoire flash. Avec certains modules CC1101, GDO2 la tire vers le haut à ce moment-là : l'appareil redémarre alors plusieurs fois de suite après une coupure de courant, et peut sembler se déconnecter souvent du réseau. Si c'est votre cas, branchez GDO2 sur GPIO 35 (ou GPIO 14) et choisissez la même broche pour RX dans la page Radio.
* **Flexibilité** : Vous pouvez modifier ces assignations prédifinies dans l'interface logicielle, mais le schéma ci-dessus est testé et validé pour fonctionner sans conflit.

![Câblage du CC1101 sur un ESP32 DevKit](hardware/img/cablage-devkit.svg)


### ESP32 D1 mini { #esp32-d1-mini }

<span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span>

Cette variante miniature de l'ESP32 combine la compacité de l'ancien format D1 Mini (ESP8266) avec toute la puissance de l'ESP32 standard. Son format réduit et standardisé en fait le choix idéal, tout en offrant un port USB-C/Micro-USB natif.

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - c'est la broche TX | GPIO 21 |
| 4 | CSN | GPIO 5 |
| 5 | SCK | GPIO 18 |
| 6 | MOSI | GPIO 23 |
| 7 | MISO | GPIO 19 |
| 8 | GDO2 - c'est la broche RX | GPIO 22 |

<sup>Note : Schéma basé sur le module E07-M1101D. Si vous utilisez un autre modèle, fiez-vous aux fonctions de la colonne centrale.</sup>

![Câblage du CC1101 sur un ESP32 D1 mini](hardware/img/cablage-d1mini.svg)

Les huit fils vont sur les deux rangées intérieures. La broche « VCC » de droite est le 5 V : prenez le 3V3 à gauche.



### WT32-ETH01 { #wt32-eth01 }

<span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span>

Le modèle WT32-ETH01 permet une connexion via câble Ethernet ou Wi-Fi. Attention : le port Ethernet mobilise une grande partie des broches de l'ESP32, ce qui réduit considérablement le nombre de ports disponibles pour le transmetteur.

!!! important "Important"

    Sur cette carte, utilisez **impérativement** le brochage ci-dessous (en v3, le préréglage
    « WT32-ETH01 » de la page Radio) plutôt que les broches par défaut. Les broches par
    défaut (SCK=18, MOSI=23) entrent directement en conflit avec les broches fixes de la
    puce Ethernet (MDC=23, MDIO=18) : les garder empêcherait l'Ethernet de fonctionner.

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - c'est la broche TX | GPIO 02 |
| 4 | CSN | GPIO 12 |
| 5 | SCK | GPIO 14 |
| 6 | MOSI | GPIO 15 |
| 7 | MISO | GPIO 04 |
| 8 | GDO2 - c'est la broche RX | GPIO 35 |

<sup>Note : Schéma basé sur le module E07-M1101D. Si vous utilisez un autre modèle, fiez-vous aux fonctions de la colonne centrale.</sup>

![Câblage du CC1101 sur un WT32-ETH01](hardware/img/cablage-wt32-eth01.svg)

### Olimex ESP32-PoE/EVB { #olimex-esp32-poe-evb }

<span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3 rts-fw--untested" title="Pas encore éprouvée sur un appareil en v3">v3.x · non testé</span>

Ces cartes supportent le Power over Ethernet (PoE), permettant d'alimenter l'appareil et de transmettre les données via un seul câble réseau. Elles offrent plus de flexibilité que le modèle WT32-ETH01 grâce au connecteur UEXT.

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - c'est la broche TX | GPIO 04 |
| 4 | CSN | GPIO 13 |
| 5 | SCK | GPIO 14 |
| 6 | MOSI | GPIO 15 |
| 7 | MISO | GPIO 16 |
| 8 | GDO2 - c'est la broche RX | GPIO 36 |

<sup>Note : Schéma basé sur le module E07-M1101D. Si vous utilisez un autre modèle, fiez-vous aux fonctions de la colonne centrale.</sup>

![Câblage du CC1101 sur un Olimex ESP32-PoE](hardware/img/cablage-olimex-esp32-poe.svg)

Les mêmes GPIO sortent aussi sur le connecteur UEXT : branchez sur les barrettes latérales **ou** sur l'UEXT, pas les deux.

![Câblage du CC1101 sur le connecteur UEXT Olimex](hardware/img/cablage-olimex-uext.svg)

Conseils et Sécurité :

* **Simplicité** : Toutes les broches suggérées sont regroupées sur le connecteur UEXT. Vous pouvez fabriquer un adaptateur direct sans utiliser de plaque d'essai (breadboard).
* **Lecteur microSD** : GPIO 14 et 15 servent aussi au lecteur microSD. Laissez-le vide.
* **Flashage** : La carte possède un port micro-USB intégré, facilitant la programmation initiale sans convertisseur externe.
* **Attention (Modèles non-ISO)** : Si vous ne possédez pas la version isolée (ISO), ne connectez jamais simultanément le câble Ethernet PoE et le câble USB sous peine d'endommager la carte.
    
    
### LilyGO T-Internet POE { #lilygo-t-internet-poe }

<span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3 rts-fw--untested" title="Pas encore éprouvée sur un appareil en v3">v3.x · non testé</span>

Une autre option compacte supportant l'alimentation par Ethernet (PoE). Bien que le nombre de broches disponibles soit limité, il reste suffisant pour connecter le transmetteur CC1101.

![Câblage du CC1101 sur une LilyGO T-Internet-POE](hardware/img/cablage-lilygo-t-internet-poe.svg)

GPIO 14 et 15 servent aussi au lecteur microSD : laissez-le vide.

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - c'est la broche TX | GPIO 04 |
| 4 | CSN | GPIO 12 |
| 5 | SCK | GPIO 14 |
| 6 | MOSI | GPIO 15 |
| 7 | MISO | GPIO 16 |
| 8 | GDO2 - c'est la broche RX | GPIO 35 |

<sup>Note : Schéma basé sur le module E07-M1101D. Si vous utilisez un autre modèle, fiez-vous aux fonctions de la colonne centrale.</sup>

!!! note "Note"

    **Programmation** : Cette carte nécessite une petite carte d'interface (le "programmer card") pour le premier flashage du firmware. Une fois cette étape terminée, l'appareil peut être mis à jour à distance (OTA).


### wESP POE { #wesp-poe }

<span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3 rts-fw--untested" title="Pas encore éprouvée sur un appareil en v3">v3.x · non testé</span>

Cette carte est intéressante car elle offre un nombre de broches disponibles plus important que la plupart des autres options Ethernet.

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - c'est la broche TX | GPIO 04 |
| 4 | CSN | GPIO 05 |
| 5 | SCK | GPIO 18 |
| 6 | MOSI | GPIO 13 |
| 7 | MISO | GPIO 32 |
| 8 | GDO2 - c'est la broche RX | GPIO 39 |

<sup><sub>Note : Schéma basé sur le module E07-M1101D. Si vous utilisez un autre modèle, fiez-vous aux fonctions de la colonne centrale.</sub></sup>

![Câblage du CC1101 sur un wESP32](hardware/img/cablage-wesp32.svg)

Tout se branche sur le connecteur JP1. La broche 20 (V+) porte la tension d'alimentation de la carte, pas 3,3 V : n'y branchez jamais le CC1101.

!!! note "Note"

    **Programmation** : Comme pour d'autres modèles compacts, vous devrez utiliser un convertisseur série (dongle USB) pour le flashage initial du firmware. Les mises à jour suivantes pourront être effectuées via le réseau (OTA).
    
### ESP-PoE-32 { #est-poe-32 }

<span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3 rts-fw--untested" title="Pas encore éprouvée sur un appareil en v3">v3.x · non testé</span>

Une solution robuste pour une connexion Ethernet filaire avec support PoE. Voici la configuration recommandée pour les broches :

![Câblage du CC1101 sur un EST-PoE-32](hardware/img/cablage-est-poe-32.svg)

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - c'est la broche TX | GPIO 04 |
| 4 | CSN | GPIO 05 |
| 5 | SCK | GPIO 14 |
| 6 | MOSI | GPIO 13 |
| 7 | MISO | GPIO 32 |
| 8 | GDO2 - c'est la broche RX | GPIO 35 |

<sup><sub>Note : Schéma basé sur le module E07-M1101D. Si vous utilisez un autre modèle, fiez-vous aux fonctions de la colonne centrale.</sub></sup>


### ESP32-S3 Mini (XIAO ESP32-S3) { #esp32s3-mini }

<span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span>

Cette carte est idéale pour les projets [(voir exemple)](https://github.com/rstrouse/ESPSomfy-RTS/wiki/Mini-ESP32s3-Device-Build) de miniaturisation extrême (format "timbre-poste"). Malgré sa taille réduite, elle offre d'excellentes performances.

![Câblage du CC1101 sur un XIAO ESP32-S3](hardware/img/cablage-xiao-esp32s3.svg)

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - c'est la broche TX | GPIO 03 |
| 4 | CSN | GPIO 06 |
| 5 | SCK | GPIO 07 |
| 6 | MOSI | GPIO 09 |
| 7 | MISO | GPIO 08 |
| 8 | GDO2 - c'est la broche RX | GPIO 04 |

<sup><sub>Note : Schéma basé sur le module E07-M1101D. Si vous utilisez un autre modèle, fiez-vous aux fonctions de la colonne centrale.</sub></sup>

### Waveshare ESP32-S3-Zero { #esp32-s3-zero }

<span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span>

Format très compact : un ESP32-S3 avec 4 Mo de flash. Préréglage « ESP32-S3 Zero » dans le
sélecteur de carte de la page Radio : même brochage que l'ESP32-S3 Mini, sur les barrettes
latérales. La LED RGB de la carte (GPIO 21) a aussi son
[préréglage](../v3/controller/system/status-led.md#led-pin). En v2, choisissez le préréglage
« XIAO ESP32 S3 » : même brochage.

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - c'est la broche TX | GPIO 03 |
| 4 | CSN | GPIO 06 |
| 5 | SCK | GPIO 07 |
| 6 | MOSI | GPIO 09 |
| 7 | MISO | GPIO 08 |
| 8 | GDO2 - c'est la broche RX | GPIO 04 |

<sup><sub>Note : Schéma basé sur le module E07-M1101D. Si vous utilisez un autre modèle, fiez-vous aux fonctions de la colonne centrale.</sub></sup>

![Câblage du CC1101 sur un ESP32-S3-Zero](hardware/img/cablage-esp32-s3-zero.svg)

### XIAO ESP32-C3 { #xiao-esp32-c3 }

<span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span>

!!! warning "Déconseillé"

    L'ESP32-C3 n'a qu'un seul cœur et peu de mémoire de travail : une configuration chargée
    ou plusieurs pages ouvertes peuvent l'épuiser. Préférez un ESP32-S3, ou à défaut un ESP32
    classique.


Autre format très compact. Préréglage disponible directement dans le sélecteur de carte
de la page Radio.

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - c'est la broche TX | GPIO 03 |
| 4 | CSN | GPIO 06 |
| 5 | SCK | GPIO 08 |
| 6 | MOSI | GPIO 10 |
| 7 | MISO | GPIO 09 |
| 8 | GDO2 - c'est la broche RX | GPIO 04 |

<sup><sub>Note : Schéma basé sur le module E07-M1101D. Si vous utilisez un autre modèle, fiez-vous aux fonctions de la colonne centrale.</sub></sup>

![Câblage du CC1101 sur un XIAO ESP32-C3](hardware/img/cablage-xiao-esp32c3.svg)

### ESP32-C3 SuperMini { #esp32-c3-supermini }

<span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span>

!!! warning "Déconseillé"

    L'ESP32-C3 n'a qu'un seul cœur et peu de mémoire de travail : une configuration chargée
    ou plusieurs pages ouvertes peuvent l'épuiser. Préférez un ESP32-S3, ou à défaut un ESP32
    classique.

Une petite carte très répandue et bon marché. Préréglage « ESP32-C3 SuperMini » dans le
sélecteur de carte de la page Radio. Les deux fils radio vont sur GPIO 20 et 21, les broches
RX et TX du port série : la console de l'appareil passe par l'USB et les laisse libres.

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - c'est la broche TX | GPIO 21 |
| 4 | CSN | GPIO 07 |
| 5 | SCK | GPIO 04 |
| 6 | MOSI | GPIO 06 |
| 7 | MISO | GPIO 05 |
| 8 | GDO2 - c'est la broche RX | GPIO 20 |

<sup><sub>Note : Schéma basé sur le module E07-M1101D. Si vous utilisez un autre modèle, fiez-vous aux fonctions de la colonne centrale.</sub></sup>

![Câblage du CC1101 sur un ESP32-C3 SuperMini](hardware/img/cablage-esp32-c3-supermini.svg)

### XIAO ESP32-C6 { #xiao-esp32-c6 }

<span class="rts-fw rts-fw--v3">v3.x</span>


!!! note "Note"

    Carte nouvellement prise en charge : la réception et l'émission radio fonctionnent, mais
    nous n'avons pas encore de recul (retours d'utilisateurs) sur cette carte. Préréglage
    disponible dans le sélecteur de carte de la page Radio.

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - c'est la broche TX | GPIO 01 |
| 4 | CSN | GPIO 21 |
| 5 | SCK | GPIO 19 |
| 6 | MOSI | GPIO 18 |
| 7 | MISO | GPIO 20 |
| 8 | GDO2 - c'est la broche RX | GPIO 02 |

<sup><sub>Note : Schéma basé sur le module E07-M1101D. Si vous utilisez un autre modèle, fiez-vous aux fonctions de la colonne centrale.</sub></sup>

![Câblage du CC1101 sur un XIAO ESP32-C6](hardware/img/cablage-xiao-esp32c6.svg)

### Waveshare ESP32-C6-Zero { #esp32-c6-zero }

<span class="rts-fw rts-fw--v3">v3.x</span>


!!! note "Note"

    Carte de 8 Mo, nouvellement prise en charge : la réception et l'émission radio
    fonctionnent, mais nous n'avons pas encore de recul (retours d'utilisateurs) sur cette
    carte. Préréglage « ESP32-C6-Zero » disponible dans le sélecteur de carte de la page Radio.

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - c'est la broche TX | GPIO 22 |
| 4 | CSN | GPIO 21 |
| 5 | SCK | GPIO 19 |
| 6 | MOSI | GPIO 04 |
| 7 | MISO | GPIO 20 |
| 8 | GDO2 - c'est la broche RX | GPIO 05 |

<sup><sub>Note : Schéma basé sur le module E07-M1101D. Si vous utilisez un autre modèle, fiez-vous aux fonctions de la colonne centrale.</sub></sup>

![Câblage du CC1101 sur un ESP32-C6-Zero](hardware/img/cablage-esp32-c6-zero.svg)

### Espressif ESP32-C5-DevKitC-1 { #esp32-c5-devkitc-1 }

<span class="rts-fw rts-fw--v3">v3.x</span>


!!! warning "Prise en charge limitée, déconseillé"

    Le firmware fonctionne sur l'ESP32-C5 (radio, mises à jour, firmware de secours), mais il y
    dispose de très peu de mémoire de travail : une configuration chargée ou plusieurs pages
    ouvertes peuvent l'épuiser. Son seul atout, le Wi-Fi 5 GHz, n'apporte rien à la radio
    433 MHz. Préférez un ESP32-S3, ou à défaut un ESP32 classique ou un ESP32-C6.

!!! note "Brochage"

    Pas de préréglage : laissez « Défaut » dans le sélecteur de carte de la page Radio, ces
    broches sont celles que le firmware utilise sur l'ESP32-C5.

!!! warning "Clones"

    Certains clones de cette carte (vendus « ESP32-C5 N16R8 ») portent les mêmes GPIO dans un
    autre ordre sur les barrettes. Câblez d'après l'étiquette sérigraphiée à côté de chaque
    broche, jamais d'après sa position.

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - c'est la broche TX | GPIO 04 |
| 4 | CSN | GPIO 06 |
| 5 | SCK | GPIO 10 |
| 6 | MOSI | GPIO 08 |
| 7 | MISO | GPIO 09 |
| 8 | GDO2 - c'est la broche RX | GPIO 05 |

<sup><sub>Note : Schéma basé sur le module E07-M1101D. Si vous utilisez un autre modèle, fiez-vous aux fonctions de la colonne centrale.</sub></sup>

![Câblage du CC1101 sur un ESP32-C5-DevKitC-1](hardware/img/cablage-esp32-c5-devkitc-1.svg)

