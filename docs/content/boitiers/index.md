---
title: Boîtiers officiels
hide:
  - toc
---

# Boîtiers officiels ESPSomfy-RTS

!!! important "Version livrée : v2.6.x"

    **Les boîtiers sont actuellement livrés avec la dernière version stable v2.6.x**, et le
    resteront tant que la v3.0.0 stable n'est pas sortie. Pour les mettre en service, suivez la
    [notice v2.x](fiche-v2.md).

    Ce qui est décrit ci-dessous pour la v3.0.0 s'appliquera à partir de sa sortie.

Piloter ses volets, stores, portes de garage ou portails Somfy RTS sans être
bricoleur, c'est possible. Je propose à la vente des boîtiers officiels,
**livrés entièrement préconfigurés et testés** : vous les branchez, vous les
connectez à votre réseau, et il ne reste plus qu'à ajouter vos équipements
(et, au besoin, à ajuster la fréquence radio).

Avec le firmware **v3.0.0**, le boîtier est reconnu nativement : l'interface est
simplifiée pour vous.

[Voir les boîtiers](https://www.leboncoin.fr/profile/77a39e2a-ddb5-44c8-828a-954652c46ee7){ .md-button .md-button--primary }
[Notice](fiche-v3.md){ .md-button }

## Prêt à l'emploi, vraiment

Un boîtier officiel est pensé pour qu'on n'ait **rien à configurer** :

<div class="grid cards" markdown>

-   :material-chip:{ .lg .middle } **Aucune broche (GPIO) à régler**

    ---

    L'assignation des broches de la radio est déjà faite : pas de carte à
    choisir dans les menus, pas de schéma à consulter.

-   :material-auto-fix:{ .lg .middle } **Aucun assistant à lancer**

    ---

    Depuis la v3.0.0, il n'y a plus d'assistant de préconfiguration à passer
    après coup : tout est natif pour votre boîtier, l'interface est donc
    simplifiée.

-   :material-translate:{ .lg .middle } **Déjà à votre heure et en français**

    ---

    Interface en français, fuseau horaire Europe/Paris. Rien à corriger au
    premier démarrage.

-   :material-ethernet-cable:{ .lg .middle } **Ethernet sans réglage**

    ---

    Sur l'édition Ethernet & Wi-Fi, le type de carte est déjà connu : vous
    n'avez rien à sélectionner pour activer la connexion filaire.

</div>

Au premier démarrage, il ne reste que le réseau : un assistant de connexion vous
guide, puis vous pouvez
[configurer vos équipements](../v3/home/devices/index.md).

## Deux éditions

<div class="rts-editions" markdown>

<div class="rts-edition" markdown>

### Édition Wi-Fi

<div class="rts-photo" markdown>

![Intérieur du boîtier Wi-Fi](v3/img/boitiers-officiels-7)

<div class="rts-photo__thumbs" markdown>

![Boîtier Wi-Fi, façade en treillis](boitiers/img/boitiers-officiels-1){ .on-glb }
![Boîtier Wi-Fi, façade en vagues](boitiers/img/boitiers-officiels-2){ .on-glb }
![Boîtier Wi-Fi, façade à fentes obliques](boitiers/img/boitiers-officiels-3){ .on-glb }
![Boîtier Wi-Fi, façade à motifs triangulaires](boitiers/img/boitiers-officiels-4){ .on-glb }
![Boîtier Wi-Fi, façade lisse](boitiers/img/boitiers-officiels-5){ .on-glb }

</div>

</div>

- ESP32 D1 Mini
- Module radio E07-M1101D-SMA (CC1101)
- Pont USB-série CP2102, intégré à la carte D1 Mini
- Antenne 3 dBi amovible
- Circuit imprimé (PCB) développé sur mesure
- Assignation des broches : [ESP32 D1 mini](../hardware/components.md#esp32-d1-mini)
- Flash direct sans manipulation
- USB-C
- Voyant d'état intégré, **bleu**

</div>

<div class="rts-edition" markdown>

### Édition Ethernet & Wi-Fi

<div class="rts-photo" markdown>

![Intérieur du boîtier Ethernet & Wi-Fi](v3/img/boitiers-officiels-8)

<div class="rts-photo__thumbs" markdown>

![Boîtier Ethernet & Wi-Fi, façade à croix gravée](boitiers/img/boitiers-officiels-6){ .on-glb }

</div>

</div>

- ESP32 WT32-ETH01
- Module radio E07-M1101D-SMA (CC1101)
- Pont USB-série CH340N, soudé sur le circuit imprimé : le WT32-ETH01 n'a pas d'USB
- Antenne 3 dBi amovible
- Circuit imprimé (PCB) développé sur mesure
- Assignation des broches : [WT32-ETH01](../hardware/components.md#wt32-eth01)
- Flash par un petit bouton sous le boîtier
- USB-C
- Voyant d'état intégré, **vert**
- Ethernet, avec un secours Wi-Fi possible : si le câble est coupé, le boîtier
  bascule sur votre réseau Wi-Fi

</div>

</div>

## Quelle version a mon boîtier ?

Une méthode simple vous renseigne : **branchez votre boîtier et regardez son
voyant d'état**.

- **Le voyant s'allume pendant cinq secondes** : votre boîtier est en
  **v3.x et +**. Sa couleur dépend de l'édition :

  | Votre boîtier | Voyant en v3.x et + |
  |---|---|
  | Édition Wi-Fi | **Bleu** |
  | Édition Ethernet & Wi-Fi | **Vert** |

- **Le voyant ne s'allume pas** : votre boîtier est en **v2.x.x**.

Vous pouvez aussi lire la version dans l'interface, sous **Appareil › Système**,
ou sur la page de connexion.

Un boîtier en v2.x.x peut passer en v3 : voir
[Passer de la v2 à la v3](../v3/migration.md). En attendant, sa notice est la
[notice v2.x](fiche-v2.md).

## Bien alimenter son boîtier

Utilisez un chargeur de téléphone (5 V) stable et de bonne qualité :

| Votre boîtier | Chargeur |
|---|---|
| Édition Wi-Fi | **1 A** au minimum |
| Édition Ethernet & Wi-Fi | **1,5 A** au minimum |

Si vous avez un doute sur la puissance fournie par le port USB d'une box, d'une TV ou
d'un autre appareil, préférez un chargeur branché sur une prise de courant.

Le WT32-ETH01 de l'édition Ethernet & Wi-Fi supporte mal les micro-coupures et les
sous-tensions, qui peuvent l'endommager définitivement. Un petit onduleur l'en protège.

**Quel câble ?** Un câble **USB-A vers USB-C** ordinaire, sur un chargeur à prise USB-A.

!!! warning "Le boîtier ne s'allume pas avec un câble USB-C vers USB-C ?"

    Il n'est pas forcément en panne. Un chargeur à prise USB-C ne fournit du courant que
    s'il reconnaît l'appareil branché, ce qui n'est pas garanti avec ce boîtier. Essayez
    avec un câble USB-A vers USB-C et un chargeur à prise USB-A.

## Où les trouver

Je vends les boîtiers **exclusivement en France**. Mes annonces en cours sont
accessibles depuis le bouton ci-dessous.

[Voir les boîtiers](https://www.leboncoin.fr/profile/77a39e2a-ddb5-44c8-828a-954652c46ee7){ .md-button .md-button--primary }

!!! tip "Un achat qui fait avancer le projet"

    Chaque boîtier acheté soutient directement mon travail de développement sur
    ESPSomfy-RTS. Merci à celles et ceux qui font ce choix.
