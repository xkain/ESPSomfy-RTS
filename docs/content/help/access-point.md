# Le point d'accès de secours

Quand l'appareil ne parvient pas à rejoindre votre réseau, il ouvre **son propre réseau Wi-Fi** :
le **point d'accès de secours**. Vous vous y connectez avec un téléphone ou un ordinateur, vous
ouvrez `http://192.168.4.1`, et vous pouvez alors configurer l'appareil, même s'il n'a aucun
réseau.

Ce réseau est **local à l'appareil** : il n'a pas d'accès Internet, et il disparaît dès que
l'appareil a rejoint votre réseau.

## Quand s'ouvre-t-il ? { #when }

Dès que la connexion principale échoue ou n'existe pas encore :

- **le tout premier démarrage**, ou après une installation complète qui a effacé la mémoire ;
- un **mot de passe Wi-Fi** incorrect, ou une **box en panne** ;
- un **câble Ethernet débranché**, sans secours Wi-Fi configuré.

## Comment s'y connecter { #connect }

1. Dans la liste des réseaux Wi-Fi de votre téléphone ou de votre ordinateur, choisissez le réseau
   qui **porte le nom de votre appareil** : c'est son **nom d'hôte**, le même que celui
   qu'il affiche sur votre réseau une fois connecté. Si vous changez le nom d'hôte, le nom du
   point d'accès change avec lui.
   
   ![point d'accès 1](help/img/point-acces-1){ .on-glb }
   
2. Ouvrez **`http://192.168.4.1`** dans un navigateur.

=== "v3.x"

    Le nom d'hôte se choisit dans l'[assistant de connexion](../v3/controller/network/connection-wizard.md),
    au premier démarrage. Tant qu'il n'a pas été changé, le réseau s'appelle **ESPSomfyRTS**.

    Le point d'accès peut être **protégé par un mot de passe** : voir
    [Mot de passe du point d'accès](../v3/controller/network/index.md#access-point). Sans réglage de
    votre part, il reste **ouvert**.

=== "v2.x"

    Le nom d'hôte se règle dans la page [Options](../v2/configuration/options.md). Tant qu'il n'a
    pas été changé, le réseau s'appelle **ESPSomfyRTS**.

    Le point d'accès de la v2 est toujours **ouvert** : il n'est pas possible de le protéger par
    un mot de passe.

## Comment savoir qu'on est sur le point d'accès { #how-to-tell }

=== "v3.x"

    **Sur un ordinateur**, le pied de la barre latérale affiche **Point d'accès** à la place de
    **Wi-Fi**, avec l'icône d'une antenne. La page **Réseau** l'indique aussi : « Point d'accès de
    l'appareil », suivi du nom de l'appareil.

    **Sur un téléphone**, un bandeau s'affiche sous l'en-tête :

    - au tout premier démarrage, il indique « Vous êtes connecté au réseau de l'appareil.
      Choisissez votre Wi-Fi dans Menu › Réseau. » ;
    - quand l'appareil ne parvient plus à rejoindre votre réseau enregistré, il indique « Point
      d'accès de secours : « MaMaison » ne répond pas ». Touchez-le pour ouvrir la page **Réseau**.

    Au premier démarrage, l'[assistant de connexion](../v3/controller/network/connection-wizard.md)
    s'ouvre de lui-même.

=== "v2.x"

    L'interface **ne signale pas** qu'elle tourne sur le point d'accès. Vous le reconnaissez à
    l'adresse `192.168.4.1` et au réseau Wi-Fi auquel vous êtes connecté.

## La langue de l'interface { #language }

=== "v3.x"

    L'interface du point d'accès est dans la **langue choisie à l'installation** avec
    l'[installateur web](../tools/web-installer.md#version-step). Sans choix, elle est **en
    anglais** ; un [boîtier officiel](../boitiers/index.md) démarre **en français**.

    Ajouter une autre langue demande Internet : c'est le navigateur qui télécharge les paquets de
    langue, et il n'a pas d'accès Internet tant qu'il est connecté au point d'accès. Ajoutez-la
    une fois l'appareil connecté à votre réseau, ou
    [importez un fichier de langue](../v3/controller/preferences/languages.md#import) que
    vous avez téléchargé vous-même.

=== "v2.x"

    Les langues sont **embarquées dans l'appareil**. L'interface est en anglais par défaut, mais
    vous pouvez **changer de langue directement depuis le point d'accès**.

## En sortir { #leave }

Il suffit de **rejoindre votre réseau** :

- en v3, avec l'[assistant de connexion](../v3/controller/network/connection-wizard.md) ;
- en v2, depuis l'onglet **Réseau**, page [Connexion](../v2/configuration/connection.md).

L'appareil prend alors une adresse de votre box : `http://192.168.4.1` n'est plus accessible, il
faut retrouver sa nouvelle adresse (dans l'interface de votre box, par exemple).

## À ne pas confondre avec le firmware de secours { #not-rescue }

En v3, un autre réseau Wi-Fi existe pour **réparer** un appareil : celui du
[firmware de secours](../v3/controller/system/rescue-firmware.md). Il s'ouvre après trois coupures d'alimentation rapides,
porte le nom **`ESPSomfy-RESCUE`** et ne demande jamais de mot de passe. Il est volontairement
nommé autrement, pour qu'on ne le confonde pas avec le point d'accès de secours habituel, qui porte
le nom de votre appareil.
