<p align="center">
  <img src="images/banner.png" alt="ESPSomfy-RTS — Firmware pour ESP32 + CC1101, 433 MHz" width="100%">
</p>

<p align="center">
  <a href="https://github.com/xkain/ESPSomfy-RTS/releases"><img src="https://img.shields.io/github/release/xkain/ESPSomfy-RTS.svg?style=for-the-badge" alt="GitHub Release"></a>
  <a href="https://github.com/xkain/ESPSomfy-RTS/commits/main"><img src="https://img.shields.io/github/last-commit/xkain/ESPSomfy-RTS?style=for-the-badge" alt="GitHub Activity"></a>
  <a href="https://platformio.org"><img src="https://img.shields.io/badge/PlatformIO-Compatible-orange?style=for-the-badge&logo=platformio&logoColor=white" alt="PlatformIO"></a>
  <a href="LICENSE"><img src="https://img.shields.io/github/license/xkain/ESPSomfy-RTS.svg?style=for-the-badge" alt="Licence"></a>
  <a href="https://github.com/xkain"><img src="https://img.shields.io/badge/maintainer-xkain-blue.svg?style=for-the-badge" alt="Maintenance du projet"></a>
  <a href="https://github.com/xkain/ESPSomfy-RTS/stargazers"><img src="https://img.shields.io/github/stars/xkain/ESPSomfy-RTS?style=for-the-badge&logo=github&color=blue" alt="Étoiles GitHub"></a>
  <a href="https://ko-fi.com/xkain"><img src="https://img.shields.io/badge/Ko--fi-Soutenir-FF5E5B?style=for-the-badge&logo=kofi&logoColor=white" alt="Soutenir le projet sur Ko-fi"></a>
</p>

<p align="center">
  <a href="https://xkain.github.io/ESPSomfy-RTS/guide/"><b>Documentation 🇫🇷</b></a> ·
  <a href="https://xkain.github.io/ESPSomfy-RTS/installer/"><b>Installation facile</b></a> ·
  <a href="README.md"><b>🇬🇧 English version</b></a>
</p>

**Vos équipements Somfy RTS deviennent connectés, sans changer de moteur.** ESPSomfy-RTS est un firmware pour ESP32 qui, avec un module radio CC1101, se comporte comme une télécommande de plus : il pilote vos volets roulants, stores, stores bannes, rideaux et portes de garage depuis son application web, depuis Home Assistant ou par MQTT. Comme le moteur ne répond pas, il calcule la position d'après le temps de course, et il écoute vos télécommandes : un appui sur l'une d'elles met aussi à jour la position affichée.

<p align="center">
  <img src="images/showcase-light-fr.webp#gh-light-mode-only" alt="L'interface d'ESPSomfy-RTS sur ordinateur et sur téléphone : tableau de bord, recherche, scènes, assistants, fiche d'équipement, plannings" width="100%">
  <img src="images/showcase-dark-fr.webp#gh-dark-mode-only" alt="L'interface d'ESPSomfy-RTS sur ordinateur et sur téléphone : tableau de bord, recherche, scènes, assistants, fiche d'équipement, plannings" width="100%">
  <br>
  <sub>Douze vues de l'interface, sur ordinateur et sur téléphone. <a href="https://xkain.github.io/ESPSomfy-RTS/">Les parcourir à votre rythme →</a></sub>
</p>

> [!IMPORTANT]
> **Ce qui compte, c'est le protocole, pas la marque.**
>
> ✅ **RTS**, le protocole radio de Somfy (433,42 MHz), et ses variantes **RTW** et **RTV**, généralement utilisés par les moteurs des marques du groupe Somfy (Simu, BFT…) et d'autres fabricants (ASA, Mantion…).
>
> ❌ **io** (io-homecontrol), l'autre protocole de Somfy (868 MHz).
>
> Le **RTS** est une radio à sens unique : la télécommande émet, le moteur obéit sans répondre. L'**io** est bidirectionnel : le moteur répond. C'est une autre technologie, que l'appareil ne sait ni recevoir ni émettre.
>
> Pour savoir lequel vous avez, cherchez le sigle **RTS** ou **io** sur la télécommande, sa notice ou le moteur. Beaucoup de gammes existent dans les deux versions sous un nom presque identique : fiez-vous à ce sigle, pas au nom du modèle. Modèles éprouvés : [télécommandes compatibles](https://xkain.github.io/ESPSomfy-RTS/guide/hardware/compatible-remotes/).
>
> **Un moteur io n'est pas perdu pour autant** : une télécommande io démontée, reliée aux broches de l'ESP32, peut se piloter avec le protocole [IO_Remote](https://xkain.github.io/ESPSomfy-RTS/guide/v3/hardware/gpio-motor-control/#io-remote). ESPSomfy-RTS ne pourra être tenu pour responsable d'une erreur de soudure qui endommagerait votre télécommande.

## Fonctionnalités

- **Pilotez vos équipements Somfy RTS** depuis votre téléphone ou votre ordinateur : volets roulants, stores, stores bannes, rideaux, portes de garage et portails.
- **Tout reste chez vous** : ni compte ni cloud. L'appareil pilote vos équipements sans Internet ; seule l'heure des plannings vient d'un serveur de temps, qui peut être celui de votre réseau.
- **Des moteurs sans radio aussi**, pilotés par des relais sur les broches de l'ESP32.
- **Gardez vos télécommandes.** Jusqu'à 15 par équipement : l'appareil les entend, et les positions affichées restent justes.
- **Une télécommande en trop devient un bouton** : ses appuis sont transmis à votre domotique pour lancer une scène ou une automatisation.
- **Capteurs Somfy de soleil et de vent** : l'appareil les entend comme une télécommande.
- **Un répéteur pour les moteurs éloignés** : l'appareil réémet les ordres de vos télécommandes vers les moteurs qui les captent mal.
- **La position favorite « My »** est prise en charge, et simulée par l'appareil si le moteur n'en a pas : il retient la position et y conduit l'équipement.
- **Rangez par pièces et par groupes** : jusqu'à 30 équipements, 30 pièces et 14 groupes, avec pour chacun une télécommande virtuelle à l'image de la vôtre ([ajoutez la vôtre au catalogue](https://xkain.github.io/ESPSomfy-RTS/guide/v3/contribute/draw-a-virtual-remote/#propose)).
- **Des scènes** : un seul appui met plusieurs équipements chacun à sa position, à la main, par un planning ou depuis votre domotique ([ce que fait une scène](https://xkain.github.io/ESPSomfy-RTS/guide/v3/home/scenes/)).
- **Une interface à votre goût** : disposition du tableau de bord (cartes détaillées ou compactes, en une colonne ou côte à côte), thème clair ou sombre, couleur d'accent, effet à l'appui sur les boutons et vibration au toucher sur les téléphones qui la permettent.
- **Des cartes qui suivent le soleil** : le ciel derrière les fenêtres passe du bleu du jour aux teintes orangées du lever et du coucher du soleil, puis à la nuit. Activé par défaut, il suffit d'indiquer la position géographique de l'appareil.
- **Tout se retrouve par la recherche** : un réglage, un équipement, une pièce ou un planning, depuis la barre latérale ([la recherche](https://xkain.github.io/ESPSomfy-RTS/guide/v3/search/)).
- **Un code pour chaque réglage** : chaque tuile de l'interface a le sien, le même dans toutes les langues. Tapez `9.8` dans la recherche et la tuile **Fréquence et puissance** s'ouvre : pratique pour retrouver une option, ou pour indiquer à quelqu'un où elle se trouve ([les codes de tuiles](https://xkain.github.io/ESPSomfy-RTS/guide/v3/search/#codes)).
- **Programmez des horaires**, à heure fixe ou au lever et au coucher du soleil, sans serveur domotique.
- **Laissez-vous guider.** Des assistants vous accompagnent pour configurer le réseau, l'écoute de vos télécommandes, puis la création de chaque équipement et groupe.
- **La documentation à portée de clic** : chaque page de l'interface a un bouton d'aide qui ouvre directement la page qui lui est consacrée dans la documentation.
- **Branchez-le comme vous voulez** : Wi-Fi, Ethernet ou PoE, sur la plupart des cartes ESP32.
- **Une LED témoin**, si vous l'activez, clignote à chaque commande envoyée et à chaque signal radio reçu, sur la LED intégrée de votre ESP32 ou une LED ajoutée, en couleur si elle est RGB ([réglages](https://xkain.github.io/ESPSomfy-RTS/guide/v3/controller/system/status-led/)).
- **Mises à jour en ligne** en un clic, sur toutes les cartes prises en charge : ESP32, ESP32-S3, ESP32-C3, ESP32-C6 et ESP32-C5.
- **Protégez-le** par un code PIN ou un mot de passe.
- **Sauvegarde et secours.** Sauvegardez votre configuration et restaurez-la en choisissant ce qui revient. En cas de pépin, un [firmware de secours](https://xkain.github.io/ESPSomfy-RTS/guide/v3/controller/system/rescue-firmware/) permet de réinstaller le firmware ou de réinitialiser seulement ce qui bloque.
- **Dans votre langue** : 14 langues, téléchargées depuis l'interface, et [de quoi en ajouter](https://xkain.github.io/ESPSomfy-RTS/guide/v3/contribute/language-pack/).
- **Reliez-le à votre domotique** : Home Assistant (voir tous les détails plus bas), MQTT ou API REST.

## Fonctionnalités détaillées

> [!TIP]
> **Radio, équipements, plannings, réseau, sécurité, intégrations et maintenance : tout le détail technique est ici.**
>
> <details>
> <summary><b>👉 Afficher les caractéristiques techniques</b></summary>
>
> #### Radio
> - **Protocoles Somfy RTS, RTW et RTV**, trames de 56 et de 80 bits, et code tournant de chaque équipement conservé à travers redémarrages et mises à jour.
> - **Émission et réception se règlent séparément.** Un moteur garde sa fréquence des années, une télécommande dérive : chaque sens a donc son propre réglage.
>   - Émission : le standard Somfy, 433,42 MHz (RTS) ou 433,92 MHz (RTV), ajustable de 433,000 à 434,399 MHz, et une puissance d'émission sur les 11 paliers du CC1101, de −30 à +12 dBm.
>   - Réception : une fréquence d'écoute et une largeur de bande (58 à 812 kHz) qui lui sont propres.
> - **Un assistant de réception écoute vos télécommandes, l'une après l'autre.** Il dit lesquelles sont décodées, mesure la fréquence des autres, puis propose une fréquence d'écoute et une largeur de bande qui les couvrent toutes, jamais plus étroite que celle d'usine. Une mesure isolée vous est montrée au lieu d'élargir la bande en silence.
> - **Balayage en direct** de 433 à 434 MHz par pas de 10 kHz, tracé en graphique. La fréquence retenue est le milieu de la fenêtre de détection, bien plus stable d'une mesure à l'autre que le sommet du pic.
> - **Journal radio** : trames reçues avec la force du signal, trames invalides reconnues, et liste des émetteurs entendus.
> - **File d'émission.** Les ordres venus du web, de MQTT, de Home Assistant et des plannings partent un par un, avec un délai réglable entre deux équipements (de 0 à 1 s). Un groupe part en une seule trame. Un Arrêter passe toujours en premier et annule les ordres en attente pour le même équipement. La file retient 32 ordres ; les refus sont comptés.
> - **Répétitions de trame** de 1 à 40, au moins une en 80 bits comme le fait la télécommande d'origine, et un silence entre deux salves.
> - **Jusqu'à 15 télécommandes liées par équipement**, chacune nommée, ainsi que les capteurs Somfy de soleil et de vent.
> - **Un répéteur** qui réémet jusqu'à 7 télécommandes pour les moteurs qui les captent mal.
> - **Jusqu'à 14 télécommandes écoutées** : les appuis de télécommandes Somfy non appairées transmis à votre domotique comme déclencheurs.
> - **Adresses radio uniques** : un doublon est refusé, et renuméroté après un chargement ou une restauration.
> - **Des moteurs sans radio**, pilotés par des relais sur les broches de l'ESP32.
>
> #### Équipements et habitation
> - **17 types d'équipement** : volets, stores enrouleurs, stores vénitiens, stores bannes, rideaux (gauche, centre, droite), portes de garage et portails à un ou trois boutons, et interrupteurs sur contact sec à un ou deux boutons.
> - **Orientation des lames** selon quatre modes (moteur d'inclinaison, intégré, inclinaison seule, inclinaison Euro), temps d'orientation distincts à la montée et à la descente, orientation avant ou après la course, et une orientation favorite.
> - **Position calculée à partir des temps de course**, suivie quand on appuie sur une télécommande physique, avec une position favorite « My ». La vitesse variable entre les butées est prise en compte, avec une zone morte près de la butée basse.
> - **Contacts secs en interrupteurs** : Marche/Arrêt, mode impulsion, mode de sortie et vocabulaire d'état propres à chaque équipement.
> - **30 équipements, 30 pièces, 14 groupes, 14 scènes, 30 plannings.**
> - **Scènes** : pour chaque équipement, une position, une inclinaison ou sa position « My ». Les commandes partent l'une après l'autre ; un Arrêter sur un équipement le retire de la scène en cours, les autres continuent.
> - **Ouvrir / Arrêter / Fermer toute la maison ou une pièce**, exécuté par l'appareil en une seule requête.
> - **Une télécommande virtuelle par équipement et par groupe**, dont la coque se choisit dans un catalogue téléchargeable ; [proposer une coque](https://xkain.github.io/ESPSomfy-RTS/guide/v3/contribute/draw-a-virtual-remote/#propose).
> - La fiche de chaque équipement affiche **la dernière commande envoyée et la dernière télécommande entendue**.
>
> #### Plannings
> - **Exécutés par l'appareil, sur sa propre horloge** : aucun serveur domotique nécessaire.
> - À heure fixe, ou au **lever et au coucher du soleil** avec un décalage, calculés à partir de la latitude et de la longitude de l'appareil.
> - Plusieurs horaires par planning, jours au choix, cible de position ou d'orientation pour un équipement ou un groupe, ou une scène à lancer.
> - Heure réseau avec fuseau horaire, fuseaux à la demi-heure compris.
>
> #### Réseau
> - **Wi-Fi ou Ethernet filaire**, DHCP ou adresse fixe, alimentation par le câble (PoE) si la carte le permet.
> - **Ethernet avec repli sur le Wi-Fi** quand le câble est débranché, et un **point d'accès de secours** quand aucun réseau ne répond.
> - Le Wi-Fi se réassocie seul quand la passerelle cesse de répondre.
> - Cartes Ethernet et PoE : WT32-ETH01, Olimex ESP32-POE et ESP32-EVB, LilyGO T-Internet POE, Everything Smart EST-PoE-32 et Silicognition wESP32.
> - Joignable par son **nom `.local`** (mDNS) et découvert par SSDP.
> - **Assistant de premier démarrage** : Wi-Fi, Ethernet ou les deux, adresse et nom de l'appareil.
> - **Des préréglages de carte** assignent les broches de la radio, de l'Ethernet et de la LED de statut. Une broche choisie à la main est vérifiée selon son rôle, avec la raison d'un refus.
>
> #### Sécurité
> - **Aucune protection, un code PIN à 4 chiffres, ou un identifiant et un mot de passe**, pour toute l'interface ou pour les réglages seulement : commandes et tableaux de bord continuent de fonctionner.
> - **Blocage par adresse** : trois essais faux bloquent cette adresse 15 s, puis le double, jusqu'à 15 min. Personne ne peut vous enfermer dehors de votre propre appareil.
> - **Les secrets ne quittent jamais l'appareil** : mot de passe Wi-Fi, mot de passe MQTT et PIN ne sont jamais envoyés au navigateur.
> - Le **point d'accès de secours**, ouvert par défaut, peut recevoir un mot de passe.
> - Les requêtes émises par la page d'un autre site sont refusées, les envois de fichiers sont authentifiés avant toute écriture, et une valeur trop longue est refusée plutôt que tronquée.
>
> #### Intégrations
> - **[ESPSomfy-RTS Enhanced](https://github.com/xkain/ESPSomfy-RTS-enhanced)** pour Home Assistant, qui sait aussi se connecter à un appareil protégé.
> - **MQTT avec découverte Home Assistant** : position pendant le mouvement, force du signal des télécommandes, durée de fonctionnement, plannings, scènes, groupes réglables en pourcentage et commande de toute la maison.
> - **API REST**, et un **canal WebSocket en temps réel** pour 10 clients au plus.
>
> #### Firmware et maintenance
> - **Interface compilée dans le firmware**, minifiée et compressée, servie par un serveur web asynchrone : interface et firmware ne se désaccordent jamais.
> - **Un firmware de secours, séparé du principal**, installe chaque mise à jour et réinitialise les réglages élément par élément, même quand le firmware principal ne démarre plus. Il s'ouvre après trois coupures d'alimentation d'affilée, et quand un nouveau firmware plante avant 60 s.
> - **Mises à jour vérifiées** : SHA-256, en-tête et organisation des partitions contrôlés avant l'écriture ; le navigateur télécharge l'image et l'envoie à l'appareil, qui n'embarque aucun client TLS.
> - **Canaux Production et Développeur** ; chaque version reste installable, un retour en arrière demande confirmation.
> - **Sauvegarde et restauration sélective** : le contenu du fichier est affiché élément par élément, et vous cochez ce qui revient.
> - **14 langues** : celle choisie au flash est intégrée, jusqu'à trois autres s'installent en packs, téléchargés ou importés depuis un fichier.
> - **Dépannage dans le navigateur** : sortie série, dernier plantage et cause du dernier redémarrage.
> - **ESP32, ESP32-S3 et ESP32-C3** sur le cœur Arduino 2.0.17 ; **ESP32-C6 et ESP32-C5** sur le cœur Arduino 3 (3.3.12, ESP-IDF 5.5).
> - **LED témoin** simple ou RGB adressable, sur la LED de la carte ou une LED ajoutée : un flash à chaque commande ou trame reçue, couleur au choix en RGB.
> - **Interface réglable** : thème clair ou sombre, couleur d'accent, tableau de bord et en-tête, effet à l'appui et vibration au toucher ; chaque page a sa propre adresse.
> - **Barre latérale** automatique, dépliée ou repliée, avec une recherche (`/` ou Ctrl+K).
> - **Codes de tuiles** fixes pour toute la v3 : à taper dans la recherche, ou à ouvrir par un lien direct (`http://<adresse>/#ref/9.8`). Leur affichage sur les titres s'active dans les préférences.
>
> </details>

## Fiable au quotidien

**Les ordres ne se marchent pas dessus.** Home Assistant, un planning ou la commande de toute la maison peuvent viser dix équipements à la fois : l'appareil les envoie un par un, avec un délai réglable entre deux équipements, et un Arrêter passe toujours en premier. La page répond aussitôt, et la position affichée suit le mouvement réel de chaque équipement.

**Les mises à jour passent par un firmware de secours.** Il reçoit le nouveau firmware, vérifie qu'il est intact et fait pour votre carte avant d'écrire quoi que ce soit, puis redémarre dessus. Si celui-ci plante avant 60 secondes, l'appareil revient au firmware de secours au lieu de rester hors service.

**La protection ne se retourne pas contre vous.** Trois codes faux bloquent l'adresse qui les a tapés, pas les autres. Un PIN oublié ou un réseau perdu se règle par trois coupures d'alimentation, sans reflasher.

## Home Assistant

L'appareil fonctionne très bien seul. Ajoutez [Home Assistant](https://www.home-assistant.io/) et l'intégration [ESPSomfy-RTS Enhanced](https://github.com/xkain/ESPSomfy-RTS-enhanced), et il devient une pièce de toute votre maison. L'intégration s'installe depuis la Marketplace (Home Assistant 2026.11 et suivants) ou par HACS, trouve l'appareil toute seule sur votre réseau et s'y connecte même s'il est protégé par un PIN.

**Ce que vous pourrez faire :**

- **Piloter vos équipements de n'importe où.** Si votre Home Assistant est accessible depuis l'extérieur, vos équipements et vos groupes le sont aussi, depuis l'application Home Assistant, sans ouvrir l'appareil lui-même sur Internet.
- **Laisser la maison réagir.** Baisser les stores de la façade sud au-delà de 26 °C, les remonter quand la station météo annonce des rafales, tout ouvrir quand un détecteur de fumée se déclenche, fermer les volets quand le dernier téléphone quitte la maison.
- **Faire de votre station météo un capteur Somfy.** Home Assistant peut annoncer le soleil et le vent à vos moteurs, comme le ferait un capteur Somfy.
- **Commander vos équipements à la voix**, depuis l'assistant de Home Assistant ou celui que vous y avez relié.
- **Transformer une télécommande en trop en bouton** : chacun de ses appuis peut lancer une scène ou une automatisation.
- **Tout gérer depuis un panneau dans Home Assistant** : équipements, groupes, plannings, sauvegardes et mise à jour du firmware, sans ouvrir l'interface de l'appareil.
- **Des sauvegardes automatiques** les jours et à l'heure de votre choix ; les cinq dernières sont gardées et téléchargeables.
- **Tous vos équipements, sans rien saisir** : ils apparaissent tout seuls, avec leur position, leur inclinaison et la commande de toute la maison, suivis en temps réel même quand vous utilisez une télécommande physique.

Sur un autre réseau (VLAN), ajoutez l'appareil par son adresse IP.

## Démarrer en 6 étapes

1. **[Réunir le matériel](https://xkain.github.io/ESPSomfy-RTS/guide/hardware/components/)** : une carte ESP32, un module radio CC1101 et 8 câbles Dupont. Aucune soudure.
2. **[Installer le firmware](https://xkain.github.io/ESPSomfy-RTS/installer/)** : branchez la carte en USB et ouvrez l'installateur web dans Chrome ou Edge. Il écrit le firmware dans la langue de votre choix ; rien à installer sur l'ordinateur.
   *Vous préférez compiler vous-même ? Voir [Compiler le firmware](https://xkain.github.io/ESPSomfy-RTS/guide/v3/contribute/build/).*
3. **[Se connecter](https://xkain.github.io/ESPSomfy-RTS/guide/v3/getting-started/#connect)** : rejoignez le Wi-Fi ouvert **ESPSomfyRTS** et ouvrez `http://192.168.4.1`. L'assistant de connexion relie l'appareil à votre box, en Wi-Fi ou en Ethernet.
4. **[Régler vos préférences](https://xkain.github.io/ESPSomfy-RTS/guide/v3/getting-started/#preferences)** : fuseau horaire et position pour les plannings au soleil, thème et couleur à votre goût.
5. **[Régler la radio](https://xkain.github.io/ESPSomfy-RTS/guide/v3/getting-started/#radio)** : choisissez votre module radio et activez-le, pour que l'appareil parle à vos moteurs et entende vos télécommandes.
6. **[Ajouter un équipement](https://xkain.github.io/ESPSomfy-RTS/guide/v3/getting-started/#first-device)** : une télécommande en main, l'assistant appaire l'appareil comme une télécommande de plus, puis mesure les temps de course.

Comptez environ 10 minutes du premier allumage au premier équipement qui obéit.

### Vous utilisez déjà ESPSomfy-RTS ?

Que votre appareil tourne sous le firmware d'origine de rstrouse ou sous mon fork, passer à la **v3.0.0** demande une installation par USB : l'organisation de la mémoire a changé et une nouvelle logique OTA a été mise en place, une mise à jour en ligne ne suffit donc pas pour le passage en v3.0.0.

1. **Sauvegardez** depuis votre interface actuelle, et notez vos mots de passe Wi-Fi et MQTT : la sauvegarde ne les contient pas.
2. **Installez la v3.0.0** par USB avec l'[installateur web](https://xkain.github.io/ESPSomfy-RTS/installer/).
3. **Restaurez la sauvegarde** : équipements, groupes, télécommandes et codes tournants reviennent, sans rien réappairer.

Les versions suivantes s'installent ensuite en ligne. Une sauvegarde faite avant la v2.5.0 ne restaure pas les broches de la radio : vérifiez-les après coup. Le [guide de migration](https://xkain.github.io/ESPSomfy-RTS/guide/v3/migration/) donne le détail.

## Quand plus rien ne répond

| Situation | Ce qu'il faut faire |
| --- | --- |
| L'appareil n'est sur aucun réseau : premier démarrage, Wi-Fi changé | Il ouvre son propre Wi-Fi, au nom de l'appareil (**ESPSomfyRTS** par défaut), sans mot de passe sauf si vous en avez choisi un. Rejoignez-le et ouvrez `http://192.168.4.1`. |
| PIN oublié, interface injoignable, firmware qui ne démarre plus | **Coupez et rétablissez l'alimentation trois fois**, chaque fois dans les 5 secondes qui suivent l'allumage. L'appareil démarre sur son firmware de secours et ouvre le Wi-Fi **ESPSomfy-RESCUE**, sans mot de passe : rejoignez-le et ouvrez `http://192.168.4.1`. Installez un firmware ou cochez ce qu'il faut réinitialiser ; rien n'est effacé sans confirmation. |

<p align="center">
  <img src="images/rescue-light-fr.webp#gh-light-mode-only" alt="Les trois écrans du firmware de secours sur téléphone : l'accueil au centre, qui mène à l'installation d'un firmware à gauche et à la réinitialisation à droite, Réseau et Sécurité cochés" width="100%">
  <img src="images/rescue-dark-fr.webp#gh-dark-mode-only" alt="Les trois écrans du firmware de secours sur téléphone : l'accueil au centre, qui mène à l'installation d'un firmware à gauche et à la réinitialisation à droite, Réseau et Sécurité cochés" width="100%">
  <br>
  <sub>Le firmware de secours : réinstaller un firmware, ou ne réinitialiser que ce qui bloque.</sub>
</p>

Sans activité pendant 10 minutes, l'appareil revient seul sur son firmware principal. Détails : [firmware de secours](https://xkain.github.io/ESPSomfy-RTS/guide/v3/controller/system/rescue-firmware/).

## Matériel

ESP32 classique, ESP32-S3, ESP32-C3, ESP32-C6 et ESP32-C5 sont pris en charge. La radio est un module CC1101 433 MHz. Les schémas de câblage de chaque carte sont sur la [page des composants](https://xkain.github.io/ESPSomfy-RTS/guide/hardware/components/).

La note de chaque carte combine quatre caractéristiques : le nombre de cœurs et la mémoire vive interne, qui font la stabilité de la connexion réseau ; l'USB natif, qui évite d'installer un pilote ; la PSRAM, qui accueille le Wi-Fi et les gros blocs de mémoire et libère ainsi la mémoire interne. Le détail est dans [l'installateur web](https://xkain.github.io/ESPSomfy-RTS/installer/), sous « Comprendre la note ».

| Carte | Note | Caractéristiques |
| --- | --- | --- |
| **ESP32-S3** | <img src="images/etoiles-5-clair.svg#gh-light-mode-only" alt="5/5" height="16"><img src="images/etoiles-5-sombre.svg#gh-dark-mode-only" alt="5/5" height="16"> Recommandé | Double cœur · 512 Ko RAM · USB natif |
| **ESP32 + PSRAM** | <img src="images/etoiles-5-clair.svg#gh-light-mode-only" alt="5/5" height="16"><img src="images/etoiles-5-sombre.svg#gh-dark-mode-only" alt="5/5" height="16"> Recommandé | Double cœur · 520 Ko RAM · PSRAM |
| **ESP32** | <img src="images/etoiles-4-clair.svg#gh-light-mode-only" alt="4/5" height="16"><img src="images/etoiles-4-sombre.svg#gh-dark-mode-only" alt="4/5" height="16"> Fonctionnel | Double cœur · 520 Ko RAM |
| **ESP32-C6** | <img src="images/etoiles-3-clair.svg#gh-light-mode-only" alt="3/5" height="16"><img src="images/etoiles-3-sombre.svg#gh-dark-mode-only" alt="3/5" height="16"> Fonctionnel | Cœur unique · 512 Ko RAM · USB natif |
| **ESP32-C3** | <img src="images/etoiles-1-clair.svg#gh-light-mode-only" alt="1/5" height="16"><img src="images/etoiles-1-sombre.svg#gh-dark-mode-only" alt="1/5" height="16"> Limité | Cœur unique · 400 Ko RAM |
| **ESP32-C5** | <img src="images/etoiles-1-clair.svg#gh-light-mode-only" alt="1/5" height="16"><img src="images/etoiles-1-sombre.svg#gh-dark-mode-only" alt="1/5" height="16"> Limité | Cœur unique · 384 Ko RAM · USB natif |

- **Recommandé** (5/5) : double cœur et mémoire vive complète, plus un atout (USB natif ou PSRAM). La pile réseau tourne sur son propre cœur, avec une bonne marge.
- **Fonctionnel** (3-4/5) : un compromis. Double cœur sans atout, ou cœur unique compensé par une mémoire vive généreuse et un USB natif. Marge correcte, sans être optimale.
- **Limité** (1-2/5) : cœur unique peu compensé. La pile réseau partage le cœur de l'application, avec la marge la plus faible : cartes déconseillées.

## Besoin d'aide ?

- **La documentation** est sur [le site du projet](https://xkain.github.io/ESPSomfy-RTS/guide/), en français et en anglais, avec un moteur de recherche ; le wiki GitHub y renvoie. Le site est construit avec [Zensical](https://zensical.org/).
- **Une question, un réglage qui coince** (appairage, câblage, Home Assistant) : commencez par la [FAQ](https://xkain.github.io/ESPSomfy-RTS/guide/faq/), puis posez votre question dans les [discussions](https://github.com/xkain/ESPSomfy-RTS/discussions).
- **Un bug** : [ouvrez une issue](https://github.com/xkain/ESPSomfy-RTS/issues/new/choose) en choisissant le thème concerné. Indiquez la version du firmware et le modèle exact de la carte, et joignez si possible le [journal du port série](https://xkain.github.io/ESPSomfy-RTS/guide/tools/serial-logs/).
- **Contribuer sans écrire de code** : ajoutez une [langue](https://xkain.github.io/ESPSomfy-RTS/guide/v3/contribute/language-pack/) à l'interface, ou une [télécommande virtuelle](https://xkain.github.io/ESPSomfy-RTS/guide/v3/contribute/draw-a-virtual-remote/) à l'image de la vôtre. Un éditeur de texte, Python 3 et un navigateur suffisent.
- **Contribuer au code** : lisez d'abord les [règles de contribution](CONTRIBUTING_fr.md). Elles disent quoi discuter avant de commencer, comment présenter une pull request et ce qui est vérifié avant de l'accepter.

## Boîtiers prêts à l'emploi

> [!IMPORTANT]
> **Les boîtiers sont actuellement livrés avec la dernière version stable v2.6.x**, et le resteront tant que la v3.0.0 stable n'est pas sortie.
>
> Ce qui est décrit ci-dessous pour la v3.0.0 s'appliquera à partir de sa sortie.

Vous ne voulez ou ne pouvez pas fabriquer le matériel vous-même ? Je propose des boîtiers **assemblés, flashés et testés** avant envoi, vendus exclusivement en France. Avec l'arrivée de la v3.0.0, le firmware reconnaît le boîtier : radio, Ethernet et LED témoin sont câblés et réglés nativement, aucune broche (GPIO) à choisir. Il démarre en français, à l'heure de Paris. L'assistant de premier démarrage s'en trouve allégé : il ne propose que les connexions de votre boîtier, le Wi-Fi seul pour l'édition Wi-Fi, sans choix de carte Ethernet pour l'édition Ethernet. Il suffit de le brancher et de le connecter à votre réseau.

<p align="center">
  <a href="https://xkain.github.io/ESPSomfy-RTS/guide/boitiers/">
    <img src="images/boitiers.webp" alt="Les deux boîtiers ouverts : à gauche l'édition Wi-Fi, carte ESP32 D1 Mini ; à droite l'édition Ethernet &amp; Wi-Fi, carte WT32-ETH01 et sa prise réseau ; module radio CC1101 et antenne sur chacun" width="90%">
  </a>
  <br>
  <sub>À gauche l'édition Wi-Fi, à droite l'édition Ethernet &amp; Wi-Fi.</sub>
</p>

| | **Édition Wi-Fi** | **Édition Ethernet & Wi-Fi** |
| --- | --- | --- |
| **Carte** | ESP32 D1 Mini | WT32-ETH01 |
| **Radio** | E07-M1101D-SMA (CC1101), antenne 3 dBi amovible | E07-M1101D-SMA (CC1101), antenne 3 dBi amovible |
| **Réseau** | Wi-Fi | Ethernet filaire ou Wi-Fi |

<p align="center">
  <a href="https://xkain.github.io/ESPSomfy-RTS/guide/boitiers/"><b>Découvrir les boîtiers</b></a> ·
  <a href="https://www.leboncoin.fr/profile/77a39e2a-ddb5-44c8-828a-954652c46ee7"><b>Les commander</b></a>
</p>

## Soutenir le projet

ESPSomfy-RTS est gratuit, sans publicité ni compte à créer, et je le développe sur mon temps libre. S'il vous rend service au quotidien, vous pouvez [m'offrir un café sur Ko-fi](https://ko-fi.com/xkain) : c'est une belle façon de dire merci et d'encourager la suite. Une ⭐ sur le dépôt aide aussi à le faire connaître.

## Licence et remerciements

ESPSomfy-RTS a été créé par [Robert Strouse (rstrouse)](https://github.com/rstrouse/ESPSomfy-RTS) et versé dans le domaine public. Ce fork, dont la réécriture complète de l'interface web et la refonte du cœur du firmware, est © 2026 xkain et publié sous [AGPL-3.0-or-later](LICENSE), avec des conditions d'attribution au titre de la section 7(b) ([LICENSE.ADDITIONAL-TERMS](LICENSE.ADDITIONAL-TERMS)). La chaîne d'attribution est dans [AUTHORS](AUTHORS) et [NOTICE](NOTICE).

Merci à celles et ceux qui font avancer le projet : [y-streibel-uiris](https://github.com/y-streibel-uiris) · [glich34](https://github.com/glich34) · [dirstel](https://github.com/dirstel) · [Peethiplatsch](https://github.com/Peethiplatsch) · [jcrespoc](https://github.com/jcrespoc) · [sledwina](https://github.com/sledwina) · [olliemaller](https://github.com/olliemaller) · [schnidrig](https://github.com/schnidrig) · [FredM67](https://github.com/FredM67)
