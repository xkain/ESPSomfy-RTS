# Page d'accueil

Tant qu'aucune pièce, aucun équipement et aucun groupe n'existe, l'interface s'ouvre sur une
**page d'accueil** qui guide la mise en service en quatre étapes. Cette page présente d'abord
l'ossature de l'interface, la même sur toutes les pages, puis l'accueil lui-même.

Pour un parcours pas à pas, du premier allumage au premier équipement, voir
[Premiers pas](getting-started.md).

![Page d'accueil de l'interface](v3/img/accueil-page){ .on-glb }

## L'ossature de l'interface { #layout }

### La barre latérale { #menu }

![Barre latérale, dépliée et repliée](v3/img/accueil-barre-laterale){ .on-glb }

La barre latérale porte, de haut en bas :

| Zone | Ce qu'elle montre ou permet |
|---|---|
| **En-tête** | le logo, le nom ESPSomfy-RTS et un bouton qui replie ou déplie la barre |
| **Recherche** | `Rechercher…` trouve une page, un réglage ou un objet par son nom (voir [plus bas](#search)) |
| **Tableau de bord** | l'écran principal ; dessous, le nombre d'équipements et combien sont ouverts |
| **Habitation** | ses trois listes, [Équipements](home/devices/index.md), [Groupes](home/groups/index.md) et [Pièces](home/rooms.md), chacune avec son nombre. La flèche replie ces trois lignes : les nombres passent alors sous **Habitation**, et un clic sur l'un d'eux ouvre sa liste. |
| **Scènes**, **Plannings** | [Scènes](home/scenes/index.md) et [Plannings](home/schedules/index.md), avec leur nombre |
| **Domotique** | [Home Assistant](home-automation/home-assistant/index.md), [MQTT](home-automation/mqtt/index.md), [Déclencheurs](home-automation/triggers.md) |
| **Appareil** | [Réseau](controller/network/index.md), [Radio](controller/radio/index.md), [Sécurité](controller/security.md), [Préférences](controller/preferences/index.md), [Système](controller/system/index.md) |
| **Mise à jour disponible** | seulement quand une version plus récente existe : son numéro et `Voir`, qui ouvre [Système](controller/system/updates.md) |
| **Pied** | l'état du réseau, la radio et `Redémarrer` (voir ci-dessous) |

Le pied de la barre résume l'état de l'appareil :

| Indicateur | Ce qu'il montre |
|---|---|
| **Wi-Fi** ou **Ethernet** | le lien actif, avec un point vert (établi) ou rouge (coupé), et la durée de fonctionnement depuis le dernier démarrage. Au survol : **Appareil** (depuis le démarrage) et le lien, **Wi-Fi**, **Ethernet / PoE** ou **Point d'accès (AP)** (depuis la connexion actuelle). |
| **Radio** | `Active` ou `Désactivée`. Si l'indicateur d'activité radio est allumé dans [Personnaliser le tableau de bord](dashboard/customize.md#display), la case s'éclaire à chaque trame émise ou reçue. |

Au-dessus des pages, sauf sur le tableau de bord, une barre rappelle où vous êtes (la section,
la page, puis l'onglet ou l'objet ouvert) et porte `Aide sur cette page`, qui ouvre la page de
cette documentation qui la décrit.

#### Barre dépliée ou repliée { #collapsed }

Repliée, la barre ne garde que les icônes ; le nom de chaque entrée s'affiche au survol. Le
réglage **Barre latérale** de [Préférences › Apparence](controller/preferences/index.md) choisit :

| Choix | Effet |
|---|---|
| `Automatique` | repliée quand la fenêtre fait moins de 1 100 px de large, dépliée au-delà |
| `Dépliée` | toujours dépliée |
| `Repliée` | toujours repliée |

Le bouton de l'en-tête de la barre change ce même réglage.

#### Rechercher { #search }

La touche `/` ou ++ctrl+k++ place le curseur dans la recherche, d'où que vous soyez. Elle trouve
une page, un réglage, un équipement, un groupe, une pièce, une scène ou un planning, et accepte les
codes de tuiles : voir [La recherche](search.md).

### Sur téléphone : l'en-tête et le menu { #phone }

Sous 768 px, la barre latérale disparaît de l'écran :

* **en haut**, l'en-tête montre le titre de la page et une flèche de retour. Sur le tableau de
    bord, il porte à la place les commandes de toute la maison (monter, arrêter, descendre), le
    nombre d'équipements ouverts et un menu ⋯ : `Ajouter` et `Personnaliser`. L'indicateur
    d'**activité radio**, s'il est activé, y clignote à chaque trame ;
* le bouton **Menu** (☰), en haut à droite, ouvre la barre latérale par-dessus la page. Son
    en-tête porte alors le nom de l'appareil, qui ouvre son état détaillé (réseau, signal,
    adresse, durée de fonctionnement, dernier redémarrage, version), et `Aide sur cette page`.
    Les sections Domotique et Appareil s'y présentent en tuiles. Un glissement vers la gauche,
    ou la croix, la referme.

![Menu sur téléphone](v3/img/accueil-menu-telephone){ .on-glb width="300" }

Quand le réseau mérite votre attention, un **bandeau** s'affiche sous l'en-tête. Sauf le
premier, il mène à la page [Réseau](controller/network/index.md) :

| Bandeau | Quand |
|---|---|
| *Vous êtes connecté au réseau de l'appareil.* | aucun réseau n'est encore enregistré et vous êtes sur le [point d'accès](../help/access-point.md) de l'appareil |
| *Point d'accès de secours : « … » ne répond pas* | le réseau enregistré ne répond pas et l'appareil a ouvert son point d'accès de secours |
| *Câble Ethernet débranché : l'appareil est passé en Wi-Fi* | en mode Ethernet avec repli Wi-Fi, le câble ne répond plus |
| *Signal Wi-Fi faible* | à -80 dBm ou moins |

## L'accueil : quatre étapes { #steps }

*Prêt à démarrer ? Suivez le guide.* Le bouton principal mène toujours à l'étape à faire :
`Configurer le réseau`, `Régler vos préférences`, `Configurer la radio`, puis `Ajouter mon
premier équipement`. Dessous, deux liens : `Restaurer une sauvegarde`, si vous remplacez un
ancien appareil, et `Voir le guide`, qui ouvre cette page.

| Étape | Ce qu'elle demande | Quand elle est faite |
|---|---|---|
| **1. Se connecter** | relier l'appareil à votre box, en Wi-Fi ou en Ethernet | *C'est fait : l'appareil a rejoint le réseau Wi-Fi* (avec son nom), ou *relié à votre réseau en Ethernet* |
| **2. Régler vos préférences** | l'heure et la position pour vos plannings, le thème et la couleur | le fuseau de l'appareil est celui du navigateur et la position est renseignée |
| **3. Régler la radio** | choisir le module radio et l'activer | *La radio est activée* |
| **4. Ajouter un équipement** | appairer votre premier équipement avec sa télécommande en main | — |

L'étape en cours est mise en avant. Une carte qui reste à faire, et qui n'attend pas une étape
précédente, porte un bouton vers la page qui la règle ; une étape faite affiche **Fait**. Une fois la radio activée, les préférences encore à régler sont marquées
*Recommandé* : elles ne bloquent pas l'ajout du premier équipement.

* Tant que l'appareil n'est pas relié à votre réseau, les préférences attendent : *Disponible une
    fois l'appareil relié à internet, d'où il tire l'heure.*
* Les préférences sont conseillées, jamais bloquantes : la radio reste accessible avant elles.
* L'étape 4 ne s'ouvre qu'une fois la radio activée.

Les états se mettent à jour tout seuls, à chaque changement de réseau ou de radio et à chaque
affichage de la page. En bas, **Et ensuite ?** donne trois idées : ouvrir au lever du soleil, tout
fermer d'un seul geste, piloter depuis Home Assistant.

!!! note "Note"

    Dès qu'une pièce, un équipement ou un groupe existe, l'accueil ne s'affiche plus : le
    [tableau de bord](dashboard/index.md) prend sa place.

## Pas à pas { #step-by-step }

1. **Réseau** : l'[assistant de connexion](controller/network/connection-wizard.md), ou la page
    [Réseau](controller/network/index.md).
2. **Préférences** : la page [Préférences](controller/preferences/index.md), onglet **Langue & région**.
3. **Radio** : la page [Radio](controller/radio/index.md) et le
    [test des télécommandes](controller/radio/remote-test.md). Si toutes vos télécommandes
    sont reconnues, aucun réglage radio n'est nécessaire.
4. **Premier équipement** : la [mise en service d'un
    équipement](home/devices/create.md).
