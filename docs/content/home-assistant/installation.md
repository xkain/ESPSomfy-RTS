# Installation et connexion

Cette page explique comment installer **ESPSomfy-RTS Enhanced**, y ajouter un appareil, lui
donner le code PIN ou le mot de passe de l'appareil, et changer ces réglages plus tard.

## 1. Installer l'intégration { #install }

### Depuis le Marketplace (anciennement HACS) { #marketplace }

1. Ouvrez le **Marketplace** (Home Assistant 2026.11 ou plus récent), ou **HACS** sur une version
    antérieure.
2. Recherchez **ESPSomfy-RTS Enhanced**.
3. Cliquez sur `Télécharger`, puis redémarrez Home Assistant.

### À la main { #manual }

Copiez le dossier `custom_components/espsomfy_rts_enhanced/` du dépôt de l'intégration dans le
dossier `custom_components/` de votre configuration Home Assistant, puis redémarrez Home Assistant.

!!! note "Une installation manuelle ne se met pas à jour seule"

    Le Marketplace vous prévient quand une nouvelle version de l'intégration paraît. Une copie
    manuelle, elle, est à refaire à chaque version.

## 2. Ajouter un appareil { #add }

### Découverte automatique { #discovery }

Une fois l'intégration installée, Home Assistant repère de lui-même les appareils ESPSomfy-RTS
du réseau local, qui s'annoncent par mDNS (zeroconf). Ils apparaissent comme **découverts** dans
**Paramètres** › **Appareils et services**.

Cliquez sur `Ajouter` : la fenêtre **ESPSomfy-RTS Découvert** demande *« Voulez-vous ajouter
{model} avec l'identifiant du serveur {server_id} à Home Assistant ? »*, où **{model}** et
**{server_id}** sont remplacés par le modèle et l'identifiant de l'appareil. Validez :
l'appareil est ajouté sous son nom.

![Appareil découvert dans Paramètres › Appareils et services](home-assistant/img/ha-decouverte){ .on-glb }

Si la sécurité de l'appareil est activée, Home Assistant vous demande ensuite son code PIN ou son
mot de passe, voir [PIN ou mot de passe](#security).

!!! tip "Adresse qui change"

    Un appareil déjà configuré qui réapparaît sous une autre adresse IP est mis à jour de
    lui-même : Home Assistant retient la nouvelle adresse et recharge l'intégration.

### Ajout manuel { #manual-add }

Si l'appareil n'est pas découvert, par exemple parce qu'il est sur un autre sous-réseau :

1. **Paramètres** › **Appareils et services** › `Ajouter une intégration`.
2. Recherchez **ESPSomfy-RTS Enhanced**.
3. Remplissez la fenêtre **Configurer ESPSomfy-RTS** (*« Fournir les options de sécurité
    configurées pour votre dispositif »*) :

| Champ | À saisir |
| :--- | :--- |
| **Adresse hôte pour le dispositif ESPSomfy-RTS** | l'adresse IP de l'appareil, ou son nom d'hôte. Obligatoire |
| **Nom d'utilisateur** | seulement si l'appareil est protégé par mot de passe |
| **Mot de passe** | seulement si l'appareil est protégé par mot de passe |
| **Code PIN** | seulement si l'appareil est protégé par un code PIN |

Laissez vides les champs que la sécurité de l'appareil n'utilise pas.

![Fenêtre Configurer ESPSomfy-RTS](home-assistant/img/ha-ajout-manuel){ .on-glb }

## 3. PIN ou mot de passe { #security }

L'intégration utilise le code PIN ou le mot de passe définis dans la page **Sécurité** de
l'appareil. Elle les garde dans Home Assistant et s'en sert pour obtenir une clé d'accès.

### Quand Home Assistant les redemande { #reauth }

Home Assistant ouvre une **ré-authentification** dans **Paramètres** › **Appareils et services**
quand :

* l'appareil exige une authentification et aucun identifiant n'est enregistré, typiquement après
    une découverte automatique, ou après avoir activé la sécurité sur l'appareil ;
* l'appareil refuse les identifiants enregistrés au démarrage de l'intégration ;
* l'appareil refuse la connexion à répétition, par exemple après un changement de code PIN.

La fenêtre **Authentification ESPSomfy-RTS** explique : *« Cet appareil demande une
authentification. Saisissez le code PIN ou le mot de passe définis dans ESPSomfy-RTS pour que
Home Assistant puisse s'y connecter. »* Une fois validée, elle se ferme sur **Ré-authentification
réussie** et l'intégration se recharge. Si la connexion se rétablit seule entre-temps, la demande
disparaît d'elle-même.

### Des champs adaptés à l'appareil { #fields }

Pour la ré-authentification et la reconfiguration, l'intégration demande d'abord à l'appareil
quel type de sécurité il applique, et n'affiche que les champs utiles :

| Sécurité de l'appareil | Champs affichés |
| :--- | :--- |
| aucune | **Adresse hôte pour le dispositif ESPSomfy-RTS** seule |
| code PIN | l'adresse et **Code PIN**, obligatoire |
| mot de passe | l'adresse, **Nom d'utilisateur** et **Mot de passe**, obligatoires |
| inconnue (appareil injoignable) | l'adresse et les trois champs, tous facultatifs |

### Messages d'erreur { #errors }

| Message | Cause |
| :--- | :--- |
| **Nom d'hôte ou adresse IP invalide** | l'adresse saisie n'est ni une adresse IP ni un nom d'hôte valide |
| **Appareil non trouvé** | aucun appareil ESPSomfy-RTS ne répond à cette adresse (éteint, injoignable), ou il demande des identifiants qui n'ont pas été fournis |
| **Échec de la connexion** | la connexion à l'appareil a été interrompue pendant la vérification |
| **Code PIN invalide** | le code PIN ne correspond pas à celui de l'appareil |
| **Nom d'utilisateur ou mot de passe invalide** | l'identifiant ou le mot de passe ne correspondent pas |
| **L'appareil a refusé la connexion** | l'appareil a refusé les identifiants sans dire s'il attendait un code PIN ou un mot de passe |
| **Identifiant invalide** | l'appareil a répondu à la connexion par une erreur |
| **Trop de tentatives. Réessayez dans N secondes.** | l'appareil s'est verrouillé après plusieurs essais manqués ; attendez le délai indiqué |
| **Erreur inattendue** | erreur imprévue, détaillée dans le journal de Home Assistant |
| **Cette adresse répond pour un autre appareil ESPSomfy-RTS** | en reconfiguration ou ré-authentification, l'adresse saisie mène à un autre appareil que celui de cette entrée |

!!! warning "Chaque essai compte"

    L'appareil se verrouille après quelques identifiants refusés. Vérifiez le code PIN ou le mot de
    passe dans la page **Sécurité** de l'appareil avant de réessayer.

!!! note "Sécurité réservée à la configuration"

    Si l'appareil ne protège que sa configuration et qu'aucun identifiant n'est enregistré,
    l'état et les commandes des équipements fonctionnent, mais la sauvegarde, le redémarrage, la
    mise à jour du micrologiciel et la force du signal des télécommandes liées restent
    indisponibles. Saisissez le code PIN ou le mot de passe par une
    [reconfiguration](#reconfigure).

## 4. Reconfigurer { #reconfigure }

Pour changer l'adresse de l'appareil ou ses identifiants : **Paramètres** › **Appareils et
services** › **ESPSomfy-RTS Enhanced**, menu ⋮ de l'appareil › `Reconfigurer`. Le bouton
`Changer l'adresse ou le PIN` de l'onglet **Appareil** du [panneau](panel.md#device-tab) mène à
cette page de l'intégration.

La fenêtre **Reconfigurer ESPSomfy-RTS** (*« Modifiez l'adresse de l'appareil ou les identifiants
définis dans ESPSomfy-RTS. »*) présente les [champs adaptés](#fields) à la sécurité de l'appareil.
Elle se ferme sur **Reconfiguration réussie** et l'intégration se recharge.

## 5. Options { #options }

Le bouton `Configurer` de l'appareil ouvre la fenêtre **ESPSomfy-RTS**, qui rappelle que *« Les
équipements, groupes, scènes, plannings et sauvegardes se modifient dans le panneau ESPSomfy RTS.
Il s'ouvre par le bouton en haut de la page de l'intégration, à côté de « Ajouter un hub », ou par
la barre latérale si vous y avez ajouté son entrée. »* Elle ne porte qu'un réglage :

| Réglage | Effet |
| :--- | :--- |
| **Canal développeur** | *« Les mises à jour du firmware peuvent aussi proposer la dernière version de développement, publiée à chaque modification. Réservé aux essais : une telle version peut être instable. »* |

Enregistrer recharge l'intégration. Le même réglage existe dans l'onglet **Appareil** du
[panneau](panel.md#device-tab).

## 6. Venir de l'intégration d'origine { #migration }

Si l'appareil est déjà dans Home Assistant par l'intégration d'origine de rstrouse
(`ESPSomfy-RTS-HA`, domaine `espsomfy_rts`), installez **ESPSomfy-RTS Enhanced** sans retirer
l'ancienne : à l'ajout de l'appareil, découvert ou saisi à la main, la fenêtre **Cette carte est
déjà configurée** propose deux choix.

| Choix | Effet |
| :--- | :--- |
| `Reprendre ses entités…` | les entités de l'appareil passent dans ESPSomfy-RTS Enhanced avec leur nom affiché, leur historique et leur pièce : vos tableaux de bord continuent de fonctionner |
| `L'ajouter à part…` | de nouvelles entités sont créées ; l'intégration d'origine n'est pas touchée |

La reprise se fait en trois temps :

1. **Désactiver d'abord l'intégration d'origine** : Home Assistant ne déplace pas une entité en
    service. Dans **Paramètres** › **Appareils et services** › **ESPSomfy RTS**, menu ⋮ de
    l'appareil › `Désactiver`, puis revenez valider. Désactiver ne supprime rien.
2. **Reprise de &lt;nom&gt;** : la fenêtre détaille ce qui va changer, avant toute modification :
    le nombre d'entités reprises, les automatisations et scripts à corriger, et les entités sans
    équivalent, que la case **Retirer aussi les entités sans équivalent** supprime (sinon elles
    restent, indisponibles, dans l'intégration d'origine). Cochez **J'approuve la reprise** et
    validez.
3. **Finir la reprise de &lt;nom&gt;**, dans **Paramètres** › **Réparations**, liste ce qui reste à
    faire : corriger les automatisations, supprimer l'entrée d'origine devenue vide, désinstaller
    l'intégration d'origine. Le message disparaît une fois tout cela fait.

!!! important "Le domaine change"

    Les actions s'appellent désormais `espsomfy_rts_enhanced.<action>` et non plus
    `espsomfy_rts.<action>`, avec le même nom d'action. La reprise ne modifie pas vos
    automatisations : elle les liste, à vous de les corriger. Les actions d'appareil sont à
    rechoisir.

!!! warning "Firmware d'origine"

    Un appareil en firmware antérieur à la v2.5.0 ne peut pas passer aux versions actuelles par une
    mise à jour en ligne. Une réparation **&lt;nom&gt; tourne sur le firmware d'origine** le signale :
    la valider enregistre une sauvegarde dans Home Assistant et donne le lien pour la télécharger,
    avant l'installation complète par USB, qui efface la mémoire de l'appareil.
