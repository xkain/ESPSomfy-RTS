# Piloter mes équipements hors de chez moi&nbsp;?

ESPSomfy-RTS est fait pour votre réseau local. Pour piloter vos équipements depuis l'extérieur,
passez par Home Assistant ou par le VPN de votre box&nbsp;: **n'ouvrez jamais l'appareil
directement sur Internet.**

---

## Ce qu'il ne faut pas faire { #avoid }

Une **redirection de port** sur la box vers l'appareil le rendrait joignable par n'importe qui.
Or il n'est pas conçu pour ça&nbsp;:

- l'interface et l'API circulent **en clair** (HTTP, sans chiffrement)&nbsp;: le code ou le mot
  de passe traverse Internet lisible par qui se trouve sur le chemin&nbsp;;
- un **code PIN de 4 chiffres** ne résiste pas longtemps à des essais automatisés venus de
  nombreuses adresses&nbsp;;
- avec la portée *Configuration seulement*, le pilotage des équipements ne demande **aucun
  code**.

!!! danger "Pas de redirection de port vers l'appareil"
    Ni sur le port 80, ni sur les ports 8080 et 8081. Si vous en avez créé une pour essayer,
    supprimez-la dans l'interface de votre box.

## Vous avez Home Assistant { #home-assistant }

C'est la voie la plus simple&nbsp;: l'appareil reste sur votre réseau local, et c'est Home
Assistant qui est joignable depuis l'extérieur, avec son propre accès sécurisé (application
mobile, Home Assistant Cloud ou votre propre configuration). Avec
l'[intégration dédiée](../home-assistant/index.md), vos équipements y sont pilotables comme
chez vous.

Rien à régler sur l'appareil.

## Votre box a un serveur VPN { #router-vpn }

Un VPN relie votre téléphone à votre réseau local par un tunnel chiffré&nbsp;: une fois
connecté, vous ouvrez l'interface de l'appareil avec la même adresse qu'à la maison. Rien
n'est exposé sur Internet, et rien n'est à régler sur l'appareil.

| Box | Serveur VPN intégré |
|---|---|
| **Freebox** Pop, Delta, Ultra, Révolution, Mini 4K | oui, **WireGuard** (et OpenVPN), depuis Freebox OS 4.5 |
| **FRITZ!Box** (AVM) | oui, **WireGuard**, depuis FRITZ!OS 7.50 sur la plupart des modèles récents |
| **Swisscom** Internet-Box 3, 4 et 5 Pro | oui, **WireGuard** (et IKEv2, L2TP) |
| **Telekom** Speedport Smart 4 | annoncé avec WireGuard |
| **Livebox** (Orange, Sosh) | non (seules les Livebox Pro le proposent) |
| **Bbox** (Bouygues Telecom) | non |
| **Box SFR** (Box 8, 8X, THD) | non |
| **Vodafone Station** | non |

*État relevé en décembre 2026 d'après la documentation des fabricants et des opérateurs&nbsp;:
vérifiez dans l'interface de votre box, les fonctions évoluent avec ses mises à jour.*

**En pratique**, avec WireGuard&nbsp;:

1. Dans l'interface de la box, activez le **serveur VPN WireGuard** et créez un accès pour votre
   téléphone.
2. Installez l'application **WireGuard** sur le téléphone et importez l'accès, le plus souvent
   en scannant le QR code affiché par la box.
3. Hors de chez vous, activez le tunnel dans l'application, puis ouvrez l'adresse habituelle de
   l'appareil.

!!! warning "Deux conditions côté box"
    - **Une adresse IPv4 publique.** Si votre opérateur partage votre adresse entre plusieurs
      abonnés (CGNAT, fréquent avec les box 4G/5G), le serveur VPN de la box est injoignable
      depuis l'extérieur. Certains opérateurs fournissent une adresse complète sur demande,
      depuis l'espace abonné.
    - **L'accès au réseau local** doit être autorisé pour cet accès VPN, et non limité à
      Internet seul.

## Aucun des deux { #neither }

Sans Home Assistant ni box équipée d'un serveur VPN, il n'existe pas de solution sûre sans
matériel supplémentaire. Un routeur placé derrière la box peut porter le VPN à sa place (FRITZ!Box,
ASUS et GL.iNet en proposent, par exemple), mais c'est un achat et un réglage de plus.

Dans tous les cas, gardez la [protection de l'appareil](../v3/controller/security.md) active, de
préférence avec un **mot de passe**&nbsp;: elle protège aussi votre réseau local.
