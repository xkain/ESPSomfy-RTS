# Contrôle des moteurs avec GPIO

Un équipement peut être commandé par les **broches** de l'appareil plutôt que par la radio : des
relais câblés sur un moteur filaire (`IO-Relay`), ou les touches d'une télécommande ouverte et
câblée (`IO_Remote`), pour un moteur dont le protocole radio n'est pas pris en charge. Un
équipement ainsi câblé se pilote comme les autres : tableau de bord, groupes, scènes, plannings,
télécommandes liées, MQTT et Home Assistant.

!!! important "Rien à voir avec io-homecontrol"

    `IO-Relay` et `IO_Remote` sont des noms internes à ESPSomfy-RTS. Ils n'ont aucun lien avec
    le protocole radio **Somfy io-homecontrol**, qu'ESPSomfy-RTS ne pilote pas : seul le RTS
    est pris en charge.

## Choisir le protocole { #protocol }

La page de création ne propose que les protocoles radio. Créez l'équipement normalement, puis,
dans sa fiche, onglet **Réglages**, section [Communication](../home/devices/edit.md#communication),
passez **Protocole** à `IO-Relay` ou `IO_Remote`. Les broches **Monter**, **My** et
**Descendre** s'affichent selon le protocole et le type, et l'étape **Appairage** disparaît de la
mise en service : il n'y a pas de radio à appairer.

![Section Communication d'un équipement passé en IO-Relay](v3/img/gpio-io-relay){ .on-glb }

Les [temps de course](../home/devices/calibration.md) restent à mesurer : ce sont eux qui
disent à l'appareil quand relâcher la broche, surtout pour un moteur sans fin de course.

## IO-Relay : des relais câblés { #io-relay }

L'appareil tient une broche active tant que dure le mouvement, et la relâche à l'arrivée.

| Type d'équipement | Broches | Ce que fait l'appareil |
|---|---|---|
| Store, volet, rideau, portail… | **Monter**, **Descendre** | **Monter** active pendant une montée, **Descendre** pendant une descente, aucune à l'arrêt. Jamais les deux à la fois |
| **Interrupteur (2 boutons)** | **Monter**, **Descendre** | **Monter** active quand l'interrupteur est en marche, **Descendre** quand il est à l'arrêt : l'une des deux l'est toujours |
| **Interrupteur (1 bouton)** | **Descendre** | active tant que l'interrupteur est en marche |

En mode **Impulsion** (voir [Contact](../home/devices/edit.md#contact)), un
interrupteur relâche sa broche d'elle-même après la durée réglée, de 50 à 10 000 ms.

Une broche active est à l'état **haut** (3,3 V). Beaucoup de modules de relais du commerce
collent à l'état **bas** : pour eux, passez **Déclenchement niveau bas** à `Oui`, sinon le relais
reste collé au repos et se relâche pendant la commande.

## IO_Remote : une télécommande câblée { #io-remote }

L'appareil simule un appui sur la touche voulue : il active la broche correspondante pendant un
instant (200 ms par répétition de la commande), puis la relâche.

| Type d'équipement | Broches |
|---|---|
| Store, volet, rideau, portail… | **Monter**, **My**, **Descendre** |
| **Interrupteur (2 boutons)** | **Monter**, **Descendre** |
| Porte de garage ou portail **1 bouton**, **Interrupteur (1 bouton)** | **Descendre** seule |

La télécommande reste utilisable à la main, mais l'appareil n'en sait rien : un équipement
commandé ainsi depuis sa télécommande n'a plus une position juste dans l'interface. Pour une
position fiable, commandez-le par ESPSomfy-RTS.

Beaucoup de télécommandes fonctionnent alimentées par la broche 3,3 V de l'appareil. Chaque
broche se relie à un côté de la touche qu'elle remplace ; le câblage exact dépend de la
télécommande, cherchez-le pour votre modèle avant d'ouvrir la vôtre.

## Les broches refusées { #pins }

L'enregistrement est refusé si une broche :

* ne peut pas servir en sortie : sur un ESP32, les GPIO 6 à 11, reliées à la mémoire flash, et les
  GPIO 34 à 39, en entrée seulement ; les GPIO 16 et 17 sur une carte avec PSRAM ;
* est déjà prise par la radio, quand elle est activée, ou par la carte Ethernet, en mode
  Ethernet ;
* est déjà prise par un autre équipement ;
* sert deux fois au même équipement : **Monter**, **Descendre** et **My** doivent être
  distinctes.

## Pages liées { #related }

* [Modifier un équipement](../home/devices/edit.md#communication)
* [Créer un équipement](../home/devices/create.md)
* [Composants](../../hardware/components.md)
