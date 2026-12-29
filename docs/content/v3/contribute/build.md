# Compiler le firmware

L'[installateur web](../../tools/web-installer.md) écrit un firmware déjà compilé : c'est la
voie normale. Cette page s'adresse à ceux qui veulent le construire eux-mêmes, pour essayer une
modification, suivre la branche `main` ou préparer une *pull request*.

## Ce qu'il vous faut { #requirements }

| Outil | Rôle |
|---|---|
| **Git** | récupérer le dépôt |
| **Python 3** | PlatformIO et les scripts de construction |
| **PlatformIO** | compiler : en ligne de commande (`pip install platformio`) ou l'extension VS Code |
| **esptool** | assembler et écrire l'image (`pip install esptool`) |
| Un **câble USB de données** et le pilote de la carte | voir [Ce qu'il vous faut](../../tools/serial-logs.md#requirements) |

Trois outils sont facultatifs : `zopfli` (`pip install zopfli`), `esbuild` et `cwebp`. Ils
réduisent l'interface intégrée au firmware et vérifient sa CSS. Sans eux, la compilation passe
avec un avertissement.

```bash
git clone https://github.com/xkain/ESPSomfy-RTS.git
cd ESPSomfy-RTS
pip install platformio esptool zopfli
```

## Choisir l'environnement { #environments }

Un environnement PlatformIO correspond à une carte. Le firmware de secours, lui, se compile par
famille de puce : c'est la colonne **Secours**.

| Carte | Firmware | Secours | Chargeur |
|---|---|---|---|
| ESP32 générique | `esp32` | `esp32` | `0x1000` |
| ESP32 avec PSRAM (WROVER) | `esp32psram` | `esp32` | `0x1000` |
| ESP32-C3 | `esp32c3` | `esp32c3` | `0x0` |
| ESP32-S3 | `esp32s3` | `esp32s3` | `0x0` |
| ESP32-C6 | `esp32c6` | `esp32c6` | `0x0` |
| ESP32-C5 | `esp32c5` | `esp32c5` | `0x2000` |
| [Boîtier officiel](../../boitiers/fiche-v3.md) Wi-Fi | `box_wifi` | `esp32` | `0x1000` |
| [Boîtier officiel](../../boitiers/fiche-v3.md) Ethernet | `box_eth` | `esp32` | `0x1000` |

Toutes les cartes ont la même table de partitions de 4 Mo, quelle que soit la taille réelle de
leur mémoire flash. La langue d'usine est l'anglais, sauf sur les boîtiers officiels (français) ;
les autres se téléchargent depuis l'interface.

!!! warning "L'environnement `esp32_dev`"

    Il sert à faire tourner l'interface depuis un autre ordinateur pendant le développement, et
    ajoute des traces. Ne diffusez jamais un firmware compilé avec.

## Compiler { #compile }

Deux programmes, avec l'environnement de la carte (ici un ESP32 générique) :

```bash
pio run -e esp32
pio run -d install -e esp32
```

La première commande compile le firmware : `.pio/build/esp32/firmware.bin`. La seconde compile le
[firmware de secours](../controller/system/rescue-firmware.md) :
`install/.pio/build/esp32/firmware.bin`. L'interface web est construite au passage depuis
`data-dev/` et intégrée au firmware : il n'y a pas d'image de système de fichiers à écrire.

Un firmware compilé chez vous porte le commit dans sa version, par exemple `v3.0.0-a1b2c3d`, suivi de
`-dirty` si des modifications n'étaient pas enregistrées dans git. L'interface l'affiche comme une
version de **développement**.

!!! tip "ESP32-C6 et ESP32-C5"

    Le C6 et le C5 utilisent une autre plateforme PlatformIO que les autres puces. Après une
    compilation pour une autre puce, `pio run -e esp32c6` (ou `esp32c5`) échoue en quelques
    secondes (`TypeError`) : lancez `pio pkg install -e esp32c6` (ou `esp32c5`), puis recompilez.

Avant de compiler, des scripts vérifient les fichiers de langue, la table de partitions et le
format de la configuration. Quand l'un d'eux arrête la compilation, son message et la marche à
suivre sont dans [tools/README.md](https://github.com/xkain/ESPSomfy-RTS/blob/main/tools/README.md#when-the-build-stops).

## Première installation { #first-install }

Une carte neuve, ou qui portait un autre firmware, reçoit une **image complète** : chargeur,
table de partitions, firmware de secours et firmware, réunis dans un seul fichier. C'est ce que
fait l'installateur web.

!!! danger "Tout est effacé"

    Comme avec l'installateur web, la mémoire de la carte est entièrement effacée : réglages,
    équipements et appairages compris. Sur un appareil déjà en service,
    [sauvegardez](../controller/system/index.md) d'abord, ou passez par la
    [mise à jour](#update).

**1. Préparer la sélection du démarrage.** Le script écrit `otadata.bin` et affiche les trois
adresses dont la suite a besoin :

```bash
python3 tools/factory_layout.py partitions_common_4mb.csv otadata.bin
```

Il affiche `0xe000 0x10000 0x140000` : sélection du démarrage, firmware de secours, firmware.

**2. Assembler l'image.** Le premier nombre est l'adresse du chargeur, prise dans la colonne
**Chargeur** du tableau (`0x1000` pour un ESP32, `0x2000` pour un ESP32-C5, `0x0` pour les autres) :

```bash
esptool --chip esp32 merge-bin -o factory.bin \
  0x1000 .pio/build/esp32/bootloader.bin \
  0x8000 .pio/build/esp32/partitions.bin \
  0xe000 otadata.bin \
  0x10000 install/.pio/build/esp32/firmware.bin \
  0x140000 .pio/build/esp32/firmware.bin
```

**3. Effacer la carte et écrire l'image**, toujours à l'adresse `0x0`, quelle que soit la puce :

```bash
esptool --chip esp32 erase-flash
esptool --chip esp32 write-flash 0x0 factory.bin
```

Pour les autres puces, remplacez `esp32` par `esp32c3`, `esp32s3` ou `esp32c6` dans `--chip` et
dans les chemins. La carte redémarre ensuite comme après l'installateur web : sur son
[point d'accès](../../help/access-point.md).

!!! note "esptool 4"

    Les commandes ci-dessus suivent esptool 5. Avec une version 4, écrivez `merge_bin`,
    `erase_flash` et `write_flash`.

!!! tip "Aucun port, ou « port occupé » ?"

    Les causes sont les mêmes que pour lire le port série : câble qui ne fait que charger,
    pilote absent, droits sous Linux, console restée ouverte. Voir
    [Journaux du port série](../../tools/serial-logs.md#nothing-shows).
    Si la carte ne passe pas en mode d'écriture, maintenez son bouton **BOOT** enfoncé au début
    de l'écriture.

## Mettre à jour une carte déjà installée { #update }

Sur un appareil qui tourne déjà en v3, seul le firmware change : il n'y a ni câble ni effacement.
Dans **Système**, tuile **Installation manuelle**, **Installer depuis un fichier**, puis déposez
`.pio/build/<environnement>/firmware.bin`. Les réglages sont conservés. Le détail est dans
[Mise à jour manuelle](../controller/system/updates.md#manual).

Par le câble, le bouton **Upload** de PlatformIO (ou `pio run -e esp32 -t upload`) écrit le
firmware à sa place, sans toucher au firmware de secours. Il ne convient donc qu'à une carte qui
a déjà reçu une première installation complète.

## Pages liées { #related }

* [Installateur web](../../tools/web-installer.md)
* [Firmware de secours](../controller/system/rescue-firmware.md)
* [Journaux du port série](../../tools/serial-logs.md)
* [Proposer votre travail](index.md#propose)
