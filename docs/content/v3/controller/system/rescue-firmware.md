# Firmware de secours

Le firmware de secours est un second programme, rangé à part dans l'appareil. Il ne pilote aucun
équipement, mais il sait **installer un firmware** et **réinitialiser des réglages**, et il reste
disponible même quand le firmware principal est abîmé, effacé ou incapable de démarrer.

---

![firmware de secours](v3/img/firmware-de-secours-1){ .on-glb }

## Pourquoi il existe { #why }

Il prend la suite de la réinitialisation par coupures d'alimentation apparue en v2.5.0, et va
plus loin sur trois points.

**Plus de place pour le firmware.** Une mise à jour en ligne classique (OTA) réserve deux
emplacements de même taille : le firmware tourne dans l'un pendant que le suivant s'écrit dans
l'autre. Sur une mémoire flash de 4 Mo, chacun ne disposait que de 1 792 Ko, et l'un des deux
restait vide la plupart du temps. Ici, le firmware principal n'a plus qu'un emplacement, et
c'est le firmware de secours, bien plus petit, qui l'écrit. Le firmware principal dispose
ainsi de 2 368 Ko, soit 576 Ko de plus (un tiers), sans renoncer aux mises à jour en ligne.

**Une mise à jour qui ne laisse jamais l'appareil sans rien.** Le firmware principal ne s'écrit
jamais lui-même. Chaque mise à jour passe par le firmware de secours : l'appareil y redémarre,
reçoit l'image, l'écrit, puis redémarre sur le nouveau firmware. Votre configuration (réseau,
sécurité, équipements, plannings) n'est pas touchée. Si quelque chose tourne mal (envoi coupé,
image refusée, nouveau firmware qui plante au démarrage), l'appareil revient sur le firmware de
secours au lieu de rester inutilisable.

**Un dépannage qui ne dépend pas du firmware en panne.** L'ancienne réinitialisation vivait
dans le firmware principal : s'il ne démarrait plus, elle disparaissait avec lui. Le firmware
de secours est rangé à part. Wi-Fi erroné, code PIN oublié, réglage qui bloque l'interface :
il efface précisément ce qu'il faut, même quand le firmware principal ne démarre plus. Le
firmware principal s'en trouve allégé d'environ 16 Ko.

Il est différent du **point d'accès de secours** habituel, celui qui s'ouvre quand l'appareil n'a
pas ou plus de Wi-Fi : voir [la comparaison plus bas](#access-point).

## 1. Quand l'appareil y passe { #when }

| Cas | Ce qui se passe |
| :--- | :--- |
| **Mise à jour** (en ligne ou par fichier) | l'interface fait passer l'appareil sur le firmware de secours, envoie l'image, puis le ramène sur le nouveau firmware ; vous n'avez rien à faire |
| **Bouton** `Redémarrer sur le firmware de secours` | page **Appareil › Système**, onglet **Mises à jour**, tuile **Installation manuelle** ; sa page s'ouvre ensuite d'elle-même |
| **Trois coupures d'alimentation** | pour un appareil dont l'interface ne répond plus ; voir [la section suivante](#three-power-cuts) |
| **Nouveau firmware qui plante** | s'il plante, ou si le courant est coupé, avant 60 secondes de fonctionnement, l'appareil revient seul sur le firmware de secours |
| **Stockage illisible** | si le système de fichiers ne se monte plus, même après un formatage, l'appareil y bascule seul |

## 2. Trois coupures d'alimentation { #three-power-cuts }

Débranchez et rebranchez l'appareil **trois fois de suite**, chaque coupure dans les 5 secondes qui
suivent le démarrage précédent. C'est un geste physique, pas un bouton à maintenir.

<figure>
  <iframe src="../../img/trois-coupures/index.html" title="Séquence des trois coupures d'alimentation" loading="lazy"
    style="width:340px; max-width:100%; aspect-ratio:2/3; border:0;"></iframe>
  <figcaption>Les trois coupures doivent s'enchaîner rapidement, chacune dans la fenêtre de 5 secondes
  qui suit le redémarrage précédent. Animation en accéléré : la lueur rouge est le voyant
  d'alimentation de la carte, la lueur bleue la LED de statut décrite ci-dessous.</figcaption>
</figure>

| Démarrage | LED |
| :--- | :--- |
| 1er et 2e | **allumée fixe** pendant les 5 secondes |
| 3e | **clignotement rapide** pendant 1,5 seconde : c'est bon, l'appareil redémarre sur le firmware de secours |

Le compteur repart de zéro dès que l'appareil reste alimenté plus de 5 secondes. Ensuite, sur les
[boîtiers officiels](../../../boitiers/fiche-v3.md), la LED **clignote lentement** tant que
l'appareil est sur le firmware de secours. Sur une carte générique, elle reste éteinte : sa broche
est un réglage, que le firmware de secours ne reprend pas pour ne pas risquer de gêner l'Ethernet.

Sur les [boîtiers officiels](../../../boitiers/fiche-v3.md), la LED est déjà câblée et
reconnue. Sur une carte générique, indiquez sa broche et sa polarité dans
[Témoin LED de statut](status-led.md) pour voir le même signal.

!!! note "Sans firmware de secours"

    S'il est absent ou abîmé, les trois coupures ne mènent nulle part : l'appareil démarre
    normalement. La tuile **Espace des firmwares** le signale et propose de le réinstaller,
    voir [Version et mise à jour](#update).

## 3. Comment s'y connecter { #connect }

Le firmware de secours reprend la configuration de l'appareil : même réseau Wi-Fi ou Ethernet, même
adresse, même nom (par exemple `http://espsomfyrts.local`), même code PIN ou mot de passe. Si
plusieurs points d'accès ou répéteurs portent le nom de votre réseau, il rejoint celui qu'il reçoit
le mieux.

Après les **trois coupures**, il ouvre **en plus** un réseau Wi-Fi **ouvert**, nommé
**`ESPSomfy-RESCUE`**, à l'adresse `192.168.4.1`. Un portail captif propose généralement d'ouvrir la
page sur votre téléphone.

Si l'appareil n'a **pas de réseau** et que vous y êtes arrivé par le bouton, il rouvre **son point
d'accès habituel**, avec le même nom et le même mot de passe ; l'appareil répond à `192.168.4.1`.

!!! tip "Retour automatique"

    Sans aucune activité pendant **10 minutes**, l'appareil revient seul sur son firmware
    principal, s'il est intact. Une entrée involontaire ne le laisse donc pas hors service. Après
    les trois coupures, le délai ne court pas tant qu'un téléphone reste connecté au réseau
    **`ESPSomfy-RESCUE`**.

## 4. La page { #page }

La page s'ouvre sur une question, **Que voulez-vous faire ?**, et l'en-tête rappelle la version du
firmware de secours, le nom de l'appareil et son adresse.

| Élément | Rôle |
| :--- | :--- |
| **Firmware installé** | la version du firmware principal, ou **Aucun firmware valide** |
| `Installer un firmware` | ouvre l'écran d'installation, voir [la section suivante](#install) |
| `Réinitialiser` | ouvre l'écran de réinitialisation, voir [Réinitialiser](#reset) |
| `Revenir au firmware` | quitte le firmware de secours sans rien changer ; grisé s'il n'y a aucun firmware valide |

## 5. Installer un firmware { #install }

![Firmware de secours, écran Installer un firmware](v3/img/firmware-de-secours-installer){ .on-glb }

| Élément | Rôle |
| :--- | :--- |
| **Le fichier qui correspond à votre appareil** | le nom du fichier à choisir, la partie propre à votre carte en couleur, comme dans [Reconnaître le bon fichier](updates.md#manual) |
| **Code PIN** ou **mot de passe** | présent seulement si la sécurité est activée ; demandé même après les trois coupures : seul l'écran Réinitialiser s'en passe alors |
| Zone de dépôt | cliquez, ou glissez-y le fichier `.bin` |
| `Installer` | envoie le fichier ; l'appareil redémarre et la page recharge l'interface habituelle |

L'appareil refuse un fichier bâti pour une autre puce, pour une autre table de partitions, ou
abîmé. Dans ce cas, le firmware déjà en place n'est pas forcément conservé : installez le bon
fichier.

!!! warning "Pas de fichier `_rescue_` sur cette page"

    Cette page attend le **firmware principal** (`_ota_`). Un fichier `_rescue_` n'y est reconnu
    qu'une fois écrit à la place du firmware : il est refusé, et l'appareil reste sur le firmware
    de secours jusqu'à l'envoi du bon fichier. Pour remplacer le firmware de secours, passez par
    l'interface, voir [Version et mise à jour](#update).

## 6. Réinitialiser { #reset }

![Firmware de secours, écran Réinitialiser](v3/img/firmware-de-secours-reinitialiser){ .on-glb }

Cochez ce qu'il faut effacer, puis `Réinitialiser et redémarrer` : le bouton passe au rouge et
devient `Confirmer l'effacement`. **Rien n'est effacé avant ce second clic.** L'appareil revient
ensuite sur son firmware principal.

Après **Réseau** ou **Tout effacer**, l'appareil redémarre sans réseau : la page indique le Wi-Fi
ouvert à rejoindre (le nom de l'appareil, ou `ESPSomfyRTS` quand **Tout effacer** ou
**Réglages système** est coché, puisque le nom est effacé) et l'adresse
`http://192.168.4.1`. Après les trois coupures, elle vous invite à rejoindre votre réseau habituel.

| Case | Ce qui est effacé |
| :--- | :--- |
| **Réseau** | Wi-Fi, adresse IP, Ethernet, et le mot de passe du [point d'accès](../../../help/access-point.md), qui redevient ouvert |
| **Sécurité** | code PIN, identifiant et mot de passe |
| **Radio** | module, broches, fréquence, puissance |
| **Réglages système** | MQTT, heure, nom de l'appareil et toutes les préférences, y compris celles du [témoin LED](status-led.md) |
| **Équipements, groupes et pièces** | avec les plannings, les répéteurs et les télécommandes écoutées |
| **Langues et modèles téléchargés** | langues et modèles de télécommande téléchargés ; la langue d'origine et les modèles intégrés restent. Efface aussi un stockage devenu illisible |
| **Tout effacer** | retour à l'état d'usine, codes tournants compris : vos moteurs devront être réappairés |

!!! important "Sans code : après les trois coupures seulement"

    Si la sécurité est activée, le firmware de secours demande le code PIN ou le mot de passe, comme
    la page **Système**. Il ne s'en passe qu'après les **trois coupures**, depuis le réseau
    **`ESPSomfy-RESCUE`** : c'est ainsi qu'on réinitialise un code oublié, et le geste physique
    garantit que vous êtes devant l'appareil.

!!! tip "Avant d'effacer"

    Si l'appareil fonctionne encore, faites une [sauvegarde](index.md#backup) : équipements,
    groupes et plannings ne reviennent qu'avec elle.

## 7. Version et mise à jour { #update }

Le firmware de secours a sa propre version, **v1.0** pour la première. La tuile **Espace des
firmwares** (onglet **État du système**) l'affiche avec la place qu'il occupe ; sa page la rappelle
dans son en-tête.

Il n'est pas dans le fichier du firmware principal : il se met à jour à part.

* **Automatiquement**, après une [mise à jour en ligne](updates.md#online) :
    si la version installée apporte un autre firmware de secours, l'interface l'envoie à la fin
    (« Mise à jour du firmware de secours… »). En cas d'échec, le message de réussite le signale et
    l'ancien reste en place : il fonctionne toujours.
* **À la main**, avec `Installer depuis un fichier` : choisissez le fichier
    `ESPSomfyRTS_vX.X.X_rescue_<carte>.bin` de la release. L'interface le reconnaît et demande
    confirmation. Le firmware principal n'est pas touché ; l'appareil redémarre ensuite.
* **S'il est absent ou abîmé**, la tuile **Espace des firmwares** affiche **Absent ou invalide**
    et un bouton `Réinstaller`, qui l'envoie depuis les versions publiées.

## 8. Quand faut-il passer par l'USB { #usb }

Le firmware de secours se suffit à lui-même, sauf dans deux cas :

* **Passage de la v2.x à la v3** : l'organisation de la mémoire change, voir [la migration](../../migration.md) ;
* **Firmware de secours absent ou abîmé, et firmware principal qui ne démarre plus**. Tant que le
  firmware principal fonctionne, le bouton `Réinstaller` suffit, voir
  [Version et mise à jour](#update).

Dans ces deux cas, utilisez l'[installateur web](../../../tools/web-installer.md).

!!! important "Boîtier Wi-Fi & Ethernet"

    Maintenez le **bouton poussoir** situé sous le boîtier enfoncé avant de cliquer sur
    `Installer` dans l'installateur web. Relâchez-le dès que l'effacement commence.
    À la fin, le boîtier quitte le mode flash en redémarrant de lui-même.

## 9. Si vous veniez de la v2 { #v2 }

Le firmware de secours remplace le [Factory Reset](../../../v2/maintenance/factory-reset.md) de la
v2.x, qui effaçait **sans rien montrer ni choisir**.

| | v2.x : Factory Reset | v3.x : firmware de secours |
| :--- | :--- | :--- |
| **Le geste** | 3 ou 6 coupures d'alimentation | **3 coupures** d'alimentation |
| **Après les coupures** | efface le réseau et la sécurité, **sans demander** | ouvre une page où **vous choisissez** ce qu'il faut effacer |
| **Retour à l'état d'usine** | 6 coupures : effacement complet **à l'aveugle** | la case **Tout effacer**, volontaire et confirmée |
| **Pour tout laisser intact** | impossible une fois lancé | `Revenir au firmware` ne change rien |
| **Réinstaller le firmware** | par USB | depuis la même page |

## 10. Différence avec le point d'accès de secours { #access-point }

Voir aussi la page [Point d'accès de secours](../../../help/access-point.md).

| | Point d'accès de secours | Firmware de secours |
| :--- | :--- | :--- |
| **Nom du réseau** | nom d'hôte de votre appareil (`ESPSomfyRTS` par défaut) | `ESPSomfy-RESCUE` après les trois coupures |
| **Mot de passe** | celui que vous avez configuré | aucun |
| **Se déclenche quand** | l'appareil ne peut pas rejoindre le Wi-Fi ou l'Ethernet configuré | trois coupures d'alimentation, le bouton de l'interface, ou un firmware principal en échec |
| **Ce qui tourne** | l'interface complète, normale | une page à part, sans radio ni MQTT |
| **À quoi ça sert** | reconfigurer le réseau | installer un firmware, réinitialiser des réglages |

## Étape suivante { #next }

* [Mises à jour du firmware](updates.md)
* [Sauvegarder et restaurer](index.md#backup)
* [Installateur web](../../../tools/web-installer.md)
