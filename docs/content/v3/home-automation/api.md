# API REST

L'API REST pilote l'appareil par de simples requêtes HTTP : ouvrir un équipement, lancer une
scène, lire les positions. C'est elle qu'utilise un système domotique qui ne passe ni par
[MQTT](mqtt/index.md) ni par l'[intégration Home Assistant](index.md#home-assistant). Cette page
décrit les routes du **port 8081**, prévues pour cet usage.

Les exemples visent un appareil à l'adresse `192.168.1.42`. Remplacez-la par celle du vôtre.

## Les ports { #ports }

| Port | Rôle |
|---|---|
| **80** | l'interface web et toute l'API qu'elle utilise, configuration comprise. Ces routes ne sont pas documentées ici et peuvent changer d'une version à l'autre |
| **8081** | le sous-ensemble décrit sur cette page, prévu pour un système domotique. Les routes de cette page existent aussi sur le port 80, sauf `/discovery`, propre au 8081 |
| **8080** | le canal WebSocket : l'appareil y annonce chaque mouvement en temps réel, sans attendre qu'on l'interroge |

## Sécurité { #security }

Sans sécurité, les routes répondent à tout appareil du réseau local. Quand la
[sécurité](../controller/security.md) est activée, chaque requête protégée porte un en-tête
`apikey`, obtenu par [`/login`](#login).

| Point | Comportement |
|---|---|
| **Deux niveaux** | les commandes et les lectures sont de niveau **usage** ; `/saveSchedule`, `/backup` et `/reboot` demandent le niveau **configuration** |
| **Autoriser uniquement les réglages** | avec ce réglage, le niveau usage ne demande aucune clé : seule la configuration reste protégée |
| **La clé dépend de l'adresse IP** | elle est calculée à partir de vos identifiants et de l'adresse IP qui l'a demandée. Si cette adresse change (DHCP, VPN, proxy), il faut en demander une nouvelle |
| **Adresses radio masquées** | sans le niveau configuration, `remoteAddress` et `lastRollingCode` valent `0` et `linkedRemotes` est vide. Sur `/discovery`, c'est toujours le cas |
| **Autre site** | une requête envoyée par une page web d'un autre site est refusée (`403`), même sans sécurité |

## Essayer depuis le navigateur { #try }

Sans sécurité, une commande se teste en tapant l'adresse dans le navigateur :

| Action | Adresse |
|---|---|
| Ouvrir l'équipement 1 | `http://192.168.1.42:8081/shadeCommand?shadeId=1&command=up` |
| Le fermer | `http://192.168.1.42:8081/shadeCommand?shadeId=1&command=down` |
| L'arrêter | `http://192.168.1.42:8081/shadeCommand?shadeId=1&command=stop` |
| Le mettre à 50 % | `http://192.168.1.42:8081/shadeCommand?shadeId=1&target=50` |
| Lancer la scène 1 | `http://192.168.1.42:8081/applyScene?sceneId=1` |

L'identifiant d'un équipement, d'un groupe ou d'une scène se lit dans `/shades`, `/groups` ou
`/scenes`. Avec la sécurité activée, il faut un outil qui envoie l'en-tête `apikey`, comme
`curl` ou Postman.

## Lire l'état { #read }

### GET /discovery { #discovery }

Présente l'appareil à un système domotique : identité, type d'authentification, pièces,
équipements et groupes. Port **8081** seulement.

| Champ | Contenu |
|---|---|
| `serverId` | identifiant de l'appareil, tiré de son adresse MAC |
| `authType` | `0` aucune sécurité, `1` code PIN, `2` identifiant et mot de passe |
| `permissions` | `1` si **Autoriser uniquement les réglages** est actif, sinon `0` |
| `groupTarget`, `homeCommand` | `true` : `/groupCommand` accepte `target`, et `/homeCommand` existe. Un client teste ces champs avant de s'en servir |
| `homeName` | le nom de la maison |
| `connType` | la connexion **active** : `Wifi`, `Ethernet` ou `Unknown`. Un appareil réglé sur Ethernet mais replié sur le Wi-Fi renvoie `Wifi` |
| `memory` | mémoire interne en octets : `free` libre, `max` plus grand bloc d'un seul tenant, `min` plus bas niveau atteint, `total` |

<details markdown="1">
<summary>Exemple de retour (tableaux raccourcis)</summary>

```json
{
  "serverId": "CF8CF4",
  "version": "v3.0.0",
  "model": "ESPSomfyRTS",
  "hostname": "ESPSomfyRTS",
  "authType": 0,
  "permissions": 0,
  "groupTarget": true,
  "homeCommand": true,
  "homeName": "Ma maison",
  "chipModel": "",
  "connType": "Wifi",
  "checkForUpdate": true,
  "memory": { "max": 61428, "free": 111324, "min": 63900, "total": 252476 },
  "rooms": [ { "roomId": 1, "name": "Séjour", "sortOrder": 3 } ],
  "shades": [ … ],
  "groups": [ … ]
}
```
</details>

### GET /controller { #controller }

Toute la configuration en une réponse : plafonds, radio, version, et les listes des pièces,
équipements, groupes, plannings, scènes, répéteurs et télécommandes écoutées.

Les plafonds (`maxShades`, `maxGroups`, `maxSchedules`, `maxScenes`…) sont les tailles des tables
internes. L'appareil en garde deux en réserve : 32 donne **30** équipements utilisables, 16 donne
**14** groupes ou scènes.

<details markdown="1">
<summary>Exemple de retour (tableaux raccourcis)</summary>

```json
{
  "maxRooms": 32,
  "maxShades": 32,
  "maxGroups": 16,
  "maxGroupedShades": 32,
  "maxLinkedRemotes": 15,
  "maxListeners": 14,
  "maxRepeaters": 7,
  "maxSchedules": 32,
  "maxScenes": 16,
  "startingAddress": 298191,
  "transceiver": {
    "config": {
      "type": 56, "TXPin": 21, "RXPin": 22, "SCKPin": 18, "MOSIPin": 23, "MISOPin": 19, "CSNPin": 5,
      "rxBandwidth": 99.97, "frequency": 433.42, "rxFrequency": 433.42,
      "txPower": 10, "txGap": 100, "proto": 0,
      "enabled": true, "radioInit": true, "radioBoardType": 1
    },
    "txDropped": 0
  },
  "version": {
    "board": "esp32",
    "layout": 6,
    "checkForUpdate": true,
    "fwVersion": { "name": "v3.0.0", "major": 3, "minor": 0, "build": 0, "suffix": "" },
    "appVersion": { "name": "3.0.0", "major": 3, "minor": 0, "build": 0, "suffix": "" },
    "install": { … }
  },
  "rooms": [ … ],
  "shades": [ … ],
  "groups": [ … ],
  "repeaters": [],
  "schedules": [ … ],
  "scenes": [ … ],
  "listeners": [],
  "repeaterNames": []
}
```
</details>

`frequency` est la fréquence d'émission, `rxFrequency` celle de réception, et `txGap` le délai
entre deux commandes, en millisecondes. Voir [Radio](../controller/radio/index.md).

### GET /shades et GET /shade { #shades }

`/shades` renvoie tous les équipements ; `/shade?shadeId=1` un seul.

| Champ | Valeurs |
|---|---|
| `position`, `target` | position actuelle et position visée, de `0` (ouvert) à `100` (fermé) |
| `direction` | `-1` en montée, `0` à l'arrêt, `1` en descente |
| `tiltPosition`, `tiltTarget`, `tiltDirection` | la même chose pour l'inclinaison des lames |
| `shadeType` | `0` store enrouleur, `1` store vénitien, `2` rideau gauche, `3` store banne, `4` volet roulant, `5` porte de garage 1 bouton, `6` porte de garage 3 boutons, `7` rideau droit, `8` rideau central, `9` et `10` contact sec, `11` à `13` portail gauche, central, droit, `14` à `16` portail 1 bouton gauche, central, droit |
| `tiltType` | `0` aucune, `1` moteur d'inclinaison séparé, `2` mécanisme intégré, `3` inclinaison seule, `4` mode Europe |
| `flags` | somme de bits : `1` Sun Flag actif, `2` capteur de soleil présent, `4` mode démo, `16` il y a du vent, `32` il y a du soleil, `128` position My simulée |
| `upTime`, `downTime` | durées de course en millisecondes ; `tiltTimeUp`, `tiltTimeDown` pour les lames |
| `tiltDeadTime` | [délai avant pivotement](../home/devices/calibration.md#tilt-delay) en millisecondes, de `0` à `5000`, compris dans `tiltTimeUp` et `tiltTimeDown` ; une valeur plus grande est ramenée à `5000`. Pris en compte pour le mécanisme intégré (`tiltType` `2`) seulement |
| `tiltSteps`, `tiltExtraSteps` | pivotement par pas du moteur : pas de lames ouvertes à fermées (`0` = désactivé, pivotement au temps) et pas vers le haut après une descente qui ne font pas encore pivoter les lames ; `0` à `127` à eux deux. Pris en compte pour un équipement RTS 80 bits à mécanisme intégré (`tiltType` `2`) seulement |
| `myPos`, `myTiltPos` | position My, `-1` si aucune |
| `linkedRemotes` | les télécommandes liées : adresse, nom, dernier signal reçu (`lastRssi`, `lastRxAgo`) |

<details markdown="1">
<summary>Exemple de retour : un store vénitien</summary>

```json
{
  "shadeId": 11,
  "roomId": 6,
  "name": "Store vénitien",
  "remoteAddress": 656307,
  "upTime": 45000,
  "downTime": 44000,
  "paired": true,
  "lastRollingCode": 186,
  "position": 80,
  "target": 80,
  "direction": 0,
  "tiltType": 1,
  "tiltPosition": 30,
  "tiltTarget": 30,
  "tiltDirection": 0,
  "tiltTimeUp": 7000,
  "tiltTimeDown": 7000,
  "tiltDeadTime": 0,
  "tiltSteps": 0,
  "tiltExtraSteps": 0,
  "myPos": -1,
  "myTiltPos": -1,
  "shadeType": 1,
  "bitLength": 56,
  "proto": 0,
  "flags": 0,
  "inGroup": true,
  "repeats": 1,
  "linkedRemotes": [
    { "remoteAddress": 7995403, "lastRollingCode": 0, "lastRssi": -128, "lastRxAgo": -1, "name": "Telis Tilt Bureau" }
  ]
}
```

L'objet complet porte d'autres champs de réglage (temps de mi-course, contact sec, positions
favorites…) : ce sont ceux de la fiche de l'équipement.
</details>

### GET /groups et GET /group { #groups }

`/groups` renvoie tous les groupes ; `/group?groupId=1` un seul. `linkedShades` liste les
équipements du groupe, sous une forme courte : identifiant, pièce, nom, type. `groupType` vaut `0`
pour un [groupe appairé](../home/groups/index.md#types), `1` pour un groupe libre. `pairedShades`
n'est présent que pendant l'appairage d'un groupe libre : c'est un masque de bits, où le bit
`shadeId - 1` désigne un équipement déjà appairé.

<details markdown="1">
<summary>Exemple de retour (liste raccourcie)</summary>

```json
{
  "groupId": 1,
  "groupType": 0,
  "roomId": 0,
  "name": "Rez-de-chaussée",
  "remoteAddress": 656313,
  "lastRollingCode": 2,
  "bitLength": 56,
  "proto": 0,
  "flags": 0,
  "repeats": 1,
  "sortOrder": 1,
  "linkedShades": [
    { "shadeId": 1, "roomId": 1, "name": "Baie vitrée", "remoteAddress": 656297, "paired": true, "shadeType": 4, "bitLength": 56, "proto": 0, "flags": 0, "repeats": 1 }
  ]
}
```
</details>

### GET /scenes et GET /scene { #scenes }

`/scenes` renvoie toutes les scènes ; `/scene?sceneId=1` une seule (`404` si elle n'existe pas).
Chaque étape donne l'équipement et sa consigne : `mode` vaut `position`, `my` ou `tiltonly` ;
`tilt` vaut `-1` quand la scène ne touche pas aux lames.

<details markdown="1">
<summary>Exemple de retour</summary>

```json
{
  "id": 1,
  "name": "Cinéma",
  "roomId": 0,
  "dash": true,
  "confirm": false,
  "sortOrder": 0,
  "steps": [
    { "shadeId": 1, "mode": "position", "pos": 100, "tilt": -1 },
    { "shadeId": 11, "mode": "position", "pos": 80, "tilt": 30 },
    { "shadeId": 4, "mode": "my", "pos": 0, "tilt": -1 },
    { "shadeId": 12, "mode": "position", "pos": 50, "tilt": -1 }
  ]
}
```
</details>

### Autres lectures { #other-reads }

| Route | Contenu |
|---|---|
| `GET /rooms`, `GET /room?roomId=1` | les pièces, ou une pièce |
| `GET /schedules`, `GET /schedule?scheduleId=1` | les horaires des plannings, ou un horaire |

## Commander { #commands }

Les commandes radio passent par la **file d'émission** de l'appareil, qui les envoie l'une après
l'autre avec le délai réglé dans [Radio](../controller/radio/index.md). Si la file est pleine, la
réponse est `503` avec le message *Radio queue full.* : renvoyez la commande un peu plus tard.

### /shadeCommand { #shadecommand }

Une commande à un équipement. `GET`, `PUT` ou `POST`.

| Paramètre | Valeurs |
|---|---|
| `shadeId` | de `1` à `30` |
| `command` | `Up`, `Down`, `My`, `Stop`, `StepUp`, `StepDown`, `Toggle`, `Favorite`, `Prog`, `SunFlag`, `Flag`, `Sensor`, `MyUp`, `MyDown`, `UpDown`, `MyUpDown`. Majuscules et minuscules indifférentes |
| `target` | position de `0` à `100`, à la place de `command` |
| `repeat` | nombre de répétitions de la trame. Absent ou `0` : celui réglé sur l'équipement |
| `stepSize` | de `1` à `127`, pour `StepUp` et `StepDown` sur un équipement 80 bits |

La réponse est la forme courte de l'équipement, comme dans `linkedShades`.

!!! warning "Une commande mal écrite part quand même"

    L'appareil reconnaît aussi un début de mot (`u` pour Up, `d` pour Down, `m` pour My…), et
    traduit en **My** tout mot qu'il ne reconnaît pas, sans erreur. `st` donne SunFlag, pas Stop :
    écrivez `Stop` en entier.

### /tiltCommand { #tiltcommand }

Incline les lames d'un équipement qui en a. `GET`, `PUT` ou `POST`, avec `shadeId` et `command`
(`Up`, `Down`, `My`, `StepUp`, `StepDown`) ou `target` de `0` à `100`. `repeat` et `stepSize`
sont ignorés.

### /groupCommand { #groupcommand }

Une commande à un groupe : une seule trame, reçue par tous ses moteurs, pour un groupe appairé ; une
par équipement pour un groupe libre. `GET`, `PUT` ou `POST`.

| Paramètre | Valeurs |
|---|---|
| `groupId` | de `1` à `14` |
| `command` | comme pour `/shadeCommand` |
| `target` | position de `0` à `100` |
| `repeat` | absent : celui réglé sur le groupe ; `0` donne une seule répétition |
| `stepSize` | comme pour `/shadeCommand` |

Sur un groupe libre, `my` arrête les équipements en mouvement ou, si rien ne bouge, envoie chacun à
sa position My ; il est ignoré dans les 2 secondes qui suivent un arrêt. `Toggle` n'agit que sur les
équipements à une touche. `Stop`, `Favorite` et les appuis simultanés (`MyUp`, `MyDown`, `UpDown`,
`MyUpDown`) sont ignorés.

### /applyScene { #applyscene }

Lance une scène. `GET`, `PUT` ou `POST`, avec `sceneId=1` dans l'adresse ou `{"id": 1}` dans le
corps. Réponse `{"status":"SUCCESS"}`, `404` si la scène n'existe pas.

### /homeCommand { #homecommand }

Ouvre, ferme ou arrête toute la maison, ou une pièce. `PUT` ou `POST` seulement, avec un corps
JSON :

```json
{ "command": "down", "roomId": 1 }
```

`command` vaut `up`, `down` ou `stop` ; sans `roomId`, la commande vaut pour toute la maison.
`up` et `down` ne visent que les volets roulants, stores enrouleurs, stores vénitiens et
rideaux : jamais une porte de garage, un portail, un store banne ni un contact sec. `stop`
arrête tous les équipements visés.

### /repeatCommand { #repeatcommand }

Comme `/shadeCommand` ou `/groupCommand` (avec `shadeId` ou `groupId`), pour une commande
maintenue : si c'est la même que la précédente, l'appareil réémet la trame précédente au lieu
d'en créer une nouvelle. Elle part tout de suite, sans passer par la file d'émission. Un groupe libre
l'ignore.

### /setPositions { #setpositions }

Corrige la position **enregistrée** d'un équipement, sans rien émettre : par exemple quand un
capteur indique où il se trouve vraiment. `GET`, `PUT` ou `POST`, avec `shadeId`, `position` et,
pour un équipement à lames, `tiltPosition`, de `0` à `100`.

### /setSensor { #setsensor }

Transmet un état de soleil ou de vent, comme un capteur Sunis ou Eolis. `GET`, `PUT` ou `POST`,
avec `shadeId` ou `groupId`, `sunny` (`0` ou `1`), `windy` (`0` ou `1`) et, en option, `repeat`.
L'appareil émet une trame de capteur, puis réagit après ces délais :

| Condition | Délai | Réaction |
|---|---|---|
| Vent | **2 secondes** | l'équipement se replie, que le Sun Flag soit actif ou non |
| Fin du vent | **12 minutes** de calme | il peut de nouveau se déployer |
| Soleil, sans vent | **2 minutes** | il se déploie, si le Sun Flag est actif |
| Fin du soleil | **20 minutes** | il se replie, si le Sun Flag est actif |

## Se connecter : /login { #login }

Échange vos identifiants contre la clé `apikey`. `POST` ou `PUT` seulement : un `GET` est refusé
(`405`).

| Paramètre | Quand |
|---|---|
| `pin` | sécurité par code PIN |
| `username`, `password` | sécurité par identifiant et mot de passe |

```bash
curl -X POST "http://192.168.1.42:8081/login" -H "Content-Type: application/json" -d '{"pin":"1234"}'
```

La réponse porte `success` et, en cas de succès, `apiKey` : 64 caractères hexadécimaux, à
renvoyer tels quels dans l'en-tête `apikey`.

```bash
curl -H "apikey: <la clé reçue>" "http://192.168.1.42:8081/shadeCommand?shadeId=1&command=up"
```

!!! warning "Trop d'échecs bloquent l'adresse IP"

    Les trois premiers échecs répondent normalement, avec le nombre d'essais restants
    (`attempt`, `maxAttempts`). À partir du quatrième, la réponse est `429` avec un délai
    d'attente (`retryAfter`) : 15 secondes, doublé à chaque échec, jusqu'à 15 minutes. Le compteur
    repart de zéro après 15 minutes sans essai. Une réponse `503` signale que l'appareil manque
    de mémoire pour calculer la clé : réessayez.

## Autres routes du port 8081 { #other-routes }

Elles demandent le niveau **configuration**.

| Route | Rôle |
|---|---|
| `POST /saveSchedule` | crée ou modifie un horaire de planning |
| `GET /backup` | renvoie une sauvegarde de la configuration, au même format que le bouton `Sauvegarder` |
| `POST /reboot` | redémarre l'appareil |

## Pages liées { #related }

* [Domotique](index.md)
* [MQTT](mqtt/index.md) et [Topics publiés et commandes](mqtt/topics.md)
* [Sécurité](../controller/security.md)
* [Radio](../controller/radio/index.md)
