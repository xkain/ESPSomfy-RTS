# La recherche

La barre latérale porte une recherche qui trouve tout ce que contient l'interface : une page, un
onglet, un réglage, un équipement, un groupe, une pièce, une scène ou un planning. Elle accepte
aussi un **code de tuile**, comme `9.8`, qui mène droit à un réglage précis, dans n'importe quelle
langue.

![Recherche du code 9 : la page Radio, puis ses tuiles numérotées](v3/img/recherche-code){ .on-glb width="247" }

## Ouvrir la recherche { #open }

Le champ `Rechercher…` est en haut de la barre latérale. La touche `/` ou ++ctrl+k++ y place le
curseur d'où que vous soyez ; `/` reste sans effet quand vous êtes en train de remplir un champ.

| Écran | Où est la recherche |
|---|---|
| Ordinateur, barre dépliée | en haut de la barre |
| Ordinateur, barre repliée | la loupe : un clic, ou la touche `/`, déplie la barre et y place le curseur. La barre reste ensuite dépliée, comme si vous l'aviez choisi dans [Préférences › Apparence](controller/preferences/index.md#sidebar) |
| Téléphone (sous 768 px) | en haut du menu ☰ ; les raccourcis clavier n'y servent pas |

## Chercher par nom { #by-name }

Tapez un ou plusieurs mots : la casse et les accents ne comptent pas, et chaque mot doit se
retrouver dans le résultat. Les résultats se rangent par catégorie, quatre par catégorie, avec un
bouton `Tout voir` quand il y en a plus.

| Catégorie | Ce que la recherche lit | Exemple |
|---|---|---|
| **Pages** | le nom des pages et de leurs onglets | « émission » trouve **Radio › Émission** |
| **Équipements** | le nom, la pièce et le type | « cuisine » trouve **Fenêtre évier** et **Porte-fenêtre**, rangés dans la pièce Cuisine |
| **Groupes** | le nom, la pièce et le nom des équipements membres | « évier » trouve aussi les groupes qui contiennent **Fenêtre évier** |
| **Pièces** | le nom | « cuisine » trouve la pièce **Cuisine** |
| **Scènes** | le nom et le nom des équipements de la scène | « sieste » trouve la scène **Sieste** |
| **Plannings** | l'équipement ou la scène visé, le nom et les heures | « 07:30 » trouve les plannings de 7 h 30 |
| **Réglages** | le titre de chaque tuile, avec sa page et son onglet | « puissance » trouve **Fréquence et puissance**, *Radio › Émission* |

Le nom d'un équipement, d'un groupe ou d'une scène suivi du nom d'un onglet mène directement à cet
onglet : « évier réglages » propose **Fenêtre évier › Réglages**.

### Ce qu'ouvre un résultat { #open-result }

| Résultat | Ce qui s'ouvre |
|---|---|
| Page | la page, sur l'onglet indiqué |
| Réglage | la page et l'onglet de la tuile, déplie au besoin les réglages manuels qui la cachent, puis la tuile s'allume un instant |
| Équipement, groupe | sa [fenêtre de commande](dashboard/control-window.md), sans quitter la page en cours ; la roue dentée au bout de la ligne ouvre plutôt ses réglages |
| Pièce | la page **Habitation**, filtrée sur cette pièce |
| Scène, planning | sa fiche |

Au clavier : ++arrow-up++ et ++arrow-down++ passent d'un résultat à l'autre, ++enter++ ouvre le
résultat en surbrillance, ++shift+enter++ ouvre les réglages d'un équipement ou d'un groupe, ++esc++
efface la recherche, puis quitte le champ.

## Les codes de tuiles { #codes }

Chaque tuile de l'interface porte un code fixe, par exemple `9.8` : le premier nombre est la
page, le second la tuile dans cette page.

Un titre de tuile change avec la langue, et parfois d'une version à l'autre ; deux tuiles de
pages différentes peuvent aussi porter le même titre (**Comportement**, **Récapitulatif**). Le code,
lui, est court, identique dans toutes les langues, et ne désigne qu'une tuile. Il sert surtout à
demander ou à donner de l'aide : « tapez 9.8 dans la recherche » mène au bon réglage, que l'interface
soit en français, en anglais ou en allemand.

Les codes sont masqués par défaut. Pour les afficher dans une petite pastille en haut à droite de
chaque titre, passez **Codes de tuiles** à `Oui` dans
[Préférences › Apparence](controller/preferences/index.md#appearance), tuile **Mode d'affichage**,
puis enregistrez. Ce choix est propre au navigateur, pas à l'appareil. Masqués ou non, un code
tapé dans la recherche fonctionne, et les résultats de la catégorie **Réglages** rappellent le
leur au bout de la ligne.

### Taper un code { #type-a-code }

Tapez le code dans la recherche, avec un point ou une virgule (`9.8` ou `9,8`) :

| Vous tapez | La recherche propose |
|---|---|
| `9.8` | la tuile **Fréquence et puissance** : la page **Radio** s'ouvre sur l'onglet **Émission**, déplie les réglages manuels qui la cachent, et la tuile s'allume un instant |
| `9` | la page **Radio**, puis toutes ses tuiles numérotées, de `9.1` à `9.18` (capture ci-dessus) |
| `13.5` | la tuile **Temps de course**, puis la liste de vos équipements : elle appartient à un équipement précis, choisissez lequel, par exemple **Fenêtre évier** |

Quand les pastilles sont affichées, survolez celle d'un titre (ou touchez-la sur téléphone) : une
bulle rappelle le code à taper.

Une tuile que votre appareil n'affiche pas reste dans les résultats, grisée, avec la mention
*absente sur cet appareil* ; une tuile masquée par un autre réglage est signalée au lieu d'être
ouverte.

### Le lien direct { #link }

Ajoutez `#ref/` et le code à l'adresse de l'appareil : `http://192.168.1.40/#ref/9.8` ouvre la
même tuile, et `http://192.168.1.40/#ref/13.5` ouvre la recherche sur le choix de l'équipement.
Si l'interface est protégée par un code PIN ou un mot de passe, il est demandé d'abord, puis la
tuile s'ouvre.

### Des codes qui ne bougent pas { #stability }

!!! tip "Bon à savoir"

    Un code donné dans une réponse ou sur un forum désigne la même tuile pour toute la v3, quelle
    que soit la version installée :

    * une tuile nouvelle prend le numéro libre suivant de sa page ;
    * une tuile qui change de page reçoit un nouveau code, et l'ancien mène toujours à elle ;
    * le code d'une tuile retirée n'est jamais redonné : la recherche dit qu'il n'est plus utilisé ;
    * la numérotation n'est remise en ordre qu'à la version majeure suivante, la v4.

## Tous les codes { #code-list }

Les tables ci-dessous sont tirées de l'interface au moment où cette page est publiée. Les pages
sans tuile numérotée y figurent aussi : leur numéro seul ouvre la page depuis la recherche.

<!-- tile-codes:start -->

### 1 · Tableau de bord { #page-1 }

Voir la page [Tableau de bord](dashboard/index.md).

Pas de tuile numérotée sur cette page.

### 2 · Habitation { #page-2 }

Voir la page [Habitation](home/index.md).

Pas de tuile numérotée sur cette page.

### 3 · Scènes { #page-3 }

Voir la page [Scènes](home/scenes/index.md).

Ces tuiles appartiennent à un élément précis : après le code, la recherche demande lequel.

| Code | Tuile | Onglet |
|---|---|---|
| `3.1` | Ce que fait la scène | Équipements |
| `3.2` | Bon à savoir | Équipements |
| `3.3` | Nom et pièce | Général |
| `3.4` | Comportement | Général |

### 4 · Plannings { #page-4 }

Voir la page [Plannings](home/schedules/index.md).

Pas de tuile numérotée sur cette page.

### 5 · Home Assistant { #page-5 }

Voir la page [Home Assistant](home-automation/home-assistant/index.md).

| Code | Tuile | Onglet |
|---|---|---|
| `5.1` | À quoi sert cette intégration ? | — |
| `5.2` | Installer via le Marketplace | — |
| `5.3` | Autre voie : découverte MQTT | — |

### 6 · MQTT { #page-6 }

Voir la page [MQTT](home-automation/mqtt/index.md).

| Code | Tuile | Onglet |
|---|---|---|
| `6.1` | Adresse du courtier | — |
| `6.2` | Identifiants | — |
| `6.3` | Nommage | — |
| `6.4` | Aperçu des topics | — |
| `6.5` | Découverte automatique | — |
| `6.6` | Aperçu | — |

### 7 · Déclencheurs { #page-7 }

Voir la page [Déclencheurs](home-automation/triggers.md).

Pas de tuile numérotée sur cette page.

### 8 · Réseau { #page-8 }

Voir la page [Réseau](controller/network/index.md).

| Code | Tuile | Onglet |
|---|---|---|
| `8.1` | Type de connexion | [Connexion](controller/network/index.md#summary) |
| `8.2` | Récapitulatif | [Connexion](controller/network/index.md#summary) |
| `8.3` | Carte Ethernet | [Ethernet](controller/network/index.md#ethernet) |
| `8.4` | Réglages de cette carte | [Ethernet](controller/network/index.md#ethernet) |
| `8.5` | Réglages manuels | [Ethernet](controller/network/index.md#ethernet) |
| `8.6` | Réseaux à proximité | [Wi-Fi](controller/network/index.md#wifi) |
| `8.7` | Wi-Fi | [Wi-Fi](controller/network/index.md#wifi) |
| `8.8` | Options Wi-Fi | [Wi-Fi](controller/network/index.md#wifi) |
| `8.9` | Nom et découverte | [Accès](controller/network/index.md#advanced) |
| `8.10` | Adresse IP | [Accès](controller/network/index.md#advanced) |
| `8.11` | Réseau de secours | [Accès](controller/network/index.md#advanced) |

### 9 · Radio { #page-9 }

Voir la page [Radio](controller/radio/index.md).

| Code | Tuile | Onglet |
|---|---|---|
| `9.1` | Fréquences en service | — |
| `9.2` | Assistant de réception | [Réception](controller/radio/index.md#reception) |
| `9.3` | Réception — télécommandes | [Réception](controller/radio/index.md#reception) |
| `9.4` | Comprendre la réception | [Réception](controller/radio/index.md#reception) |
| `9.5` | Décodage | [Réception](controller/radio/index.md#reception) |
| `9.6` | Retour aux valeurs d'origine | [Réception](controller/radio/index.md#reception) |
| `9.7` | Émission — équipements | [Émission](controller/radio/index.md#transmission) |
| `9.8` | Fréquence et puissance | [Émission](controller/radio/index.md#transmission) |
| `9.9` | Enchaînement des commandes | [Émission](controller/radio/index.md#transmission) |
| `9.10` | Comprendre l'émission | [Émission](controller/radio/index.md#transmission) |
| `9.11` | Votre appareil | [Matériel](controller/radio/index.md#hardware) |
| `9.12` | Assignation GPIO | [Matériel](controller/radio/index.md#hardware) |
| `9.13` | Broches du module radio | [Matériel](controller/radio/index.md#hardware) |
| `9.14` | Trames reçues | [Journal](controller/radio/index.md#log) |
| `9.15` | Activité | [Journal](controller/radio/index.md#log) |
| `9.16` | Test d'émission | [Journal](controller/radio/index.md#log) |
| `9.17` | Émetteurs entendus | [Journal](controller/radio/index.md#log) |
| `9.18` | Télécommandes répétées | [Répéteur](controller/radio/index.md#repeater) |

### 10 · Sécurité { #page-10 }

Voir la page [Sécurité](controller/security.md).

| Code | Tuile | Onglet |
|---|---|---|
| `10.1` | Mode de protection | — |
| `10.2` | Portée | — |

### 11 · Préférences { #page-11 }

Voir la page [Préférences](controller/preferences/index.md).

| Code | Tuile | Onglet |
|---|---|---|
| `11.1` | Langue | [Langue & région](controller/preferences/index.md#region) |
| `11.2` | Date et heure | [Langue & région](controller/preferences/index.md#region) |
| `11.3` | Position géographique | [Langue & région](controller/preferences/index.md#region) |
| `11.4` | Mode d'affichage | [Apparence](controller/preferences/index.md#appearance) |
| `11.5` | Barre latérale | [Apparence](controller/preferences/index.md#appearance) |
| `11.6` | Couleur d'accentuation | [Apparence](controller/preferences/index.md#appearance) |
| `11.7` | Couleurs des catégories | [Apparence](controller/preferences/index.md#appearance) |
| `11.8` | Retours tactiles & visuels | [Apparence](controller/preferences/index.md#appearance) |

### 12 · Système { #page-12 }

Voir la page [Système](controller/system/index.md).

| Code | Tuile | Onglet |
|---|---|---|
| `12.1` | Version installée | [Mises à jour](controller/system/index.md#update) |
| `12.2` | Vérification automatique | [Mises à jour](controller/system/index.md#update) |
| `12.3` | Canal | [Mises à jour](controller/system/index.md#update) |
| `12.4` | Installation manuelle | [Mises à jour](controller/system/index.md#update) |
| `12.5` | Sauvegarde | [Sauvegarde](controller/system/index.md#backup) |
| `12.6` | Restauration | [Sauvegarde](controller/system/index.md#backup) |
| `12.7` | Remise à zéro | [Sauvegarde](controller/system/index.md#backup) |
| `12.8` | Matériel | [État du système](controller/system/index.md#status) |
| `12.9` | Fonctionnement | [État du système](controller/system/index.md#status) |
| `12.10` | Mémoire Vive (RAM) | [État du système](controller/system/index.md#status) |
| `12.11` | Mémoire Flash | [État du système](controller/system/index.md#status) |
| `12.12` | Espace des firmwares | [État du système](controller/system/index.md#status) |
| `12.13` | Redémarrage préventif | [État du système](controller/system/index.md#status) |
| `12.14` | Journal du firmware | [Dépannage](controller/system/index.md#troubleshoot) |
| `12.15` | Dernier plantage | [Dépannage](controller/system/index.md#troubleshoot) |
| `12.16` | Navigateur | [Dépannage](controller/system/index.md#troubleshoot) |
| `12.17` | Aide | [À propos](controller/system/index.md#about) |
| `12.18` | Crédits du projet | [À propos](controller/system/index.md#about) |
| `12.19` | Contributeurs du projet | [À propos](controller/system/index.md#about) |

### 13 · Équipements { #page-13 }

Voir la page [Équipements](home/devices/edit.md).

Ces tuiles appartiennent à un élément précis : après le code, la recherche demande lequel.

| Code | Tuile | Onglet |
|---|---|---|
| `13.1` | Identité | [Général](home/devices/edit.md#general) |
| `13.2` | Récapitulatif | [Général](home/devices/edit.md#general) |
| `13.3` | Activité | [Général](home/devices/edit.md#general) |
| `13.4` | Mise en service | [Réglages](home/devices/edit.md#settings) |
| `13.5` | Temps de course | [Réglages](home/devices/edit.md#settings) |
| `13.6` | Contact | [Réglages](home/devices/edit.md#settings) |
| `13.7` | Comportement | [Réglages](home/devices/edit.md#settings) |
| `13.8` | Position "My" | [Réglages](home/devices/edit.md#settings) |
| `13.9` | Communication | [Réglages](home/devices/edit.md#settings) |
| `13.10` | Télécommande virtuelle | [Réglages](home/devices/edit.md#settings) |
| `13.11` | Zone sensible | [Réglages](home/devices/edit.md#settings) |
| `13.12` | Orientation des lames | [Réglages](home/devices/edit.md#settings) |

### 14 · Groupes { #page-14 }

Voir la page [Groupes](home/groups/edit.md).

Ces tuiles appartiennent à un élément précis : après le code, la recherche demande lequel.

| Code | Tuile | Onglet |
|---|---|---|
| `14.1` | Nom et pièce | [Général](home/groups/edit.md#general) |
| `14.2` | Comportement | [Général](home/groups/edit.md#general) |
| `14.3` | Communication | [Général](home/groups/edit.md#general) |
| `14.4` | Zone sensible | [Général](home/groups/edit.md#general) |

<!-- tile-codes:end -->

## Pages liées

* [Premiers pas](getting-started.md)
* [Page d'accueil](start-page.md#menu), pour la barre latérale qui porte la recherche
* [Système](controller/system/index.md), pour le journal et le dernier plantage à joindre à une
  demande d'aide
