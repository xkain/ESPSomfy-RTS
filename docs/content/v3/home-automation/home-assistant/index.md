# Home Assistant

La page **Home Assistant** de l'interface présente l'intégration **ESPSomfy-RTS Enhanced** et
dit comment l'installer. Elle ne règle rien sur l'appareil : tout se passe ensuite dans Home
Assistant. L'intégration a sa propre documentation, dans l'onglet
[Intégration Home Assistant](../../../home-assistant/index.md).

![Page Home Assistant de l'interface](v3/img/ha-page-appareil){ .on-glb }

## Le bandeau { #banner }

Le bandeau est à gauche sur ordinateur, en haut de la page sur tablette et téléphone. Il nomme
l'intégration, **Intégration ESPSomfy-RTS Enhanced**, et rappelle qu'elle est optionnelle :
*Votre appareil fonctionne parfaitement seul.* Sous 1000 px, ce rappel et le surtitre
*Home Assistant* disparaissent.

Sur tous les écrans, le bouton bleu `Open in Marketplace on MY` ouvre directement l'intégration
dans le Marketplace de votre Home Assistant. Dessous, le prérequis : *Home Assistant 2026.11 ou
plus récent. Sur une version plus ancienne, passez par HACS.* Le lien HACS mène au site de HACS.

Quand vous êtes connecté au point d'accès de l'appareil, la tuile d'installation et le bouton du
Marketplace sont masqués : il faut d'abord relier l'appareil à votre réseau.

## Découverte MQTT { #mqtt-discovery }

Si votre installation passe déjà par un courtier MQTT, Home Assistant peut trouver vos
équipements sans l'intégration, par la **découverte MQTT** : l'appareil publie une fiche par
équipement, et Home Assistant en fait une entité.

En bas de la page, la ligne **Découverte MQTT** affiche *Activé* quand MQTT et la publication de
la découverte sont tous deux à `Oui`, *Désactivé* sinon. Elle ouvre la page MQTT, où la découverte
se règle : voir [Découverte](../mqtt/index.md#decouverte).

Pour aller plus loin : [Installation et connexion](../../../home-assistant/installation.md),
[Présentation de l'intégration](../../../home-assistant/index.md).
