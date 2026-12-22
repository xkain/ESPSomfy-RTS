# Dessiner une télécommande virtuelle

La [télécommande virtuelle](../dashboard/virtual-remote.md) d'un équipement ou d'un
groupe prend l'apparence d'une vraie télécommande : une **coque**. Chaque coque est un dessin SVG
dont certaines formes sont des touches, et un fichier JSON qui dit ce que fait chaque touche. Le
projet en publie un catalogue en ligne, où l'interface va les chercher ; vous pouvez y ajouter la
vôtre.

Une coque correspond à **une adresse radio** : elle n'a pas de sélecteur de canaux. Une
télécommande à plusieurs canaux se dessine comme une télécommande à un canal.

## Les fichiers { #files }

Une coque est un dossier de `remotes/src/`, nommé par son identifiant :

```
remotes/
├── src/
│   └── telis-1-rts/
│       ├── remote.json      les métadonnées et les touches
│       └── remote.svg       le dessin
├── telis-1-rts.json         produit par le script, ne pas éditer
└── manifest.json            produit par le script, ne pas éditer
```

Prenez une coque existante pour modèle : `situo-1-rts` (quatre touches), `telis-1-rts` (avec
l'interrupteur soleil), `telis-4-modulis` (molette), `situo-1-variation-rts` (molette annulaire),
`keygo-rts` (une seule touche, pour les portes et portails), `smoove-origin-rts` et
`centralis-uno-rts` (murales, avec `shadow`).

## `remote.json` { #remote-json }

```json
{
  "contract": 1,
  "id": "telis-1-rts",
  "name": "Telis 1 RTS",
  "height": 420,
  "fits": { "bits": [56, 80], "group": true },
  "keys": [
    { "key": "up",   "cmd": "up",   "does": "press" },
    { "key": "my",   "cmd": "my",   "does": "press" },
    { "key": "down", "cmd": "down", "does": "press" },
    { "key": "prog", "cmd": "Prog", "does": "press" },
    { "key": "sun",  "does": "switch", "on": "SunFlag", "off": "Flag",
      "state": "sunFlag", "when": "sunSensor" }
  ],
  "author": "ESPSomfy-RTS",
  "version": "1.0.0"
}
```

| Champ | Obligatoire | Contenu |
|---|---|---|
| `contract` | oui | `1`, la version du format |
| `id` | oui | identique au nom du dossier : minuscules, chiffres et `-`, 32 caractères au plus |
| `name` | non, mais attendu | le nom affiché : *Ressemble à : Telis 1 RTS*. Absent, l'interface affiche l'`id` |
| `author`, `version` | non | repris dans le catalogue |
| `height` | non | hauteur du dessin ; la taille réelle vient du `viewBox` du SVG |
| `fits` | non | à quels équipements la coque convient, voir ci-dessous |
| `shadow` | non | `"wall"` pour une télécommande murale : ombre plus courte |
| `keys` | non, mais attendu | les touches, voir ci-dessous. Sans elles, la coque n'est qu'un dessin |

### `fits` : à quoi la coque convient { #fits }

Le choix de la coque ne propose que celles qui conviennent à l'équipement ou au groupe.

| Clé | Contenu |
|---|---|
| `bits` | longueur des trames : `[56]`, `[80]` ou `[56, 80]` |
| `types` | numéros des [types d'équipements](../home/devices/create.md#types) admis, de 0 à 16 (tableau ci-dessous). Absent : tous |
| `group` | `false` : la coque n'est pas proposée pour un groupe |

| N° | Type | N° | Type |
|---|---|---|---|
| 0 | Store enrouleur | 9 | Interrupteur (1 bouton) |
| 1 | Store vénitien | 10 | Interrupteur (2 boutons) |
| 2 | Rideau (gauche) | 11 | Portail coulissant (gauche) |
| 3 | Store banne | 12 | Portail battant |
| 4 | Volet | 13 | Portail coulissant (droit) |
| 5 | Garage (1 bouton) | 14 | Portail coulissant 1 bouton (gauche) |
| 6 | Garage (3 boutons) | 15 | Portail battant 1 bouton |
| 7 | Rideau (droit) | 16 | Portail coulissant 1 bouton (droit) |
| 8 | Rideau (centre) | | |

Une règle s'ajoute, quelle que soit `fits` : une coque qui a une touche `toggle` ne va qu'aux
équipements à **une seule touche** (types 5, 9, 14, 15 et 16), et une coque qui a `up` ou `down`
ne va jamais à ceux-là.

### `keys` : les touches { #keys }

Chaque entrée relie une forme du dessin (`key`, la valeur de son `data-key`) à un comportement
(`does`).

| `does` | Champs | Ce que fait la touche |
|---|---|---|
| `press` | `cmd` : `up`, `down`, `my`, `toggle`, `stop`, `favorite` ou `Prog` | envoie la commande, répétée tant que la touche reste enfoncée. `Prog` ne part qu'après une seconde d'appui |
| `switch` | `on` : `SunFlag`, `off` : `Flag`, `state` : `sunFlag` | l'interrupteur soleil : bascule à chaque appui, et montre l'état réel de l'équipement |
| `wheel` | `up`, `down` (facultatifs, `StepUp` et `StepDown` par défaut), `axis` : `"x"` pour une molette annulaire | une commande de pas par cran : roulette de la souris, glisser, toucher une moitié, flèches du clavier |

Une touche peut porter une condition `when` : elle n'est dessinée que si l'équipement s'y prête.

| `when` | Touche dessinée si |
|---|---|
| `sunSensor` | l'équipement a un capteur soleil |
| `tiltMy` | l'équipement a une position favorite d'inclinaison |
| `bits80` | l'équipement émet des trames de 80 bits |

Les noms des touches, lus par les lecteurs d'écran, viennent de la commande : vous n'avez rien à
traduire.

## `remote.svg` { #remote-svg }

Un seul élément `<svg>` racine, avec un `viewBox`. La coque est affichée à la taille de son
`viewBox`, en pixels.

### Les marqueurs { #markers }

| Marqueur | Où | Effet |
|---|---|---|
| `data-key="up"` | une forme ou un `<g>` | la zone cliquable de la touche ; la valeur renvoie à une entrée de `keys` |
| `data-press=""` | dans une touche | visible seulement pendant l'appui : un halo, une ombre |
| `data-led=""` | une forme | le voyant : il s'allume moins d'une seconde à chaque appui, aperçu compris, et reste rouge tant que la radio est coupée |
| `data-knob=""` `data-travel="36"` | dans une touche `switch` | la partie mobile de l'interrupteur, décalée de 36 px vers la droite quand il est actif |
| `data-ribs=""` | dans une touche `wheel` | les stries, qui défilent à chaque cran (ou tournent de 15°, avec `axis: "x"`). Découpez-les par un `clipPath` |

Les marqueurs sans valeur s'écrivent `=""` : le fichier est du XML.

Une zone transparente n'est cliquable que si elle est peinte : `fill="#000" fill-opacity="0"`.

Extrait de la Telis 1, l'interrupteur soleil :

```xml
<g data-key="sun">
  <path d="…" fill="url(#trk)"/>
  <g data-knob="" data-travel="36">
    <path d="…" fill="#000" fill-opacity=".18"/>
    …
  </g>
</g>
```

### Ce qui est permis { #allowed }

Pour la sécurité, un dessin ne peut contenir ni code ni style. Le script du projet et le navigateur
appliquent la même liste d'éléments et d'attributs, et le navigateur ignore une coque fautive.

| Permis | Éléments `svg`, `defs`, `g`, `path`, `rect`, `circle`, `ellipse`, `line`, `polyline`, `polygon`, `linearGradient`, `radialGradient`, `stop`, `pattern`, `clipPath`, `mask`, `use` ; les attributs de géométrie, de remplissage, de trait, de dégradé et de découpe |
|---|---|
| **Interdit** | `<text>`, `<style>`, `<script>`, `<image>`, `filter` ; les attributs `class`, `style`, `on…` et `xlink:href` (écrivez `href`) ; tout lien qui n'est pas une ancre du même fichier (`href="#id"`, `url(#id)`) |

* **Pas de texte** : « my », « PROG » ou une flèche se dessinent en tracés. Convertissez le texte en
  chemins dans votre éditeur (Inkscape : *Chemin › Objet en chemin*).
* Les `id` peuvent être courts : ils sont rendus uniques à l'affichage.
* `var(--color-accent)` prend la couleur d'accent de l'interface, pour un halo par exemple.
* Nettoyez l'export de votre éditeur : il ajoute souvent des attributs refusés (`style`,
  `inkscape:…`, `sodipodi:…`).

### Marques et apparence { #brands }

Les coques sont des **dessins inspirés** de télécommandes du commerce : formes, proportions et
couleurs fidèles, mais **ni logo ni nom de marque** sur le dessin. Le nom s'affiche sous la forme
*Ressemble à : …*, et l'interface rappelle que les marques citées appartiennent à leurs
propriétaires.

## Construire et vérifier { #build }

Depuis la racine du dépôt :

```bash
python3 tools/remotes/build_remote_packs.py
```

Pour chaque coque, le script :

* vérifie l'`id`, le `contract` et le nom du dossier ;
* vérifie le SVG : éléments et attributs permis, liens internes seulement ;
* vérifie les touches **dans les deux sens** : chaque `data-key` a son entrée dans `keys`, chaque
  entrée de `keys` est dessinée ;
* mesure la coque compressée : **16 Ko au plus** ;
* écrit `remotes/<id>.json` et régénère `remotes/manifest.json`.

Il affiche la taille de chaque coque, ou ses erreurs. Les coques du projet font moins de 3 Ko
compressés. Restez sobre : l'appareil garde dans **24 Ko** toutes les coques en usage.

## Essayer sur votre appareil { #try }

Le fichier `remotes/<id>.json` produit par le script s'essaie sur votre appareil avant toute
proposition :

1. ouvrez la fiche d'un équipement, onglet **Réglages**, tuile **Télécommande virtuelle**, puis
   `Changer` ; ou, dans la télécommande virtuelle, `Changer de télécommande` ;
2. dans la fenêtre **Choisir la télécommande**, section **Depuis un fichier**, choisissez votre
   fichier ;
3. votre coque s'ajoute à la liste si elle convient à l'équipement (voir [`fits`](#fits)) ;
   sinon, son nom apparaît dans la note *Ne conviennent pas : …*. Elle s'affiche en grand :
   **essayez ses touches**, rien n'est émis tant que vous n'avez pas choisi. Dans cet aperçu,
   seule la condition `sunSensor` est appliquée : une touche soumise à `tiltMy` ou `bits80` n'y
   apparaît pas ;
4. `Installer et choisir` l'installe sur l'appareil et l'attribue à l'équipement : vous la
   retrouvez dans sa télécommande virtuelle, cette fois en émettant pour de bon.

Le navigateur contrôle moins que le script : il n'exige pas de `viewBox`, ne signale pas une
entrée de `keys` absente du dessin et n'applique pas la limite de 16 Ko. Une coque acceptée à
l'essai doit donc encore passer le script avant d'être proposée. Un fichier refusé affiche
*Fichier de télécommande refusé :* suivi de la raison en anglais, par exemple `attribute style`.
Un `id` déjà pris par une coque du catalogue ou intégrée est refusé : pour retoucher une coque du
projet, essayez-la sous un autre `id`.

## Proposer votre coque au projet { #propose }

Dans votre *pull request* (voir [Contribuer](index.md#propose)), joignez :

* le dossier `remotes/src/<id>/` ;
* `remotes/<id>.json` et `remotes/manifest.json`, tels que le script les a produits ;
* une photo de la vraie télécommande, pour juger de la ressemblance.

L'interface lit le catalogue directement sur la branche `main` du dépôt : dès que la coque y est
fusionnée, elle apparaît dans le choix de la coque de tous les appareils, sans mise à jour du
firmware.

## Pages liées { #related }

* [Télécommande virtuelle](../dashboard/virtual-remote.md)
* [Contribuer](index.md)
