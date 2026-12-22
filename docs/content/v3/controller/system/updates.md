# Mises à jour du firmware

Les mises à jour se font depuis l'onglet **Mises à jour** de la page **Appareil › Système** — voir
[Système](index.md#update). Il montre où en est votre appareil et permet de lancer une mise à jour.

## La tuile « Version installée » { #installed-version }

La tuile affiche en grand le numéro de la version installée, puis une ligne d'**état** :

| État | Ce que montre la tuile |
|---|---|
| **Votre système est à jour** | rien à faire ; le moment de la dernière vérification suit (*vérifié il y a 5 min*) |
| **Mise à jour disponible** | la version installée, une flèche, puis la version proposée ; un lien **notes de version** en ouvre le texte, et un bouton `Installer v3.0.1` lance l'installation |
| **Recherche automatique désactivée** | **Me prévenir des mises à jour** est à `Non` dans la tuile **Vérification automatique** (voir [Système](index.md#update)) : aucune vérification n'est faite à l'ouverture, seul `Vérifier maintenant` en lance une |
| **Impossible de vérifier** | ce navigateur n'atteint pas le catalogue des versions publiées en ligne |

Quand une mise à jour est disponible, elle s'annonce aussi **hors de cette page** :

* une notification *v3.0.1 disponible*, avec `Plus tard` et `Voir`. Elle ne revient pas pour la
    même version une fois l'un des deux boutons touché, dans ce navigateur ;
* un encart **Mise à jour disponible** en bas de la barre latérale (dans le menu sur téléphone),
    avec un bouton `Voir` ; barre repliée, il ne reste que son icône, marquée d'un point rouge ;
* sur téléphone, un point rouge sur le bouton du menu et sur l'entrée **Système** du menu.

Tout disparaît dès que l'appareil est à jour.

Deux voies permettent de mettre à jour :

* **En ligne**, dans la tuile **Version installée** : le bouton d'installation quand une version
    est disponible, ou la ligne **Choisir une autre version**. L'appareil est mis à jour avec une
    version publiée par le projet. C'est la voie recommandée. Voir
    [Mise à jour en ligne](#online) ;
* **À la main**, dans la tuile **Installation manuelle** : **Installer depuis un fichier**, quand
    vous envoyez vous-même un fichier, par exemple faute d'Internet sur le navigateur utilisé. Voir
    [Mise à jour manuelle](#manual).

Dans les deux cas, une **sauvegarde** de la configuration actuelle est proposée automatiquement
avant de lancer l'installation, sauf depuis un téléphone ou une tablette, où le téléchargement
d'un fichier est moins pratique : faites-la alors vous-même depuis l'onglet
[Sauvegarde](index.md#backup).

L'interface web est **intégrée au firmware** : il n'y a qu'**un seul fichier** à installer, et
l'interface est mise à jour du même coup. Vos équipements, groupes, pièces, plannings, etc. ne sont
**jamais réécrits** par une mise à jour.

!!! warning "Avertissement"

    Une fois lancée, l'installation ne peut **plus être interrompue** avant son terme : aucun
    bouton Annuler n'est proposé pendant l'écriture, parce qu'il n'y a de toute façon plus rien à
    annuler côté appareil. Gardez-le sous tension jusqu'à la fin.

## Mise à jour en ligne (recommandée) { #online }

**Choisir une autre version** ouvre la fenêtre **Mise à jour Logicielle**, qui liste les versions
publiées sur le projet. Seules sont proposées celles qui existent **pour votre carte** et pour la
**table de partitions** de votre appareil.

![Fenêtre Mise à jour Logicielle](v3/img/systeme-fen-github){ .on-glb }

!!! info "Il faut un accès à Internet, mais depuis votre navigateur"

    La vérification, le téléchargement de la version et la lecture de ses notes se font depuis
    **le navigateur** de l'ordinateur ou du téléphone avec lequel vous ouvrez l'interface : il va
    chercher les fichiers publiés par le projet sur son site (GitHub Pages), puis les envoie à
    l'appareil sur votre réseau local. **L'appareil lui-même ne se connecte plus à GitHub
    directement depuis la v3.0.0.**

    Il faut donc que ce navigateur ait **accès à Internet *et* à l'appareil en même temps**. Ce n'est
    pas le cas, par exemple, quand votre téléphone est connecté au
    [point d'accès de secours](../../../help/access-point.md) de l'appareil, qui n'a pas d'Internet.
    Le bloc affiche alors **Impossible de vérifier** : passez par
    l'[installation depuis un fichier](#manual).

| Type | Tag / Nom | Utilisation recommandée |
| :--- | :--- | :--- |
| **Stable** | `vX.Y.Z` | Officielle, testée pour un usage quotidien. |
| **Pré-version** | `vX.Y.Z-beta.N`, `vX.Y.Z-rc.N` | Pour essayer les correctifs avant la sortie officielle. |

La liste en ligne garde les **cinq dernières versions stables**, les **trois dernières
pré-versions** et la version de développement. Elle n'est pas limitée aux versions plus récentes :
revenir à une version antérieure est proposé aussi (sans descendre en dessous de la v3.0.0), et la
fenêtre de confirmation le signale alors comme un retour en arrière. Réinstaller la version déjà en
place est également possible : sa tuile porte le badge **Installée** et le bouton s'intitule alors
`Réinstaller`. La version stable la plus récente porte le badge **Dernière**.

Le rappel de « mise à jour disponible » dépend de ce qui est installé :

| Version installée | Rappel pour |
| :--- | :--- |
| **Stable** ou **développement** | une version stable plus récente |
| **Pré-version** (bêta, rc) | une pré-version ou une version stable plus récente |

Une pré-version se classe avant la version finale du même numéro (`beta` < `rc` < finale) : un
appareil en `v3.0.0-beta.1` est donc prévenu de la sortie de la `v3.0.0`.

Les notes de la version choisie s'affichent sous les versions ; `Lire l'annonce sur GitHub` ouvre
la page de la release. Elles sont publiées avec le catalogue. Sur téléphone, toucher les notes les
ouvre dans un panneau, en grand. Quand une mise à jour est disponible, le lien de la tuile
**Version installée** ouvre les notes de la version proposée dans un panneau latéral.

![Panneau Notes de version](v3/img/systeme-fen-notes){ .on-glb }

### Canal Production ou Développeur { #channel }

Dans la colonne de gauche de la fenêtre, le choix **Canal** propose deux listes (sur téléphone, dans
le menu ⋮ en haut de la fenêtre) :

![Choix du canal](v3/img/systeme-fen-canal){ .on-glb }

| Canal | Ce que la liste propose |
| :--- | :--- |
| `Production` | les versions **stables** seulement |
| `Développeur` | en plus, les **pré-versions** et, en tête, la **dernière version de développement**, construite automatiquement |

La fenêtre s'ouvre sur le canal de la version installée : `Production` pour une version stable,
`Développeur` pour une pré-version ou une version de développement, sans confirmation. Installer
ensuite une version stable ramène l'appareil sur `Production`.

Le canal n'est **jamais mémorisé**. Passer de `Production` à `Développeur` demande **à chaque fois
une confirmation**, car ces versions peuvent rendre l'appareil inutilisable et exiger un **reflash
par USB** : vous en assumez seul la responsabilité. Si aucune pré-version ni version de
développement n'existe pour votre appareil, un message vous le dit. Une version de développement n'a
pas de numéro comparable aux autres : elle ne propose ni réinstallation ni retour en arrière.

!!! warning "Une version de développement n'est pas une pré-version"

    | | **Pré-version** (`vX.Y.Z-beta.N`, `-rc.N`) | **Développement** |
    | :--- | :--- | :--- |
    | **Origine** | une version **publiée** sur le dépôt, destinée à être essayée avant la sortie officielle | un **build automatique** du code le plus récent, refait à chaque modification du firmware |
    | **Test** | pas entièrement testée, mais **identifiée et annoncée** avec ses notes de version | **jamais testée** : elle peut contenir un travail en cours |
    | **Identifiant** | un numéro de version portant le suffixe `-beta.N` ou `-rc.N` | la version de base suivie du **code court du commit** |
    | **Où la trouver** | canal `Développeur` | canal `Développeur`, en tête de liste |
    | **Avertissement** | « version bêta préliminaire qui n'a pas été entièrement testée » | « version de développement non testée : sauvegardez votre configuration avant d'installer » |
    | **Notes de version** | la page de la release | les notes publiées avec cette version de développement |

    Une pré-version est un **jalon que vous pouvez suivre** : elle reste en ligne et porte un numéro. La
    version de développement est une **photo mouvante** du travail en cours : elle change à chaque
    nouveau build, et elle n'est utile que pour essayer un correctif précis ou aider à tester.
    **Sauvegardez votre configuration avant de l'installer**, et préférez la Stable pour un usage
    quotidien.

!!! important "Important"

    **Prenez le temps de lire les notes de version avant d'installer.** Une mise à jour ne se
    limite pas à des correctifs discrets : elle peut renommer, déplacer ou changer le
    comportement par défaut d'un réglage que vous utilisez déjà. Sauter cette lecture,
    c'est risquer de découvrir le changement a posteriori, une fois un équipement ou un réglage
    visiblement différent de ce que vous attendiez, sans savoir pourquoi.

Un bandeau d'avertissement apparaît aussi si la version sélectionnée est une pré-version ou une
version de développement.

### Le déroulement de l'installation { #install-steps }

Après le clic sur **Mettre à jour**, une fenêtre vous demande de confirmer. Son texte change selon
le cas : mise à jour, **réinstallation**, ou **retour en arrière** — ce dernier rappelle que la
configuration sera relue par un firmware plus ancien, et qu'il faut avoir téléchargé la
sauvegarde.

Si vous êtes sur un ordinateur, la sauvegarde est téléchargée à ce moment. L'installation suit
alors **trois étapes**, avec une seule barre de progression qui repart de zéro à chacune :

| Étape | Ce qui se passe |
| :--- | :--- |
| **1. Téléchargement** | le navigateur récupère l'image de votre carte et en vérifie la taille |
| **2. Installation** | l'appareil redémarre sur le [firmware de secours](rescue-firmware.md), qui reçoit l'image et l'écrit |
| **3. Redémarrage** | l'appareil redémarre sur la nouvelle version ; la barre cède la place à un message d'attente |

![Écran d'installation](v3/img/systeme-fen-installation){ .on-glb }

À l'étape 3, l'interface attend le retour de l'appareil, puis **renvoie le pack de la langue
active**, car les libellés d'une langue téléchargée peuvent ne plus correspondre à la nouvelle
version. La langue d'origine n'a pas besoin de ce renvoi : elle est intégrée au firmware. Si ce
renvoi échoue, un message l'indique : le pack se réinstalle ensuite depuis
[Gérer les langues](../preferences/languages.md). L'installation se termine par un message de
réussite, et la page se recharge d'elle-même.

Si la version installée apporte un autre [firmware de secours](rescue-firmware.md#update),
l'interface l'envoie aussi, juste avant ce message (« Mise à jour du firmware de secours… »).

!!! note "Ce que l'appareil vérifie, et comment il se protège"

    * **Empreinte** : le navigateur envoie avec l'image son empreinte SHA-256, lue dans la
      liste en ligne. L'appareil la recalcule pendant l'écriture et **refuse** de rendre l'image
      démarrable si elles diffèrent.
    * **Compatibilité** : l'image porte un repère qui indique la table de partitions pour laquelle
      elle a été bâtie. L'appareil refuse une image qui ne correspond pas à la sienne.
    * **Firmware de secours** : l'image est reçue et écrite par le [firmware de secours](rescue-firmware.md),
      un programme à part que l'installation ne touche jamais. Si l'envoi est coupé ou l'image
      refusée, l'appareil reste sur le firmware de secours, prêt pour un nouvel essai.
    * **Retour automatique** : la nouvelle version n'est considérée comme valide qu'après **60
      secondes** de fonctionnement avec un accès possible (réseau ou point d'accès). Si elle plante
      avant, l'appareil **revient sur le firmware de secours**, d'où l'on réinstalle une version.
    * **Garde-fou** : si l'appareil ne répond pas dans les **trois minutes** après l'envoi, la fenêtre
      se débloque et affiche une erreur, au lieu de rester bloquée.

## Mise à jour manuelle (fichier local) { #manual }

Utile quand le navigateur n'atteint pas la liste en ligne, ou pour installer une version qui
n'est plus listée. **Installer depuis un fichier** ouvre la fenêtre **Mise à jour manuelle** :
vous y déposez le fichier **Firmware**, le programme complet de l'appareil — radio, réseau, MQTT,
plannings, et l'interface web qu'il contient.

![Fenêtre Mise à jour manuelle](v3/img/systeme-fen-manuelle){ .on-glb }

!!! note "Il n'y a plus de fichier « Littlefs / application »"

    Dans le firmware d'origine (rstrouse) et dans les dernières versions v2.x.x, l'interface web était un
    second fichier, appelé **« Application »** ou **« LittleFs »**, à téléverser séparément. Ce
    n'est plus le cas : l'interface est **compilée dans le firmware**.

Le fichier se récupère sur la page [Releases](https://github.com/xkain/ESPSomfy-RTS/releases) du
projet. Un lien direct est fourni dans la fenêtre.

### Reconnaître le bon fichier { #right-file }

Chaque release GitHub contient plusieurs fichiers, un par carte/puce — mieux vaut s'assurer
d'avoir le bon avant de téléverser. L'interface affiche et surligne elle-même le nom attendu
pour votre appareil, mais voici comment il est construit :

```
ESPSomfyRTS_[1: vX.X.X]_ota_[2: carte][3: suffixe].bin
```

1. **Version** — par exemple `v3.0.1`.
2. **Carte** — la puce détectée : `esp32`, `esp32psram` (ESP32 d'origine avec PSRAM),
    `esp32s3`, `esp32c3` ou `esp32c6`.
3. **Suffixe** *(absent sur une carte générique courante)* — `_BOX_wifi` ou `_BOX_eth` pour
    un boîtier officiel ; une variante technique (ex. taille de flash) pour certaines cartes
    qui en ont plusieurs déclinaisons.

> Exemple générique : `ESPSomfyRTS_v3.0.1_ota_esp32.bin`
>
> Exemple boîtier : `ESPSomfyRTS_v3.0.1_ota_esp32_BOX_eth.bin`

!!! note "Les autres fichiers d'une release"

    Une release contient aussi des fichiers qui **ne servent pas à la mise à jour** et que cette
    fenêtre refuse :

    * `ESPSomfyRTS_vX.X.X_factory_….zip` : les images complètes de l'[Installateur
      Web](../../../tools/web-installer.md), pour une première installation par USB ;
    * `installer_vX.X.X_fs_<langue>_4mb.zip`, avec leur index `installer_vX.X.X_fs_langs.json` :
      les images de langue que l'Installateur Web écrit à la suite du firmware quand vous
      choisissez une langue ;
    * `symbols_vX.X.X_elf.zip` : de quoi décoder un plantage relevé dans l'onglet Dépannage ;
    * `translation_vX.X.X_<code>.json.gz` : les packs de langue, à importer à la main.

    Le fichier `ESPSomfyRTS_vX.X.X_rescue_<carte>.bin` est accepté lui aussi : il ne remplace
    que le [firmware de secours](rescue-firmware.md#update), sans toucher au firmware principal.

    Pour mettre à jour le firmware, c'est le fichier `_ota_` qu'il faut.

### Contrôles avant envoi { #checks }

Plusieurs vérifications bloquent un envoi incompatible avant même qu'il ne parte :

* le nom doit commencer par `ESPSomfyRTS_` et finir en `.bin` ;
* un fichier `SomfyController...` (ancien nommage v2.x.x) est reconnu et refusé avec un
    message explicite ;
* le **contenu** du fichier est aussi contrôlé : il doit porter le repère de la table de
    partitions de l'appareil. Un fichier v2.x.x renommé au format v3 ne passerait pas ce
    second contrôle non plus. Ce cas de figure (changement de version majeure) est justement
    celui que couvre l'[Installateur Web](../../../tools/web-installer.md).

Contrairement à la mise à jour en ligne, aucune empreinte n'est fournie : seul ce repère est
contrôlé. Les protections de l'appareil (écriture par le [firmware de secours](rescue-firmware.md),
validation après 60 secondes, retour automatique) restent, elles, identiques.

Il y a une seule barre de progression ; une fois le transfert terminé et validé, l'appareil
redémarre et un message d'attente reste affiché jusqu'à son retour. La page se recharge alors
d'elle-même. Contrairement à la mise à jour en ligne, le **pack de langue n'est pas renvoyé** : si
des libellés de l'interface paraissent manquants après l'installation, réinstallez-le depuis
[Gérer les langues](../preferences/languages.md).
