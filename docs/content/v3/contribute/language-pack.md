# Créer un pack de langue

L'interface est traduite par des **fichiers de langue** : un fichier JSON par langue, dans le dossier
`locales/` du dépôt. Le français, `fr.json`, est la référence ; l'anglais, l'allemand, l'espagnol,
l'italien, le néerlandais, le polonais, le portugais, le tchèque, le danois, le hongrois, le
suédois, le turc et l'ukrainien le suivent clé pour clé. Ajouter une langue, c'est écrire un
fichier de plus.

## Comment l'interface trouve ses textes { #principle }

Chaque texte de l'interface est désigné par une **clé** : `BT_SAVE`, `TAB_DASHBOARD`… L'interface
cherche la valeur de cette clé :

1. dans la langue active ;
2. à défaut, dans la **langue d'usine** de l'appareil, intégrée au firmware : l'anglais sur une
   carte générique, le français sur un [boîtier officiel](../../boitiers/fiche-v3.md) ;
3. à défaut, elle affiche le nom de la clé.

Une clé absente ou vide n'empêche donc rien : le texte s'affiche dans la langue d'usine. C'est ce
qui permet de tester une traduction incomplète, et ce qui garde un pack utilisable quand une
version ultérieure ajoute des clés.

## La structure du fichier { #structure }

```json
{
"INDEX_TOPBAR": "TOPBAR",
    "HELP_THIS_PAGE": "Aide sur cette page",
    "NET_STATUS_UP": "Connecté",
    "NETBANNER_WEAK": "Signal Wi-Fi faible ({DBM} dBm) : des commandes peuvent se perdre",

"INDEX_TAB": "TAB",
    "TAB_DASHBOARD": "Tableau de bord",
```

* Le fichier est rangé en **blocs**, un par page ou fenêtre de l'interface, dans l'ordre de
  l'affichage. Chaque bloc s'ouvre par une clé `INDEX_…`, collée à la marge ; ses clés sont
  indentées de quatre espaces ; une ligne vide sépare deux blocs.
* Les clés `INDEX_…` sont des séparateurs : **ne les traduisez pas**.
* **Ne traduisez que les valeurs**, jamais les clés. Gardez l'ordre des clés et la mise en page :
  les outils comparent votre fichier à `fr.json` ligne à ligne.
* Encodage UTF-8, caractères accentués écrits tels quels.

Le fichier compte plus de deux mille entrées.

## Les pièges des valeurs { #values }

| Élément | Règle |
|---|---|
| **Jetons** `{N}`, `{MAX}`, `{name}`, `{SSID}`… | le code les remplace par une valeur : recopiez-les à l'identique, casse comprise. Vous pouvez les déplacer dans la phrase |
| **Jetons** `%1`, `%2`, `%s` | même règle |
| **HTML** `<b>`, `<br>`, `<i>` | seulement là où la valeur française en contient déjà : ailleurs, il s'afficherait tel quel |
| **Pluriels** | il n'y a pas de règle de pluriel automatique. Les textes qui en ont besoin existent en deux clés, `…_ONE` pour 1 et `…_MANY` (ou la clé sans suffixe) pour les autres nombres. Traduisez chacune |
| **Longueur** | un bouton ou un onglet a peu de place : visez une longueur proche du français |

## Écrire votre traduction { #write }

1. Copiez `locales/en.json` (ou `fr.json`) sous le nom de votre langue, avec un **code de deux
   lettres** : `ro.json` pour le roumain.
2. Traduisez les valeurs.
3. Essayez-la sur votre appareil, puis vérifiez-la avec les outils.

### Essayer sur votre appareil { #try }

Dans [Gérer les langues](../controller/preferences/languages.md), la zone d'import accepte votre
fichier `.json` ou `.json.gz`. L'interface le compresse, l'envoie à l'appareil, l'active et
recharge la page.

* Le code de la langue est lu dans le **nom du fichier** : ce sont les deux lettres juste avant
  `.json`. `ro.json` donne bien le roumain, mais `roumain.json` serait importé comme la langue
  `in`, et `italien.json` remplacerait l'anglais (`en`).
* L'appareil garde **trois langues** au plus, langue d'usine comprise : supprimez-en une si besoin.
* Une langue qui n'est pas encore au catalogue du projet s'affiche sous son code en majuscules,
  *RO*.

### Vérifier avec les outils { #tools }

Depuis la racine du dépôt :

```bash
python3 tools/lang/check_i18n.py
```

Il vérifie que le JSON est valide, sans clé en double ni valeur vide, qu'il a **les mêmes clés que
`fr.json`, dans le même ordre**, et les mêmes jetons `{…}` et `%1`. La liste des langues
vérifiées est écrite dans le script (`LANGS`, en tête de `check_i18n.py`) : ajoutez-y votre code
le temps de la vérification.

Pour remettre votre fichier dans l'ordre de `fr.json`, ou le compléter après une mise à jour du
projet :

```bash
python3 tools/lang/locale_sync.py status
python3 tools/lang/locale_sync.py apply --write --langs ro
```

`apply` garde vos traductions, ajoute les clés manquantes **avec le texte français** (à traduire
ensuite) et range les clés qui n'existent plus dans un bloc `INDEX_UNSORTED`. Sans `--write`, il
montre ce qu'il ferait. Ses langues sont, elles aussi, listées dans le script
(`TARGET_LANGS`) : ajoutez-y votre code.

Pour obtenir le fichier compressé que l'appareil stocke :

```bash
python3 tools/lang/package_langs.py
```

Il écrit un `<code>.json.gz` par langue dans `dist_langs/`.

## Proposer votre langue au projet { #propose }

Dans votre *pull request* (voir [Contribuer](index.md#propose)) :

1. ajoutez `locales/<code>.json` ;
2. ajoutez votre langue à `locales/manifest.json`, qui donne son nom en anglais, son nom dans la
   langue elle-même et l'emplacement du fichier :

    ```json
    "ro": { "name": "Romanian", "native": "Română", "path": "locales/ro.json" }
    ```

Ce manifeste est intégré au firmware : une fois votre langue acceptée, elle apparaît dans la liste
`Télécharger` de [Gérer les langues](../controller/preferences/languages.md) **à partir de la version
suivante du firmware**. D'ici là, elle s'installe par import. Chaque version publiée joint aussi le
fichier de chaque langue, `translation_<version>_<code>.json.gz`.

Quand le projet ajoute des clés, votre langue les affiche en langue d'usine jusqu'à leur
traduction : `locale_sync.py` les ajoute au fichier, il ne reste qu'à les traduire.

## Pages liées { #related }

* [Gérer les langues](../controller/preferences/languages.md)
* [Contribuer](index.md)
