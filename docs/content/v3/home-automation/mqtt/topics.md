# Topics publiés et commandes

ESPSomfy-RTS publie en continu l'état de vos équipements, groupes, pièces et plannings sur
votre courtier MQTT, et s'abonne à des sujets dédiés pour les piloter en retour — de quoi
l'intégrer à n'importe quelle plateforme domotique qui parle MQTT, pas seulement Home
Assistant. Avec Home Assistant, l'[intégration dédiée](../index.md#home-assistant) reste
préférable : elle ne passe pas par MQTT mais parle directement à l'appareil.

## Activer la connexion { #enable-connection }

La connexion se règle dans **Domotique › MQTT**, voir [MQTT](index.md). Cette page-ci décrit
ce qui se passe une fois connecté : ce que l'appareil publie, et comment le piloter en retour.

!!! danger "Attention"

    **La connexion n'est jamais chiffrée.** ESPSomfy-RTS ne parle que le MQTT en clair : le
    chiffrement TLS demanderait plus de mémoire que l'appareil ne peut en garder en
    permanence. Utilisez un courtier de votre réseau local, jamais exposé sur Internet.

### Le sujet racine { #root-topic }

Tout ce que publie ou écoute l'appareil vit sous un seul préfixe — le **sujet racine** — qui
isole son espace de noms de celui des autres appareils sur le même courtier :
`[racine]/shades/1/position`, `[racine]/groups/2/direction/set`, etc. Il ne peut **jamais être
vide** : un sujet racine vide publierait et s'abonnerait directement à la racine du courtier,
où n'importe quel autre client pourrait piloter vos équipements. S'il n'est pas renseigné,
l'appareil comble automatiquement le champ avec `espsomfy-<identifiant serveur>` (le même
identifiant de 6 caractères que celui du
[fichier de sauvegarde](../../controller/system/backup-anatomy.md#header-record)). Les
jokers (`+`, `#`), un `/` ou un `$` en tête, et les caractères de contrôle sont refusés à la
saisie.

!!! tip "Astuce"

    Pour explorer ce qui se publie réellement sans rien deviner, un outil comme
    **[MQTT Explorer](http://mqtt-explorer.com/)** affiche en direct l'arborescence complète de
    votre courtier, sujet par sujet — bien plus parlant que cette page pour se faire une idée
    concrète avant d'écrire la moindre ligne d'intégration.

### Exemple concret { #example }

Avec le sujet racine `espsomfy-CF8CF4` et l'équipement n°1, *Baie vitrée*, voici quelques
sujets tels qu'un explorateur MQTT les affiche :

```
espsomfy-CF8CF4/status                       online
espsomfy-CF8CF4/shades                       [1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18]
espsomfy-CF8CF4/shades/1/name                Baie vitrée
espsomfy-CF8CF4/shades/1/shadeType           4
espsomfy-CF8CF4/shades/1/position            100
espsomfy-CF8CF4/shades/1/target              100
espsomfy-CF8CF4/shades/1/direction           0
espsomfy-CF8CF4/groups/1/name                Rez-de-chaussée
espsomfy-CF8CF4/groups/1/direction           0
```

`position` à `100` et `direction` à `0` : la Baie vitrée est **fermée et à l'arrêt** (`0` =
ouvert, `100` = fermé, sauf si l'équipement a son réglage « Inverser position » activé, voir
[Équipements](../../home/devices/index.md)).

## Sujets publiés (lecture seule) { #published }

Toutes les valeurs ci-dessous sont **retenues** (`retain`) par le courtier : un client qui se
connecte après coup lit immédiatement le dernier état, sans attendre un prochain changement.

### Informations système { #system }

| Sujet | Contenu |
|---|---|
| `[racine]/status` | **Testament (LWT)** du client — `online` tant que connecté, `offline` dès la coupure (propre ou non) |
| `[racine]/ipAddress` | Adresse IP actuelle |
| `[racine]/host` | Nom d'hôte configuré |
| `[racine]/firmware` | Version du firmware |
| `[racine]/serverId` | Identifiant unique de l'appareil |
| `[racine]/mac` | Adresse MAC |
| `[racine]/uptime` | Durée de fonctionnement en secondes, republiée toutes les 60 s |
| `[racine]/shades`, `/groups`, `/rooms`, `/schedules` | Un tableau JSON des identifiants actuellement configurés pour chaque famille — ex. `[1,2,4]` — republié à chaque (re)connexion, pratique pour construire un tableau de bord qui découvre lui-même ce qui existe |

### Équipements (`[racine]/shades/[shadeId]/…`) { #published-shades }

| Sujet | Contenu |
|---|---|
| `shadeId`, `name`, `remoteAddress`, `shadeType`, `tiltType` | Identité — voir les [tables de valeurs](../../controller/system/backup-anatomy.md#device-types) pour `shadeType`/`tiltType` |
| `flipCommands`, `flipPosition` | Réglages d'inversion de l'équipement |
| `position`, `target` | Position de levage actuelle et visée (0-100) |
| `tiltPosition`, `tiltTarget`, `tiltDirection` | Idem pour l'inclinaison — **absents** si l'équipement n'a pas d'inclinaison |
| `direction` | `-1` monte, `0` arrêté, `1` descend |
| `slots` | `1` si les ajours sont ouverts, `0` sinon. Pendant un mouvement, il indique déjà la position visée |
| `closure` | `open`, `slots` (ajours ouverts) ou `closed`. Mis à jour à l'arrêt seulement |
| `mypos`, `myTiltPos` | Position favorite (« My »), `-1` si non définie |
| `lastRollingCode` | Dernier code tournant utilisé |
| `flags` | Masque brut des drapeaux capteurs (voir [Anatomie du fichier de sauvegarde](../../controller/system/backup-anatomy.md#device-record)) |
| `sunFlag`, `sunny` | Présents uniquement si l'équipement a un capteur solaire associé |
| `windy` | Toujours publié, qu'un capteur vent existe ou non |
| `remotes/[1-15]/address`, `remotes/[1-15]/rssi` | Adresse et dernier signal radio de chaque télécommande liée : uniquement les emplacements occupés |

!!! note "Ajours"

    `slots` et `closure` n'existent que pour un volet roulant dont le
    [tassement des lames](../../home/devices/calibration.md#slat-packing) est mesuré à la montée
    et à la descente. Le volet posé, ajours ouverts, est à la position `99` ; à `100`, les lames
    sont serrées. Ces deux sujets gardent les mêmes valeurs quand « Inverser position » est
    activé, alors que `position` donne `1` et `0`.

!!! note "Note"

    Pendant un mouvement, `position`/`target`/`tiltPosition`/`tiltTarget` sont republiés au
    maximum une fois par seconde (pour ne pas saturer le courtier à chaque pas de 20 % par
    seconde que fait le suivi de position) — sauf la position finale à l'arrêt, toujours publiée
    sans délai. `direction`, `tiltDirection` et les drapeaux capteurs, eux, ne sont **jamais**
    retardés : ils ne changent qu'aux transitions, pas en flux continu.

### Groupes (`[racine]/groups/[groupId]/…`) { #published-groups }

| Sujet | Contenu |
|---|---|
| `groupId`, `name`, `remoteAddress`, `groupType` | Identité ; `groupType` vaut `0` pour un groupe appairé, `1` pour un groupe libre |
| `flipCommands` | Réglage d'inversion |
| `direction` | `-1`/`0`/`1` : le sens commun des membres en mouvement ; `0` si rien ne bouge ou si leurs sens diffèrent |
| `lastRollingCode` | Dernier code tournant du groupe |
| `flags`, `sunSensor`, `sunFlag`, `sunny`, `windy` | Mêmes capteurs qu'un équipement, agrégés sur le groupe |

!!! note "Note"

    Un groupe ne publie ni `position` ni `target` : il ne mémorise pas de position propre, il ne
    fait qu'envoyer une commande que ses membres reçoivent tous, voir
    [Groupes](../../home/groups/index.md).

### Pièces (`[racine]/rooms/[roomId]/…`) { #published-rooms }

| Sujet | Contenu |
|---|---|
| `roomId`, `name`, `sortOrder` | Identité et ordre d'affichage |

### Plannings (`[racine]/schedules/[scheduleId]/…`) { #published-schedules }

| Sujet | Contenu |
|---|---|
| `scheduleId`, `name`, `enabled` | Identité et état d'activation |
| `targetType` | `shade`, `group` ou `scene` |
| `targetId`, `targetPos`, `targetTilt` | Cible et position visée |
| `dayMask` | Masque de jours (voir [Anatomie du fichier de sauvegarde](../../controller/system/backup-anatomy.md#schedules-block)) |
| `timeRef` | `clock`, `sunrise` ou `sunset` |
| `hour`, `minute`, `sunOffset` | Heure fixe, ou décalage en minutes si lever/coucher du soleil |
| `positionMode` | `position`, `my` ou `tiltonly` |
| `retries` | Tentatives de relance configurées |
| `nextTime` | Heure effective du prochain déclenchement (`HH:MM`) — absent si elle n'est pas calculable (ex. lever/coucher du soleil sans [position géographique](../../controller/preferences/index.md#position) configurée) |
| `lastRun` | Horodatage ISO 8601 du dernier déclenchement effectif |

### Scènes (`[racine]/scenes/[sceneId]/…`) { #scenes }

| Sujet | Contenu |
|---|---|
| `[racine]/scenes` | La liste des numéros de scènes existantes, par exemple `[1,2]` |
| `sceneId`, `name` | Identité |
| `roomId` | Pièce de rangement, `0` pour **Toute la maison** |
| `steps` | Nombre d'équipements de la scène |

Ces sujets sont publiés avec l'indicateur « retain » et retirés quand la scène est supprimée. Les
consignes de chaque équipement ne sont pas publiées.

### Télécommandes écoutées (`[racine]/listeners/[adresse]/event`) { #published-listeners }

Chaque appui sur une [télécommande écoutée](../triggers.md) publie un message JSON, par
exemple `{"event_type":"up","rssi":-62}`. Il n'est **pas** retenu : un client qui se connecte
plus tard ne voit pas les appuis passés.

## Sujets d'abonnement (pilotage) { #commands }

L'appareil s'abonne à ces sujets pour recevoir des commandes. Le **payload doit être un
nombre entier** — tout ce qui n'en est pas un (texte, vide, décimal) est silencieusement
ignoré plutôt que mal interprété.

!!! danger "Attention"

    **Ne publiez jamais ces sujets avec l'indicateur « retain », et évitez toute QoS supérieure
    à 0.** Un message retenu sur un sujet de commande est réémis par le courtier à chaque
    reconnexion d'ESPSomfy-RTS — l'appareil rejouerait alors indéfiniment la même commande à
    chaque redémarrage ou coupure réseau. Ces sujets sont faits pour être publiés une fois, au
    moment de la commande, jamais conservés.

### Équipements (`[racine]/shades/[shadeId]/…/set`) { #set-shades }

| Sujet | Valeur | Effet |
|---|---|---|
| `direction/set` | `-1`, `0`, `1` | Monte / My : arrête un équipement en mouvement, l'envoie à sa position My s'il est à l'arrêt / Descend |
| `target/set` | `0`-`100` | Déplace vers X % |
| `slots/set` | `0`, `1` | `1` ouvre les ajours. `0` ferme complètement, mais seulement si les ajours sont ouverts : un volet ouvert ne descend pas |
| `tiltTarget/set` | `0`-`100` | Incline vers X % |
| `mypos/set`, `myTiltPos/set` | `-1`-`100` | Définit la position favorite (`-1` l'efface) |
| `position/set`, `tiltPosition/set` | `0`-`100` | **Resynchronise** la position mémorisée sans déplacer le moteur (utile avec un capteur externe) |
| `sunFlag/set` | `0`, `1` | Active/désactive le suivi du capteur solaire |
| `sunny/set`, `windy/set` | `0`, `1` | Simule l'état d'un capteur soleil/vent — voir [EQUIPEMENTS](../../home/devices/index.md) |

**Effacer la position favorite** : `-1` sur l'un ou l'autre des deux sujets efface la hauteur et
l'inclinaison. **L'équipement se rend d'abord à sa position favorite**, car le moteur ne l'oublie
qu'une fois sur place. Une position favorite simulée s'efface sans mouvement. `-1` est ignoré si
l'équipement est en mouvement ou n'a pas de position favorite.

### Groupes (`[racine]/groups/[groupId]/…/set`) { #set-groups }

| Sujet | Valeur | Effet |
|---|---|---|
| `direction/set` | `-1`, `0`, `1` | Monte / My / Descend, pour tous les membres. Sur un [groupe libre](../../home/groups/index.md#free), `0` arrête seulement : à l'arrêt, rien ne bouge |
| `target/set` | `0`-`100` | Déplace tous les membres vers X % |
| `sunFlag/set`, `sunny/set`, `windy/set` | `0`/`1` | Mêmes effets qu'un équipement, appliqués au groupe entier |

### Plannings (`[racine]/schedules/[scheduleId]/enabled/set`) { #set-schedules }

| Sujet | Valeur | Effet |
|---|---|---|
| `enabled/set` | `0`, `1` | Désactive/active le planning à distance, sans passer par l'interface |

### Scènes (`[racine]/scenes/[sceneId]/apply/set`) { #set-scenes }

| Sujet | Valeur | Effet |
|---|---|---|
| `apply/set` | `1` | Lance la scène, comme son bouton `Appliquer` (voir [Scènes](../../home/scenes/index.md#principle)). `0` et les scènes inexistantes sont ignorés |

### Maison et pièces (`[racine]/home/[roomId]/direction/set`) { #set-home }

| Sujet | Valeur | Effet |
|---|---|---|
| `home/0/direction/set` | `-1`, `0`, `1` | Ouvre, arrête ou ferme toute la maison |
| `home/[roomId]/direction/set` | `-1`, `0`, `1` | La même chose pour une seule pièce |

Ouvrir et fermer ne visent que les volets roulants, stores enrouleurs, stores vénitiens et
rideaux : jamais une porte de garage, un portail, un store banne ni un contact sec. `0` arrête
tous les équipements visés.

## Exemples de commandes { #examples }

En reprenant l'exemple ci-dessus (sujet racine `espsomfy-CF8CF4`, équipement n°1 *Baie vitrée*,
groupe n°1 *Rez-de-chaussée*), voici ce que ça donne avec `mosquitto_pub` (adaptez `-h` à
l'adresse de votre courtier) :

```bash
# Ouvrir complètement la Baie vitrée
mosquitto_pub -h 192.168.1.24 -t 'espsomfy-CF8CF4/shades/1/target/set' -m '0'

# La fermer complètement
mosquitto_pub -h 192.168.1.24 -t 'espsomfy-CF8CF4/shades/1/target/set' -m '100'

# L'arrêter en plein mouvement (ou l'envoyer à sa position My si elle est à l'arrêt)
mosquitto_pub -h 192.168.1.24 -t 'espsomfy-CF8CF4/shades/1/direction/set' -m '0'

# La positionner à 30 % fermée
mosquitto_pub -h 192.168.1.24 -t 'espsomfy-CF8CF4/shades/1/target/set' -m '30'

# Ouvrir ses ajours
mosquitto_pub -h 192.168.1.24 -t 'espsomfy-CF8CF4/shades/1/slots/set' -m '1'

# Fermer tous les équipements du groupe "Rez-de-chaussée"
mosquitto_pub -h 192.168.1.24 -t 'espsomfy-CF8CF4/groups/1/target/set' -m '100'

# Désactiver le planning n°2 sans toucher à l'interface
mosquitto_pub -h 192.168.1.24 -t 'espsomfy-CF8CF4/schedules/2/enabled/set' -m '0'

# Lancer la scène n°1
mosquitto_pub -h 192.168.1.24 -t 'espsomfy-CF8CF4/scenes/1/apply/set' -m '1'

# Signaler du vent à la Baie vitrée
mosquitto_pub -h 192.168.1.24 -t 'espsomfy-CF8CF4/shades/1/windy/set' -m '1'

# Fermer toute la maison
mosquitto_pub -h 192.168.1.24 -t 'espsomfy-CF8CF4/home/0/direction/set' -m '1'
```

Et pour suivre en direct tout ce que publie l'appareil (équivalent en ligne de commande de
MQTT Explorer) :

```bash
mosquitto_sub -h 192.168.1.24 -t 'espsomfy-CF8CF4/#' -v
```

## Auto-découverte MQTT { #auto-discovery }

Si **Publier découverte** est activée, l'appareil publie automatiquement des fiches de
configuration reconnues par les plateformes domotiques compatibles (dont Home Assistant,
sous le sujet choisi en **Sujet de découverte**) : chaque équipement apparaît comme un volet
roulant (`cover`) ou un interrupteur (`switch`) selon son type, chaque télécommande liée comme
un capteur, chaque planning comme un interrupteur d'activation accompagné de deux capteurs
(prochain déclenchement, dernier déclenchement), et chaque scène comme une scène (`scene`) à
lancer, sous `[sujet de découverte]/scene/[serverId]/scene[sceneId]/config`. S'y ajoutent une
entité `cover` pour toute la maison, au nom de la maison, et un événement (`event`) par
télécommande écoutée.

Un volet roulant qui gère les ajours reçoit deux entités de plus :

* un interrupteur **ajours** : l'activer ouvre les ajours, le désactiver ferme complètement le
  volet, mais seulement si ses ajours sont ouverts ;
* un capteur **fermeture** : *Ouvert*, *Ajours ouverts* ou *Fermé*.

Leurs textes sont en français si l'appareil est en français, en anglais pour toute autre langue.

!!! tip "Astuce"

    Si Home Assistant est votre cible, préférez l'intégration dédiée
    [ESPSomfy-RTS Enhanced](../index.md#home-assistant) à cette auto-découverte : elle ajoute
    les plannings modifiables, les sauvegardes, les mises à jour et un panneau de réglage.

