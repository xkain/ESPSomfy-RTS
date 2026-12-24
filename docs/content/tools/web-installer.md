# Installateur web

![Installateur web, étape Connexion](tools/img/installateur-web-1){ .on-glb }

Écrit le firmware sur votre ESP32 **par le câble USB, depuis le navigateur**. Il remplace
esptool, PlatformIO et tout autre outil à installer : la page ouvre elle-même le port
série et pilote la puce.

[Ouvrir l'installateur web](https://xkain.github.io/ESPSomfy-RTS/installer/){ .md-button .md-button--primary }

## Pourquoi il existe { #why }

La mise à jour ordinaire d'un appareil déjà en service se fait **depuis son interface**,
par le réseau — l'appareil télécharge sa nouvelle version tout seul. L'installateur web
sert aux cas où cette voie n'existe pas ou ne répond plus :

- **premier montage** : une carte neuve n'a pas encore de firmware, donc pas d'interface ;
- **appareil qui ne démarre plus** : plus de Wi-Fi, plus de page, plus de mise à jour ;
- **changement de lignée** : passer d'une 2.x à une 3.x, ou revenir en arrière ;
- **repartir propre** : effacer une configuration devenue incohérente.

Dans tous les autres cas, la mise à jour par le réseau est plus simple et **ne perd rien**.

## Ce qu'il vous faut { #requirements }

- **Chrome, Edge, Brave, Opera, ou Firefox (à partir de la version 151, mai 2026)**, sur
    ordinateur. Safari ne sait pas parler au port série ; la page vous en avertit et propose
    [web.esphome.io](esphome-installer.md) comme solution de repli. Sur une version de
    Firefox antérieure à 151, c'est le même avertissement qui s'affiche.
- Un **câble USB de données**. Beaucoup de câbles ne portent que l'alimentation : ils
    chargent un téléphone mais ne transportent aucun signal. C'est la première cause d'échec.
- Le **pilote du convertisseur USB-série** de votre carte, CP2102 ou CH340 selon le modèle.

## Avant d'installer, sauvegardez { #back-up-first }

!!! danger "Attention"

    L'installation commence par un **effacement complet de la mémoire**. Tout disparaît :

    | Ce qui est perdu | Conséquence |
    |---|---|
    | Identifiants Wi-Fi | l'appareil repart en point d'accès, à reconfigurer |
    | Équipements déclarés | à redéclarer un par un |
    | Télécommandes appairées et codes tournants | **les moteurs ne répondront plus** tant que l'appairage n'est pas refait |
    | Programmations, groupes, réglages | à ressaisir |

Depuis l'interface de l'appareil, **Appareil › Système › Sauvegarde**, le bouton `Sauvegarder` produit un fichier
qui contient tout cela. Après l'installation, `Restaurer une sauvegarde` au même endroit vous
rend votre installation intacte, codes tournants compris.

Si l'appareil ne démarre plus, cette sauvegarde n'est évidemment plus possible — raison de
plus pour en garder une d'avance.

## Comment ça se passe { #how-it-goes }

L'installateur avance en **quatre étapes**, rappelées en haut de la page : `Connexion`,
`Matériel`, `Version`, `Installation`. Chacune s'affiche à son tour, avec `Retour` pour revenir
à la précédente et `Continuer` pour passer à la suivante.

### 1. Connexion { #connection-step }

Branchez l'appareil, puis cliquez sur `Connecter`. Le navigateur, et non la page, ouvre une
fenêtre qui liste les ports série de votre ordinateur : choisissez le vôtre. L'installateur passe
alors de lui-même à l'étape `Matériel`.

**Aucun port dans la liste ?** Quatre causes, par ordre de fréquence : câble de charge sans
fils de données, pilote USB-série absent, navigateur incompatible, ou appareil branché
*après* l'ouverture de la fenêtre. Changez de câble, vérifiez le pilote, puis réessayez.

### 2. Matériel { #hardware-step }

**Quel matériel installez-vous ?** se lit en deux onglets : **Cartes ESP32** pour les cartes
génériques, **Boîtier officiel** pour les boîtiers que je vends tout montés. Ce second onglet
n'apparaît que sur la page en français, les boîtiers n'étant vendus qu'en France. `Continuer`
reste grisé tant qu'aucune carte n'est choisie.

#### L'onglet Cartes ESP32 { #boards-tab }

![Installateur web, étape Matériel, onglet Cartes ESP32](tools/img/installateur-web-2){ .on-glb }

Chaque carte du catalogue s'affiche avec ses caractéristiques et une **note sur 5 étoiles**,
de la mieux notée à la moins bien notée.

| Carte | Particularité | Note |
|---|---|---|
| ESP32 + PSRAM | double cœur, 520 Ko de mémoire vive, avec PSRAM | 5/5 — Recommandé |
| ESP32-S3 | double cœur, 512 Ko, USB natif | 5/5 — Recommandé |
| ESP32 | double cœur, 520 Ko | 4/5 — Fonctionnel |
| ESP32-C6 | cœur unique, 512 Ko, USB natif | 3/5 — Fonctionnel |
| ESP32-C3 | cœur unique, 400 Ko | 1/5 — Limité |
| ESP32-C5 | cœur unique, 384 Ko, USB natif | 1/5 — Limité |

!!! note "ESP32-C6"

    Toutes les cartes ESP32-C6 de 4 Mo de flash ou plus conviennent, comme les autres puces.
    Voir [Composants](../hardware/components.md).

!!! warning "ESP32-C5"

    Prise en charge limitée, déconseillé : le firmware y dispose de très peu de mémoire de
    travail. Voir [Composants](../hardware/components.md#esp32-c5-devkitc-1).

**Comprendre la note.** Ce lien, sous la grille, déplie l'explication de la note et de ses trois
zones.

![Installateur web, explication de la note](tools/img/installateur-web-3){ .on-glb }

La note additionne quatre caractéristiques matérielles :

| Caractéristique | Points | Pourquoi |
|---|---|---|
| Double cœur | 2 | la pile réseau tourne sur son propre cœur ; sur un cœur unique, elle partage celui de l'application et supporte moins bien la charge |
| Mémoire vive interne | 2 (512 Ko ou plus), 1 (400 Ko ou plus) | la marge avant fragmentation quand plusieurs navigateurs sont connectés |
| USB natif | 1 | installation sans pilote USB-série ; **n'agit pas sur la stabilité du réseau**, seulement sur le confort d'installation |
| PSRAM | 1 | le Wi-Fi et les gros blocs y sont placés, ce qui laisse plus de mémoire interne à la pile réseau ; seule l'entrée ESP32 + PSRAM l'active, le firmware S3 ignore la PSRAM que portent certaines de ces cartes |

Trois zones en découlent :

- **Recommandé (5/5)** : double cœur et mémoire complète, plus un atout de plus
  (USB natif ou PSRAM) ;
- **Fonctionnel (3 ou 4/5)** : un compromis, cœur unique compensé par la mémoire et
  l'USB natif, ou double cœur sans atout de plus ;
- **Limité (2/5 ou moins)** : cœur unique sans vraie compensation, la marge la plus
  faible du catalogue.

Une note basse ne veut pas dire « ne marche pas » : seulement une marge moindre quand
l'appareil est très sollicité.

!!! tip "Le choix de la carte compte"

    Les cartes ESP32 coûtent peu : mieux vaut investir un peu plus dans une carte bien
    notée, sur laquelle ESPSomfy-RTS fonctionnera **confortablement**, plutôt que de
    chercher la moins chère et de composer avec ses limites. Une **ESP32 avec PSRAM (WROVER)**
    ou une **ESP32-S3** (5/5) est le meilleur choix ; une **ESP32** classique (4/5) reste
    un très bon compromis.

#### L'onglet Boîtier officiel { #box-tab }

Réservé aux [boîtiers que je vends tout montés](../boitiers/index.md), comme le rappelle
l'encadré bleu en tête d'onglet : pour une carte assemblée vous-même, restez sur **Cartes ESP32**.

Deux tuiles : **Édition Wi-Fi** et **Édition Ethernet & Wi-Fi**. Il n'y a rien d'autre à
choisir, le matériel étant figé : l'installateur sait déjà quelle image écrire.

![Installateur web, onglet Boîtier officiel](tools/img/installateur-web-4){ .on-glb }

Choisir l'édition Ethernet & Wi-Fi fait apparaître un avertissement : ce modèle demande
de maintenir son bouton-poussoir au début de l'écriture (voir
[le cas particulier](#write-mode) plus bas).

### 3. Version et langue { #version-step }

![Installateur web, étape Version et langue](tools/img/installateur-web-5){ .on-glb }

**Version à installer** propose les **cinq dernières versions publiées**, directement
installables ; celles qui n'ont pas d'image pour le matériel choisi apparaissent grisées. Les
plus anciennes y figurent aussi, grisées et marquées « téléversement manuel » : elles existent
toujours, elles s'installent par
[Téléverser](#upload). Une **pré-version** affiche un avertissement : elle est publiée pour
être essayée, pas pour un usage quotidien.

À côté, **Langue de l'appareil** choisit la langue de l'interface dès le premier
démarrage. La liste est triée par nom de langue, et celle de votre navigateur est
présélectionnée. **Anglais seulement** installe l'appareil tel qu'il sort de l'usine.
L'anglais reste toujours installé, en plus de la langue choisie : c'est la langue de secours de
l'interface.

Ce choix n'apparaît que pour les cartes génériques, et pour les versions qui publient leurs
images de langue. Un boîtier officiel démarre en français ; une version sans images de langue
démarre en anglais. Dans tous les cas, d'autres langues s'ajoutent ensuite depuis
[Gérer les langues](../v3/controller/preferences/languages.md).

Un rappel annonce la suite : l'installation efface complètement l'appareil et prend environ
deux minutes. `Installer` la lance.

### 4. Installation { #installation }

![Installateur web, écriture du firmware](tools/img/installateur-web-9){ .on-glb }

L'étape suit l'installation, **à laisser faire** :

1. **Connexion à l'appareil.** L'installateur ouvre la liaison avec la puce et la
   reconnaît : *Appareil détecté* suivi de son modèle. Si l'image ne prend pas en charge
   cette puce, un message d'erreur l'indique et l'installation s'arrête.
2. **Téléchargement du firmware.** L'image est récupérée par votre navigateur, jamais par
   un serveur intermédiaire.
3. **Effacement de la mémoire flash.** Toute la mémoire est effacée, comme annoncé plus
   haut : la sauvegarde doit donc avoir été faite **avant** de lancer l'installation.
4. **Écriture du firmware.** Une barre et un pourcentage suivent l'écriture. Si vous avez
   choisi une langue, son image est écrite juste après, dans la même installation.
   **Ne débranchez pas l'appareil et ne fermez pas l'onglet** avant la fin.

Le lien `Voir les journaux` déroule le détail technique de chaque événement, et son bouton
`Télécharger` en fait un fichier texte, utile à joindre à une demande d'aide si l'installation
échoue. En cas d'échec, `Fermer` ramène à l'étape `Version`.

!!! note "« Impossible de se connecter à l'appareil »"

    Réessayez, ou maintenez le bouton **BOOT** de la carte enfoncé pendant que vous
    cliquez sur `Installer`. Sur le boîtier Wi-Fi & Ethernet, c'est le bouton-poussoir
    sous le boîtier (voir [le cas particulier](#write-mode)).

### Installation terminée { #done }

![Installateur web, installation terminée](tools/img/installateur-web-10){ .on-glb }

L'appareil redémarre de lui-même. N'ayant plus d'identifiants Wi-Fi, il ouvre après quelques
secondes son **[point d'accès de secours](../help/access-point.md)**, nommé d'après son nom
d'hôte : `ESPSomfyRTS` par défaut. Connectez-vous-y pour lancer l'assistant de premier
démarrage, puis restaurez votre sauvegarde.

`Console série` ouvre la [console](#logs) pour suivre ce premier démarrage ;
`Recommencer` revient à l'étape `Connexion`.

## Cas particulier du boîtier Wi-Fi & Ethernet { #write-mode }

Ce modèle n'entre pas seul en mode écriture. **Maintenez le bouton poussoir sous le boîtier
enfoncé** avant de cliquer sur `Installer`, relâchez-le une fois l'effacement terminé et
l'écriture commencée. À la fin, il quitte ce mode en redémarrant de lui-même.

## Téléverser un fichier { #upload }

`Retour` depuis l'étape `Matériel` ramène à l'étape `Connexion`, devenue **Appareil
connecté**. Elle propose alors `Continuer`, `Téléverser`, et deux boutons à icône : **Journaux**
(la [console série](#logs)) et **Déconnecter**.

![Installateur web, appareil connecté](tools/img/installateur-web-6){ .on-glb }

`Téléverser` sert à installer un fichier que vous avez téléchargé vous-même : une version
grisée dans la liste, ou une image que vous avez construite. Seules les **images
complètes** conviennent : elles contiennent l'amorceur, la table de partitions, le firmware
de secours (en v3), le firmware et l'interface, et s'écrivent donc correctement quoi qu'il y
ait déjà sur la puce. L'archive `.zip` se donne telle quelle, inutile de l'extraire.

La fenêtre **Installer un fichier** a deux onglets, **Images v3.x** et **Images v2.x**. Ils
ne filtrent rien : ils expliquent seulement la convention de nommage du fichier que vous tenez.
Le bon onglet s'ouvre tout seul quand vous choisissez un fichier. `Installer` lance ensuite
la même [étape Installation](#installation).

### Comprendre le nom d'un fichier { #file-names }

Le **modèle de puce est déduit du nom du fichier** : gardez le nom d'origine. S'il ne
dit rien, l'installation est refusée plutôt que devinée, car écrire l'image d'un
ESP32-C3 sur un ESP32 ne produirait qu'un appareil muet.

**Images v3.x** : le terme repère est **factory**.

![Installateur web, images v3.x](tools/img/installateur-web-7){ .on-glb }

```text
ESPSomfyRTS_[1]_factory_[2]_[3].zip
```

1. **Version** de l'image, par exemple `v3.0.0` ;
2. **Carte** : `esp32`, `esp32psram`, `esp32c3`, `esp32c5`, `esp32c6` ou `esp32s3` ;
3. **Option** : `BOX_wifi` ou `BOX_eth`, réservé à mes boîtiers. Cette partie est
   **absente** des images pour cartes génériques, et une future variante matérielle
   pourra occuper cette même position.

Exemples : `ESPSomfyRTS_v3.0.0_factory_esp32.zip` (carte générique),
`ESPSomfyRTS_v3.0.0_factory_esp32_BOX_wifi.zip` (boîtier Wi-Fi).

**Images v2.x** : le terme repère est **onboard**.

![Installateur web, images v2.x](tools/img/installateur-web-8){ .on-glb }

```text
SomfyController.onboard.[1]_[2].bin.zip
```

1. **Carte** : `esp32`, `esp32wrover`, `esp32c3`, `esp32s2` ou `esp32s3` ;
2. **Mémoire** flash, `4mb` ou `8mb`. Présente sur les seules images ESP32-S3,
   absente partout ailleurs (et le `_` qui la précède avec elle).

Exemples : `SomfyController.onboard.esp32c3.bin.zip`,
`SomfyController.onboard.esp32s3_4mb.bin.zip`.

## Les journaux série { #logs }

Le bouton à icône de terminal, **Journaux**, à l'étape `Connexion` une fois l'appareil connecté,
ou `Console série` en fin d'installation, ouvre une console qui affiche, horodatée, **tout ce
que l'appareil écrit sur le port série** : le même flux qu'un moniteur série d'IDE.

![Installateur web, console série](tools/img/installateur-web-11){ .on-glb }

C'est l'outil de diagnostic quand rien d'autre ne répond : un appareil qui redémarre en
boucle, qui n'obtient pas d'adresse IP ou qui plante au démarrage le dit ici.

Quatre commandes : `Réinitialiser l'appareil` (le redémarre sans le débrancher, pratique
pour voir le démarrage depuis la première ligne), `Télécharger` le journal en fichier
texte, `Effacer` l'affichage, `Arrêter` la lecture pour libérer le port. Le point vert, en bas
à gauche, clignote tant que la lecture est en cours.

!!! note "Note"

    Le port série ne se partage pas. Tant que la console est ouverte, aucune installation
    n'est possible — et inversement. La page ferme la console d'elle-même quand vous lancez
    une installation.

## Ce qui ne quitte pas votre ordinateur { #stays-local }

Le firmware est téléchargé depuis le site vers **votre navigateur**, puis écrit directement
sur l'ESP32 par le câble. Il ne transite par aucun serveur intermédiaire, et rien de ce que
l'appareil raconte dans les journaux n'est envoyé nulle part.

## Si cet installateur ne fonctionne pas { #if-it-fails }

Votre carte n'est pas détectée, l'écriture échoue en cours de route, ou rien ne se passe malgré
un bon câble ? Il existe une **seconde voie**, indépendante de cette page : l'outil de flashage du
projet ESPHome, **web.esphome.io**. Elle écrit la même image, avec ses propres écrans.

La procédure complète, pas à pas, est sur la page
[Installateur de secours : web.esphome.io](esphome-installer.md).
