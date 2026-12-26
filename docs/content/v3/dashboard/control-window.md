# La fenêtre de commande

Toucher une carte du [tableau de bord](index.md) ouvre sa **fenêtre de commande** : un grand dessin
à manipuler, les touches, les positions favorites, et un accès rapide aux réglages de l'équipement,
du groupe ou de la [scène](#scene). Sur ordinateur et tablette, elle s'ouvre sur le côté droit,
onglets sous le titre ; sur téléphone, elle monte du bas de l'écran, onglets en bas.

![Fenêtre de commande d'un store vénitien, onglet Commandes](v3/img/fiche-commande-commandes){ .on-glb }

L'en-tête donne le **nom** et la **pièce**. La fenêtre se ferme par le bouton ×, la touche Échap ou un
clic à côté. Elle se lit en trois onglets pour un équipement : **Commandes**, **my** et **Options**.
Les équipements sans position favorite (porte de garage et portail à un bouton, interrupteurs)
n'ont pas l'onglet **my**.

## Commandes { #controls }

| Élément | Ce qu'il montre ou permet |
|---|---|
| **Dessin** | l'équipement à sa position, avec sa pastille d'état. Glisser ou toucher le dessin l'envoie à cette position ; pendant le mouvement, un repère montre la cible. Au clavier : flèches, Maj + flèche (pas de 10), Début et Fin. |
| **Rail** | la position en chiffres, sur le côté (en dessous pour un portail ou un rideau) ; pour un store à lames, une seconde jauge donne l'inclinaison |
| **Touches** | `Ouvrir`, **my** et `Fermer`. Pendant un mouvement, **my** devient `Arrêter`. Un bouton soleil s'ajoute si l'équipement a un capteur. |
| **Ajours** | bouton rond en haut à droite du dessin, pour un volet dont le [tassement](../home/devices/calibration.md#slots) est mesuré. Il ouvre les petits trous entre les lames ; appuyer de nouveau ferme complètement. |
| **Favoris** | des positions en un geste : *25 %*, *50 %*, *75 %* au départ, et la position **my** en tête (★) quand elle est définie. Un store à lames a deux rangées, **Position** et **Inclinaison**. |

Pour un **équipement à un bouton**, une seule touche bascule, et on peut aussi glisser le dessin
au-delà de la moitié pour ouvrir ou fermer.

![Fenêtre de commande d'un volet, ajours ouverts](v3/img/fiche-commande-ajours){ .on-glb }

![Fenêtre de commande sur téléphone](v3/img/fiche-commande-telephone){ .on-glb }

### Modifier les favoris { #favorites }

Le crayon au bout d'une rangée passe les favoris en édition : **+** en ajoute un (six au plus), **×**
en supprime un, `Terminé` sort de l'édition. Un appui long sur un favori passe aussi la rangée en
édition. En édition, *Touchez un favori pour changer sa valeur, faites-le glisser pour le
déplacer.* Un appui long sur la puce ★ ouvre l'onglet **my**. Une valeur hors de 0 à 100, déjà présente ou égale à
la position **my** est refusée. Les favoris sont enregistrés **sur l'appareil** : tous les
navigateurs les voient.

## my { #my }

![Fenêtre de commande, onglet my](v3/img/fiche-commande-my){ .on-glb }

L'onglet règle la **position favorite** (**my**) que le moteur garde en mémoire. Glisser ou toucher
le dessin place le repère *my* ; pour un store à lames, la jauge de droite règle l'inclinaison.

Le bloc **Réglage en cours** montre la valeur choisie, avec la valeur enregistrée dessous
(*Enregistrée : …* ou *Non définie*).

| Bouton | Effet |
|---|---|
| `Annuler` | revient à l'onglet Commandes sans rien changer |
| `Enregistrer` | l'équipement se rend à cette position, puis le moteur la mémorise. Si une position est déjà enregistrée, inactif tant que la valeur n'a pas changé. |
| `Effacer "My" position` | supprime la position favorite (présent seulement si elle existe) |

Si la position **my** est simulée par l'appareil (option **Position favorite simulée** de la
[fiche de l'équipement](../home/devices/edit.md#my)), l'onglet le rappelle.

## Options { #options }

![Fenêtre de commande, onglet Options](v3/img/fiche-commande-options){ .on-glb }

Deux boutons en tête : `Télécommande` ouvre la [télécommande virtuelle](virtual-remote.md),
`Journal radio` ouvre le [journal de la radio](../controller/radio/index.md#log) filtré sur l'équipement.

Le bloc **Informations** :

| Ligne | Contenu |
|---|---|
| **Nom et pièce** | la pièce ; la ligne ouvre l'onglet [Général](../home/devices/edit.md#general) de la fiche de l'équipement |
| **Dernière commande envoyée** | la commande et depuis quand, ou *aucune depuis le démarrage* |
| **Position "My"** | la valeur enregistrée ou *Non définie* ; la ligne ouvre l'onglet [my](#my) |
| **Télécommandes liées** | une pastille par télécommande, colorée selon la force de son signal, ou *Aucune télécommande liée* ; la ligne ouvre l'onglet [Télécommandes liées](../home/devices/edit.md#remotes) de la fiche |
| **Capteurs** | si l'équipement a un capteur : *Soleil*, *Vent* ou *Calme* |
| **Réglages** | ouvre l'onglet [Réglages](../home/devices/edit.md#settings) de la fiche. S'il reste des étapes de [mise en service](../home/devices/create.md), la ligne l'indique (*2 étapes à finir*) et reprend l'assistant à la place. |
| **Confirmer avant d'envoyer** | `Oui` : chaque touche de la carte et de la fenêtre demande confirmation. Ce choix est gardé **dans ce navigateur** seulement. |

Le bloc **Plannings** liste les programmations de l'équipement (ou *Aucune programmation pour
l’instant*) ; `+ Ajouter` en crée une : voir [Plannings](../home/schedules/index.md).

## Un groupe { #group }

![Fenêtre de commande d'un groupe](v3/img/fiche-commande-groupe){ .on-glb }

La fenêtre d'un groupe n'a que deux onglets :

* **Commandes** : `Ouvrir`, **my** et `Fermer` (et le bouton soleil si un capteur est présent),
    puis la **liste des membres** avec le résumé (*5/5 ouvert(s)*, *5 équipement(s)*). Chaque
    membre montre son dessin, son état, sa pièce et une barre de position ; le toucher ouvre sa
    propre fenêtre de commande ;
* **Options** : `Télécommande`, puis **Nom et pièce**, le nombre d'**Équipements**, le
    **Protocole**, **Confirmer avant d'envoyer** et les **Plannings** du groupe.

## Une scène { #scene }

![Fenêtre de commande d'une scène](v3/img/fiche-commande-scene){ .on-glb }

La fenêtre d'une [scène](../home/scenes/index.md) s'ouvre en touchant sa carte au tableau de bord,
ou par un appui long sur sa pastille. Elle a deux onglets :

* **Scène** : `Appliquer la scène`, puis la liste de ses équipements (*3 équipement(s)*, *Position
    de la scène, et maintenant*). Chacun est dessiné à la position que la scène lui donnera, avec
    son état actuel (*Maintenant : …*) ou *Déjà dans cette position* ;
* **Options** : le bloc **Informations** (**Nom et pièce**, le nombre d'**Équipements**,
    **Demander confirmation**, **Afficher sur le tableau de bord**), dont chaque ligne ouvre
    l'éditeur de la scène, puis les **Plannings** qui la lancent.

## Pages liées { #related }

* [Tableau de bord](index.md)
* [Télécommande virtuelle](virtual-remote.md)
* [Modifier un équipement](../home/devices/edit.md)
* [Modifier un groupe](../home/groups/edit.md)
* [Scènes](../home/scenes/index.md)
