# Journaux radio

Le sous-onglet **Journaux** (`Radio → Journaux`) affiche en direct les trames radio reçues. C'est
l'outil de diagnostic central : tant qu'une télécommande n'apparaît pas ici, rien ne fonctionnera.

<img class="on-glb" width="100%" alt="Journaux radio" src="../img/journaux-radio-clair.webp#only-light" /><img class="on-glb" width="100%" alt="Journaux radio" src="../img/journaux-radio-sombre.webp#only-dark" />

Les trames les plus récentes s'affichent **en haut** de la liste. Chaque trame reçue génère une
ligne. Une télécommande répète sa trame tant que le bouton reste enfoncé : un appui bref en
donne souvent une seule, un appui un peu plus long en donne plusieurs, avec le même code.

---

# Les colonnes { #columns }

| Colonne | Contenu |
| :--- | :--- |
| **Clé** | La clé d'obfuscation de la trame. Selon le protocole, elle contient aussi la valeur de commande brute : l'appareil en extrait l'octet de commande pour les protocoles RTW et RTV. |
| **Adresse** | L'adresse 24 bits de la télécommande émettrice. |
| **Commandes** | Le bouton enfoncé (voir la liste ci-dessous). |
| **Code** | Le code tournant (*rolling code*) porté par la trame. |
| **RSSI** | La force du signal reçu pour cette trame. |
| **Bits** | Le nombre de bits de la trame, et le protocole. Le plus souvent 56 ou 80. |
| **Temps** | Heure locale, selon le fuseau défini dans [Options](../configuration/options.md). |

<details markdown="1">
<summary>👉 Les valeurs possibles de la colonne « Commandes »</summary>

`Up` · `Down` · `My` · `My+Up` · `My+Down` · `My+Up+Down` · `Up+Down` · `Prog` · `SunFlag` ·
`Sensor` · `Step Up` · `Step Down`

</details>

## Les boutons { #buttons }

* **`COPIER`** : copie l'intégralité du journal dans le presse-papiers.
* **`EFFACER`** : vide la liste, pour repartir sur une session de test propre.

## Demander de l'aide { #asking-for-help }

Le journal copié est **la pièce jointe la plus utile** que vous puissiez fournir : il contient
l'adresse de vos télécommandes, le protocole, le RSSI et les horodatages. Commencez par
`EFFACER`, reproduisez le problème, puis `COPIER` : vous obtenez une trace courte et lisible
plutôt que des centaines de lignes.

Trois endroits, selon ce que vous cherchez :

| Votre situation | Où aller |
| :--- | :--- |
| **Une question, un réglage qui résiste, une installation à mettre au point** | Un sujet dédié à ESPSomfy-RTS est ouvert sur le [forum HACF](https://forum.hacf.fr/t/espsomfy-rts-pour-la-gestion-de-vos-volets-rts-nouvelle-version/77935). D'autres utilisateurs pourront peut-être vous répondre avant moi. |
| **Un doute sur le fonctionnement attendu, une idée, une demande** | Les [Discussions GitHub](https://github.com/xkain/ESPSomfy-RTS/discussions) du dépôt. |
| **Un défaut reproductible du firmware** | Une [issue GitHub](https://github.com/xkain/ESPSomfy-RTS/issues) : le comportement attendu, celui observé, et la version du firmware. |

!!! tip "Astuce"

    Dans le doute, le **forum** d'abord. Un problème de configuration y trouve généralement sa
    réponse plus vite, et s'il s'avère que le firmware est en cause, l'issue sera ouverte ensuite
    avec un diagnostic déjà dégrossi.

!!! note "Note"

    Pensez à joindre, en plus du journal : la **version du firmware** (visible dans
    [Firmware](../configuration/firmware.md)), votre **modèle de carte**,
    et vos réglages radio — fréquence de base, largeur de bande, etc.

---

# Tester l'émission { #transmission-test }

Depuis la v2.6.5, la page cache un outil d'émission. Le journal prouve qu'une télécommande est
bien **reçue** ; ce test vérifie l'inverse, que l'appareil **émet**.

Pour l'afficher, cliquez **cinq fois de suite** sur l'en-tête bleu du tableau. Le bloc
**Test d'émission** apparaît entre le tableau et les boutons `EFFACER` / `COPIER`.

<img class="on-glb" width="100%" alt="Test d'émission" src="../img/journaux-radio-emission-clair.webp#only-light" /><img class="on-glb" width="100%" alt="Test d'émission" src="../img/journaux-radio-emission-sombre.webp#only-dark" />

* **Adresse émise** : l'adresse de télécommande placée dans la trame, en décimal ou en
    hexadécimal précédé de `0x`. Par défaut `15066597` (`0xE5E5E5`), une adresse qui n'appartient à
    aucun équipement : rien ne bouge. La flèche circulaire remet cette valeur.
* **`ÉMETTRE`** envoie une trame `My`.
* **`SÉRIE DE 10`** en envoie dix, espacées de 1,5 seconde, avec des codes tournants qui se
    suivent.
* Une ligne indique ensuite l'heure, l'adresse et le code de chaque envoi.

Un appareil ne s'entend pas lui-même : **la trame se lit dans le journal d'un autre appareil**,
ou d'un banc de contrôle placé à portée. Comparez l'adresse et les codes affichés des deux côtés.
Avec la série de 10, un code absent du journal de l'appareil récepteur correspond à une trame
perdue.

!!! warning "Attention"

    Gardez l'adresse par défaut. Une autre adresse peut être celle d'une de vos télécommandes, et
    la trame part alors vers les moteurs qui la connaissent.

!!! note "Note"

    Rien n'est enregistré : recharger la page masque le bloc et remet l'adresse par défaut. Si la
    radio est désactivée, le bloc l'indique et n'émet rien.

---

# Identifier le protocole (colonne Bits) { #identify-protocol }

C'est l'usage le plus utile de cette page : savoir quoi choisir au moment d'ajouter un équipement.

| Valeur affichée | Protocole à sélectionner |
|---|---|
| **56-S** | **RTS** standard (56 bits) |
| **80-S** | **RTS** étendu (80 bits) |
| **56-W** | **RTW** (souvent les moteurs de marque ASA) |
| **56-V** | **RTV** |

!!! tip "Astuce"

    Vous hésitez sur le type de vos moteurs ? Ne devinez pas : ouvrez cette page, manipulez la
    télécommande d'origine, et lisez le suffixe. `-S`, `-W` ou `-V` vous donne la configuration
    exacte à appliquer dans [Configurer la Radio](configure.md#protocols-defaults)
    ou sur l'équipement lui-même.

---

# Interpréter le RSSI { #reading-rssi }

L'échelle des valeurs est donnée une fois pour toutes dans
[Interpréter la qualité du signal](configure.md#rssi-quality).

Ce qui est propre à cette page, c'est la lecture que l'on en fait **trame par trame** : un RSSI
faible sur une trame qui apparaît quand même n'est pas forcément un problème, puisque la trame a
été décodée. Ce qui doit vous alerter, c'est une télécommande qui **n'apparaît qu'une fois sur
trois** : le signal est alors à la limite du décrochage. Rapprochez l'appareil, ou revoyez son
emplacement.

---

# Guide de dépannage { #troubleshooting }

## La radio est désactivée, ou l'icône radio reste barrée de rouge { #radio-disabled }

L'ESP32 ne parvient pas à dialoguer avec le module CC1101. Le problème est en amont de la radio :

* **Câblage** : vérifiez les soudures et l'ordre des broches. Attention, l'ordre s'inverse
    (droite/gauche) quand on retourne le module CC1101 pour le brancher.
* **Configuration** : vérifiez que les GPIO saisis dans
    [Assignation GPIO](configure.md#gpio-assignment) correspondent au câblage réel,
    SCLK/CSN/MOSI/MISO en premier.
* **Conflit GPIO** : sur une carte Ethernet, assurez-vous qu'aucune broche SPI n'est partagée avec
    le contrôleur réseau.

## Le RSSI varie, mais rien n'apparaît dans les journaux { #rssi-no-frames }

La radio capte de l'énergie sans réussir à décoder quoi que ce soit. Trois causes, dans cet ordre :

1. **Broches RX et TX inversées.** C'est la plus fréquente, et la plus rapide à écarter.
2. **Fenêtre d'écoute mal placée.** Poussez la **Largeur de bande RX** au maximum
    (`812,50 kHz`) et enregistrez : si des trames apparaissent, c'est un écart de fréquence, et
    c'est la [procédure d'accord](configure.md#tuning) qu'il vous faut.
3. **Bruit ambiant.** Micro-ondes, routeur Wi-Fi, alimentation à découpage à proximité immédiate.

!!! note "Note"

    Ne cherchez pas du côté de la **déviation**, contrairement à ce qu'on lit souvent : elle n'a
    **aucun effet sur la réception**, c'est mesuré. L'explication est dans
    [Qui fait quoi](configure.md#who-does-what).

## Certaines télécommandes apparaissent, d'autres pas { #some-remotes-missing }

C'est un écart de calage entre vos télécommandes, pas une panne. Le cas est traité pas à pas dans
[« 6 équipements sur 8 répondent »](configure.md#example-6-of-8).

## Réception OK mais émission impossible { #no-transmission }

Les trames défilent quand vous utilisez la télécommande, mais l'interface ne fait bouger aucun
équipement :

* **Inversion RX/TX** : le CC1101 ne peut émettre que par **GDO0**. Si GDO0 et GDO2 sont inversés
    dans vos réglages, la réception marchera et l'émission échouera — exactement ce symptôme.
* **Fréquence d'émission** : l'émission n'utilise que la **Fréquence de base**, sans largeur de
    bande pour la rattraper. Si vous avez décentré la fréquence pour récupérer une télécommande en
    réception, vous avez peut-être perdu l'émission vers les autres moteurs.
* **Mémoire du moteur** : les moteurs Somfy ont un nombre limité d'emplacements. S'il est plein,
    le moteur ignore les nouvelles tentatives d'appairage.

Pour savoir si l'appareil émet vraiment, faites le [test d'émission](#transmission-test) et lisez
la trame dans le journal d'un autre appareil.

---

**Pages liées :** [Configurer la Radio](configure.md) ·
[Balayage de Fréquence](frequency-scan.md) · [Équipements](../somfy/devices.md)

