# Dépannage radio

Le point de départ quand des équipements n'obéissent pas, ou mal — cette page rassemble le
diagnostic radio, dans l'ordre où le mener. Pour vérifier que vos télécommandes sont reconnues,
voir le [test des télécommandes](remote-test.md) ; pour l'outil de balayage manuel,
voir [Balayage de fréquence](frequency-scan.md).

## 1. Vérifier d'abord que la radio tourne { #radio-running }

Un signe se lit avant même d'ouvrir la page Radio : en bas de la barre latérale, la ligne
**Radio** affiche *Désactivée* au lieu de *Active*. Le module CC1101 n'est alors pas en service,
et aucun réglage de fréquence ne peut aider tant que ce point n'est pas réglé :

* **Radio éteinte** : le bandeau de la page Radio affiche *La radio est désactivée*, ou *Enregistrez
    pour appliquer le changement*. Rien n'est écouté ni émis. Passez **Module radio** à `Oui`, puis
    enregistrez.
* **Le module ne répond pas** : **Module radio** est à `Oui` et enregistré, mais la radio reste
    désactivée. L'ESP32 ne parvient pas à parler au module CC1101.
    * Vérifiez le câblage et l'ordre des broches — attention, les broches sont inversées
        (gauche/droite) selon le sens dans lequel vous branchez le module.
    * Si vous êtes sur une carte Ethernet, assurez-vous qu'aucune broche radio (SCK, CSN, MOSI,
        MISO) n'est partagée avec le contrôleur Ethernet — voir
        l'onglet [Matériel](index.md#hardware).
    * Vérifiez que le **Modèle de carte** de l'onglet Matériel, ou les broches saisies à la main,
        correspondent bien à votre câblage physique.

## 2. Le test des télécommandes { #remote-test }

Avant tout réglage, lancez le [test des télécommandes](remote-test.md) depuis l'onglet
**Réception** de la page Radio. Une télécommande **reconnue** a été décodée avec les réglages
actuels : vos équipements répondront. C'est la seule preuve de bout en bout, pas une simple mesure
de fréquence. Si toutes le sont, **les fréquences n'ont pas à changer**. Pour un signe de vie plus
simple, le bandeau de la page Radio compte aussi les **Trames reçues**.

* **Télécommande entendue mais l'équipement ne bouge toujours pas** → voir
    [§4 Réception OK mais rien ne bouge](#reception-ok).
* **Télécommande non reconnue** → si un ou deux appuis ne donnent rien, ce n'est le plus souvent
    ni la pile ni la portée, mais sa fréquence : choisissez `Mesurer sa fréquence`. Hors de la
    fenêtre d'écoute, le test propose un réglage ; dedans, il renvoie vers le décodage, la pile ou
    la portée. Ce chemin ne demande aucune connaissance technique.

## 3. Comprendre pourquoi un décalage de fréquence empêche la réception { #frequency-offset }

Le CC1101 n'écoute qu'une tranche étroite autour de sa **fréquence de base**, large de sa
**largeur de bande RX** — concrètement une fenêtre de `[fréquence − bande/2, fréquence +
bande/2]`. Une télécommande qui émet en dehors de cette fenêtre, même de peu, n'est tout
simplement pas vue : rien n'apparaît dans le journal, même en insistant sur le bouton.
Voir [Comprendre la fenêtre d'écoute](index.md#listening-window) pour le
détail et des exemples chiffrés.

C'est fréquent avec des télécommandes Somfy plus anciennes, ou simplement un exemplaire qui
dérive un peu de la valeur nominale de 433,42 MHz — rien d'anormal, le standard tolère cet
écart, c'est à l'appareil de s'y adapter plutôt que l'inverse.

**Deux outils pour corriger ça**, du plus simple au plus complet :

* Le [test des télécommandes](remote-test.md) (recommandé) : mesure chaque
    télécommande et calcule lui-même la fréquence centrale et la largeur de bande qui les couvre
    toutes.
* Le [balayage](frequency-scan.md) (lien `Balayer la bande sans assistant`, à la première
    étape de l'assistant) : affiche en direct le signal sur toute la bande 433 MHz pendant que vous
    maintenez un bouton enfoncé, et retient le milieu de la plage où la télécommande est entendue ;
    `Écouter à …` le recopie dans la **Fréquence d'écoute**. Plus brut, utile si vous voulez
    comprendre ce qui se passe plutôt que laisser l'assistant calculer à votre place.

!!! tip "Astuce"

    Dans les deux cas, ne collez pas la télécommande contre l'antenne : à bout portant, le
    récepteur peut saturer et fausser la mesure. Le signal mesuré ne dit rien de la réception à
    l'endroit où vous utilisez d'habitude la télécommande.

## 4. Réception OK, mais rien ne bouge { #reception-ok }

Si le journal (**Radio → onglet Journal**) affiche bien les trames de votre télécommande d'origine,
le problème n'est plus la réception :

* **L'équipement obéit mal ou pas du tout aux commandes de l'interface** : montez d'abord la
    **Puissance d'émission** à 11 dBm (onglet [Émission](index.md#transmission)). Si même à
    11 dBm rien ne change, la fréquence du moteur a peut-être un peu dérivé. Abaissez alors
    légèrement la **Fréquence d'émission**, **par petits pas**, vers la fréquence sur laquelle émet
    la télécommande de ce moteur, que le [test des télécommandes](remote-test.md) ou le
    [balayage](frequency-scan.md) mesure. Essayez l'équipement après chaque pas.
* **Émission impossible (TX)** : le CC1101 ne peut émettre que via la broche **GDO0** — pas
    GDO2. Si vos réglages GDO0/GDO2 sont inversés, la réception continue de fonctionner (elle
    accepte les deux broches) mais toute commande envoyée depuis l'interface reste muette :
    télécommandes reconnues, équipements immobiles. Pour vérifier l'émission elle-même, utilisez
    le [test d'émission](index.md#transmit-test) avec un autre appareil à portée.
* **Mémoire du moteur pleine** : les moteurs Somfy ont un nombre limité d'emplacements de
    télécommandes mémorisées. Si elle est pleine, le moteur ignore silencieusement toute nouvelle
    tentative d'appairage — voir [Appairage](../../home/devices/pairing.md).
* **Adresse inconnue dans le journal** : si la ligne affiche *Télécommande inconnue*, la trame
    vient d'une télécommande que vous n'avez pas (encore)
    liée à cet équipement — voir [Liaison Télécommande](../../home/devices/edit.md#remotes).

## 5. Lire le journal pour comprendre ce qui se passe { #reading-the-log }

L'onglet **Journal** de **Radio** affiche chaque trame décodée en temps réel, la plus récente en haut —
voir l'onglet [Journal](index.md#log) pour le détail complet de chaque colonne et des boutons.
Pour un diagnostic rapide :

* Une trame marquée **invalide** (badge rouge) a été reçue mais ne respecte pas le format
    attendu — le symptôme typique d'un réglage encore limite, pas forcément d'un échec total.
    Voir [Reconnaître une trame invalide](index.md#invalid-frame) pour les causes exactes.
* **RSSI** : plus la valeur est proche de 0, meilleure est la réception — 🟢 vert au-dessus de
    -70 dBm, 🟠 orange entre -70 et -85 dBm, 🔴 rouge en dessous de -85 dBm (voir
    [le détail des seuils](index.md#rssi)).
* `Copier` récupère les trames actuellement affichées (recherche et filtre **Valides**
    appliqués) dans le presse-papiers — indispensable pour demander de l'aide sur le forum ou
    GitHub.

!!! important "Important"

    Évitez de placer l'appareil près d'un micro-ondes ou d'un routeur Wi-Fi : ces deux sources
    génèrent du bruit dans la bande 433-434 MHz qui peut masquer vos télécommandes.

