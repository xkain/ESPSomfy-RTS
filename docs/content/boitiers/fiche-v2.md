---
title: Notice v2.x
---

# Notice des boîtiers officiels (v2.x)

## À qui s'adresse cette page ?

**Utilisateurs ciblés :** Cette page d'aide et l'utilitaire associé s'adressent **exclusivement** aux personnes ayant acheté l'un de [mes boîtiers préassemblés](https://www.leboncoin.fr/profile/77a39e2a-ddb5-44c8-828a-954652c46ee7). 

!!! note "Note"

    Les boîtiers étant exclusivement vendus en France, toutes les références à la vente du matériel et à l'utilitaire de préconfiguration ne sont visibles dans l'interface ESPSomfy-RTS que si celle-ci est configurée en **Français**. Si vous utilisez une autre langue, ces éléments n'apparaîtront pas afin de ne pas surcharger inutilement l'interface pour les personnes non concernées.

Les caractéristiques des deux éditions, leurs photos et le choix de l'alimentation sont
sur la page [Boîtiers officiels](index.md).

La suite de la page présente d'abord l'assistant, commun aux deux éditions, puis
l'[édition Wi-Fi](#wifi-edition) et l'[édition Ethernet & Wi-Fi](#ethernet-wifi), et enfin ce
qui vaut pour les deux.

## L'assistant de configuration automatique { #assistant }

### À quoi sert cet utilitaire ?
Par défaut, le firmware d'origine prévoit des réglages universels. Les boîtiers que je vous envoie sont **déjà entièrement préconfigurés et testés** avant expédition. Vous n'avez donc strictement rien à faire lors du premier branchement.

Cependant, cet utilitaire devient indispensable dans trois situations :

1. Après une mise à jour si, par hasard, certains paramètres système ont été réinitialisés.
2. Après un [Factory Reset](../v2/maintenance/factory-reset.md) (remise à zéro totale) de votre boîtier.
3. Après la restauration d'une sauvegarde sur un boîtier remis à zéro : le fichier de sauvegarde ne contient pas le modèle de boîtier mémorisé par l'assistant.

Dans le cas d'un Factory Reset complet, votre matériel repasse avec les configurations d'usine par défaut (interface en anglais, fuseau horaire Etc/UTC, broches GPIO de la radio non configurées). Repassez d'abord l'interface en **Français** : l'assistant n'apparaît que dans cette langue. Il règle ensuite le fuseau horaire Europe/Paris, injecte la configuration matérielle exacte de votre boîtier (assignation des GPIO pour le module CC1101) et active le module radio.

### Où trouver l'assistant ?

L'utilitaire se lance depuis l'onglet **Options** de la page **Système**, avec le bouton **Boîtier acheté en ligne**. Il y reste disponible à tout moment, même une fois votre tableau de bord configuré.

<img class="on-glb" width="800" src="../v2/img/boitiers-preassembles-5-clair.webp#only-light" /><img class="on-glb" width="800" src="../v2/img/boitiers-preassembles-5-sombre.webp#only-dark" />

### Ce que vous dit la tuile { #tile-status }

Sous le titre **Boîtier acheté en ligne**, la tuile dit en une ligne si vous avez quelque chose à
faire :

<img class="on-glb" width="500" src="../v2/img/boitiers-preassembles-tuile-etats-clair.webp#only-light" /><img class="on-glb" width="500" src="../v2/img/boitiers-preassembles-tuile-etats-sombre.webp#only-dark" />

| La tuile affiche | Ce que cela veut dire | Que faire ? |
|---|---|---|
| **Assistant de configuration automatique** | Aucun modèle de boîtier n'est mémorisé : l'assistant n'a jamais été lancé, ou le boîtier a été remis à zéro. | Lancer l'assistant, voir [Comment l'utiliser ?](#how-to-use) |
| **Déjà configuré, rien à faire** | Le modèle est mémorisé, et le fuseau horaire, les GPIO et la radio correspondent tous les trois. | Rien |
| **Un réglage est à refaire** | Le modèle est mémorisé, mais l'un des trois réglages a changé depuis : fuseau horaire modifié, autre type de carte radio, radio désactivée. | Relancer l'assistant |

!!! note "Boîtier préparé avant la v2.6.3"

    Le modèle de boîtier n'est mémorisé que depuis la v2.6.3. Un boîtier préparé avec une version
    plus ancienne affiche donc **Assistant de configuration automatique** même s'il est bien réglé.
    Lancer l'assistant ne fait alors que mémoriser son modèle : ses réglages restent les mêmes.

Quand tout est en ordre, la fenêtre le confirme d'un bandeau vert et coche les trois réglages, avec leur valeur actuelle. Le bouton
`FERMER` suffit ; **Relancer l'assistant quand même**, replié, ne changerait rien.

<img class="on-glb" width="800" src="../v2/img/boitiers-preassembles-deja-configure-clair.webp#only-light" /><img class="on-glb" width="800" src="../v2/img/boitiers-preassembles-deja-configure-sombre.webp#only-dark" />

Quand un réglage est à refaire, la fenêtre marque la ligne en cause **À refaire** et présélectionne
votre modèle de boîtier. Cliquez sur `RELANCER L'ASSISTANT`, puis confirmez avec `OUI` : les trois
réglages sont réappliqués.

<img class="on-glb" width="800" src="../v2/img/boitiers-preassembles-a-refaire-clair.webp#only-light" /><img class="on-glb" width="800" src="../v2/img/boitiers-preassembles-a-refaire-sombre.webp#only-dark" />

### Comment l'utiliser ? { #how-to-use }

1. Sélectionnez votre modèle de boîtier, **Wi-Fi** ou **Ethernet & Wi-Fi**. Aucun n'est choisi d'avance, et le bouton `DÉMARRER` reste grisé tant que vous n'avez pas fait votre choix.
2. Cliquez sur `DÉMARRER`, puis confirmez avec `OUI`.
3. Chaque étape n'est cochée qu'une fois enregistrée par votre boîtier. Quand les trois sont cochées, la page se recharge d'elle-même : ESPSomfy-RTS est préconfiguré pour votre boîtier.

Si un enregistrement échoue, l'assistant reste ouvert, n'affiche cochées que les étapes réussies et vous propose `RÉESSAYER`.


<img class="on-glb" width="800px" alt="Capture d&#39;écran_20260528_112324" src="../v2/img/boitiers-preassembles-3-clair.webp#only-light" /><img class="on-glb" width="800px" alt="Capture d&#39;écran_20260528_112324" src="../v2/img/boitiers-preassembles-3-sombre.webp#only-dark" />

L'assistant mémorise le modèle choisi. L'interface s'adapte alors à votre boîtier pour vous
éviter les réglages délicats : ce qui change est décrit dans la section de votre édition.

## Édition Wi-Fi { #wifi-edition }

### Ce qui change dans l'interface

| Où | Ce que vous voyez |
|---|---|
| **Radio** | Le choix des GPIO est remplacé par l'étiquette **GPIO préconfigurées** |
| **Réseau › Connexion** | Le choix **Ethernet** n'est plus proposé : ce boîtier n'a pas de prise Ethernet |

### Câblage d'usine { #wifi-wiring }

Pour information, voici les broches (GPIO) de l'ESP32 D1 Mini câblées dans votre boîtier.
L'assistant les règle pour vous : ce tableau ne sert qu'à comprendre ce que montre la page
**Radio**.

| Module radio (CC1101) | Rôle | Broche |
|---|---|---|
| **SCK** | horloge de la liaison SPI | GPIO18 |
| **MOSI** | données de l'ESP32 vers le module | GPIO23 |
| **MISO** | données du module vers l'ESP32 | GPIO19 |
| **CSN** | sélection du module | GPIO5 |
| **TX** (GDO0) | émission | GPIO21 |
| **RX** (GDO2) | réception | GPIO22 |

## Édition Ethernet & Wi-Fi { #ethernet-wifi }

### Ce qui change dans l'interface

| Où | Ce que vous voyez |
|---|---|
| **Radio** | Le choix des GPIO est remplacé par l'étiquette **GPIO préconfigurées** |
| **Réseau › Connexion** | Le type de carte et le secours Wi-Fi sont remplacés par une tuile de configuration automatique, voir [Passer en Ethernet](#switch-to-ethernet) |

### Passer en Ethernet { #switch-to-ethernet }

Votre boîtier fonctionne d'abord en Wi-Fi. Le passage en Ethernet se fait en quelques clics, une fois l'assistant lancé :

1. **Configurez d'abord votre Wi-Fi.** C'est lui qui prend le relais si le câble Ethernet est débranché. Tant qu'aucun réseau Wi-Fi n'est enregistré, la tuile Ethernet reste grisée et vous propose `CONFIGURER LE WI-FI`.
2. **Branchez le câble Ethernet**, puis dans **Réseau › Connexion**, choisissez **Ethernet**.
3. **Cliquez sur `CONFIGURER L'ETHERNET AUTOMATIQUEMENT`** dans la tuile **Édition Ethernet & Wi-Fi**. Elle choisit pour vous la carte **WT32-ETH01** et active le **secours Wi-Fi**. Vous n'avez rien d'autre à régler.

    <img class="on-glb" width="800" src="../v2/img/boitiers-preassembles-6-clair.webp#only-light" /><img class="on-glb" width="800" src="../v2/img/boitiers-preassembles-6-sombre.webp#only-dark" />

4. **Cliquez sur `ENREGISTRER`.** Sur ce boîtier, vous n'avez **ni type de carte à choisir, ni case à cocher pour confirmer les réglages** : la tuile a déjà fait les deux. Une fenêtre **Passer en Ethernet** s'ouvre à la place et résume la suite en trois étapes : brancher le câble, l'adresse IP qui va changer, puis comment retrouver l'interface. Confirmez avec `PASSER EN ETHERNET`.

    <img class="on-glb" width="600" src="../v2/img/boitiers-preassembles-7-clair.webp#only-light" /><img class="on-glb" width="600" src="../v2/img/boitiers-preassembles-7-sombre.webp#only-dark" />

!!! important "Votre boîtier change d'adresse"

    Il redémarre sur l'Ethernet, et la connexion Ethernet n'est pas la même que la connexion Wi-Fi : votre box internet lui attribue une **autre adresse IP**. La page ouverte ne répondra plus. Le passage peut prendre un peu de temps : patientez un moment, puis rechargez la page si vous étiez sur **http://espsomfyrts.local** (ou le nom d'hôte que vous avez choisi), ou ouvrez cette adresse. Si cette adresse ne s'ouvre pas, cherchez **ESPSomfyRTS** dans la liste des appareils connectés de votre box internet : elle indique la nouvelle adresse IP.

!!! note "Note"

    Si le câble Ethernet est débranché, le boîtier repasse tout seul sur votre Wi-Fi après un court délai, et redevient joignable à son adresse Wi-Fi.

!!! warning "Ne changez pas le type de carte à la main"

    La tuile sélectionne d'office le bon modèle. Choisir un autre type de carte appliquerait une mauvaise assignation des broches (GPIO). En raison des conflits électriques que cela peut engendrer sur les lignes de communication de la puce réseau, **un mauvais paramétrage peut rendre l'interface inaccessible, voire endommager le matériel de façon permanente.**

### Câblage d'usine { #ethernet-wiring }

Pour information, voici les broches (GPIO) du WT32-ETH01 câblées dans votre boîtier.
L'assistant et la tuile **Édition Ethernet & Wi-Fi** les règlent pour vous : ces tableaux ne
servent qu'à comprendre ce que montrent les pages **Radio** et **Réseau**.

| Module radio (CC1101) | Rôle | Broche |
|---|---|---|
| **SCK** | horloge de la liaison SPI | GPIO14 |
| **MOSI** | données de l'ESP32 vers le module | GPIO15 |
| **MISO** | données du module vers l'ESP32 | GPIO4 |
| **CSN** | sélection du module | GPIO12 |
| **TX** (GDO0) | émission | GPIO2 |
| **RX** (GDO2) | réception | GPIO35 |

| Carte réseau | Valeur |
|---|---|
| **Type de puce PHY** | LAN8720 |
| **Adresse PHY** | 1 |
| **Mode d’horloge** | GPIO0 IN |
| **Broche d’alimentation** | GPIO16 |
| **Broche MDC** | GPIO23 |
| **Broche MDIO** | GPIO18 |

## Pour les deux éditions

### Retrouver le réglage manuel { #manual-settings }

Pour un dépannage, cliquez **5 fois rapidement** sur l'étiquette **GPIO préconfigurées** (page
Radio) ou, sur l'édition Ethernet & Wi-Fi, sur le titre de la tuile **Édition Ethernet & Wi-Fi**
(page Réseau). Le réglage manuel réapparaît jusqu'au prochain rechargement de la page.

### Installer un firmware à la main { #manual-install }

Vous n'en avez normalement pas besoin : `GitHub mise à jour` choisit lui-même les bons fichiers.
Si vous installez tout de même à la main, sachez qu'en v2.x il n'existe **pas de fichier propre
aux boîtiers** : les deux éditions sont des ESP32 classiques, sans PSRAM, et prennent les fichiers
`esp32`.

| Pour | Fenêtre ou outil | Fichier à prendre |
|---|---|---|
| le firmware | `Mise à jour Firmware` | `SomfyController.ino.esp32.bin` |
| l'interface | `Mise à jour LittleFS` | `SomfyController.littlefs.bin` (le même pour tous) |
| une installation complète par USB | [Installateur Web](../tools/web-installer.md) | `SomfyController.onboard.esp32.bin.zip` |

Les fenêtres et les fichiers sont détaillés dans [Mettre à jour](../v2/configuration/update.md).

!!! warning "Toujours le fichier `esp32`"

    Ni `esp32wrover`, prévu pour les ESP32 avec PSRAM, ni `esp32c3`, `esp32s2` ou `esp32s3`, prévus
    pour d'autres puces. La fenêtre ne contrôle que le nom, pas le modèle : elle les accepterait.
    Le fichier d'une autre puce rend le boîtier muet jusqu'à un reflashage par USB.

Après une installation par USB, ouvrez la tuile **Boîtier acheté en ligne** : si elle n'affiche
plus **Déjà configuré, rien à faire**, relancez l'assistant (voir [Ce que vous dit la
tuile](#tile-status)).

### Lire le moniteur série { #serial-monitor }

Le moniteur série affiche ce que fait votre boîtier en direct : utile pour un diagnostic, ou si on vous le demande en cas de problème. La page [Journaux du port série](../tools/serial-logs.md) explique pas à pas comment le lire depuis votre navigateur, sans rien installer, avec [web.esphome.io](https://web.esphome.io).

!!! important "Édition Ethernet & Wi-Fi"

    **Le journal reste vide tant que vous n'avez pas cliqué sur `Réinitialiser l'appareil`** dans la fenêtre des journaux. Ce n'est pas une panne : le module USB intégré est relié à la ligne de redémarrage du boîtier. Ce bouton le relance, puis le journal défile, démarrage compris.

    Le boîtier redémarre donc : il quitte le réseau quelques secondes, puis revient. Les autres terminaux série (moniteur de l'IDE Arduino, `screen`, `minicom`…) le font aussi redémarrer dès l'ouverture du port.

---

## Merci pour votre confiance !

Merci d'avoir choisi l'un de ces boîtiers. Votre achat contribue directement au temps que je consacre au développement et au maintien de ce projet.
