# Télécommande virtuelle

La **télécommande virtuelle** pilote un équipement ou un groupe comme une vraie télécommande Somfy :
appuis maintenus, touche **Prog**, appuis simultanés des notices, simulation d'un capteur. Elle sert
quand aucune télécommande n'est sous la main : appairer un moteur neuf, régler ses fins de course,
lui ajouter une télécommande. Elle prend l'allure de la télécommande de votre choix.

Elle s'ouvre par `Télécommande` dans la fiche d'une carte du [tableau de bord](index.md), ou par le
bouton **Télécommande** (l'icône de télécommande) du bandeau d'une [fiche d'équipement](../home/devices/edit.md)
ou de [groupe](../home/groups/edit.md).

![Télécommande virtuelle d'un store vénitien : Situo 1 Variation RTS et rangée Inclinaison](v3/img/telecommande-virtuelle-panneau){ .on-glb }

## Le panneau { #panel }

Le panneau s'ouvre sur le côté. Son en-tête porte le nom de la cible et, dessous, *Télécommande
virtuelle · POS: 62%* (avec l'inclinaison pour un store à lames, l'état pour un interrupteur). Si la
radio de l'appareil est désactivée, l'icône de l'en-tête et le voyant de la télécommande passent
au rouge.

Sous l'en-tête, deux onglets : **Télécommande** et **Avancé** ; sur téléphone (sous 768 px), ils
passent en bas de l'écran. Pour un type à une touche (garage, portail,
interrupteur 1 bouton) et pour un interrupteur, il n'y a que la télécommande.

## Télécommande { #remote }

Une télécommande dessinée, dont les touches envoient les vraies trames. *Maintenir une touche répète
la trame, comme sur la vraie télécommande. Prog ne part qu'après une seconde de maintien.* Au
clavier, une touche n'envoie qu'une trame. Le voyant s'allume à chaque émission.

Selon le modèle, la télécommande porte aussi :

| Élément | Effet |
|---|---|
| **Interrupteur soleil** | active ou coupe l'indicateur soleil, et montre son état réel. Présent seulement si l'équipement a un **Capteur solaire** (onglet [Réglages](../home/devices/edit.md#behavior) de sa fiche) |
| **Molette** | chaque cran envoie un mouvement par pas, du **Nombre de pas** réglé dans l'onglet [Avancé](#advanced). Elle se tourne à la roulette de la souris, en la faisant glisser, en touchant sa moitié haute ou basse, ou aux flèches du clavier. Seulement en 80 bits |

Tant qu'aucun modèle n'est choisi, la cible reçoit une télécommande par défaut :

| Cible | Télécommande par défaut |
|---|---|
| équipement ou groupe à commandes séparées | **Situo 1 RTS** : Monter, **My**, Descendre et **Prog** |
| type à une touche (garage, portail, interrupteur 1 bouton), ou groupe dont tous les membres le sont | **Keygo RTS** : une touche **Actionner** et **Prog** |

Pour un store vénitien à moteur d'orientation, à moteur unique ou en mode Euro, une rangée
**Inclinaison** s'ajoute à côté de la télécommande : Monter, **My** et Descendre pour les lames.
Chaque appui envoie une seule commande, sans répétition. Son **My** amène les lames à leur
inclinaison favorite ; il n'apparaît qu'une fois celle-ci enregistrée. Un store à orientation seule
n'en a pas besoin : les touches de la télécommande y orientent déjà les lames.

## Choisir la télécommande { #choose }

Chaque équipement et chaque groupe peut prendre l'allure de sa vraie télécommande. Le choix se fait :

| Où | Comment |
|---|---|
| [Créer un équipement](../home/devices/create.md) | une fois sa télécommande reconnue : *À quoi ressemble-t-elle ?* propose trois modèles, puis `Autres modèles` |
| [Créer un groupe](../home/groups/create.md) | tuile **Télécommande virtuelle du groupe**, à la dernière étape |
| [Fiche d'un équipement](../home/devices/edit.md) | onglet **Réglages**, tuile **Télécommande virtuelle**, `Changer` |
| [Fiche d'un groupe](../home/groups/edit.md#general) | onglet **Général**, ligne **Télécommande virtuelle**, sous la pièce |
| Télécommande virtuelle | onglet **Avancé**, section **Modèle de télécommande**, `Changer de télécommande` |

Le choix est facultatif, et il ne change que le dessin : les trames envoyées restent celles de
l'équipement.

### La fenêtre Choisir la télécommande { #window }

![Fenêtre Choisir la télécommande](v3/img/telecommande-virtuelle-choisir){ .on-glb }

*Seules les télécommandes dont chaque touche a un sens pour Baie sont proposées*, Baie étant ici le
nom de la cible. Une télécommande qui a une touche **Actionner** ne va qu'aux types à une touche,
une télécommande à molette qu'aux cibles en 80 bits. Celles qui ne conviennent pas sont citées en bas : *Ne conviennent pas : …*

| Section | Contenu |
|---|---|
| **Sur l'appareil** | les modèles déjà disponibles : *Intégrée* (Situo 1 RTS, Keygo RTS) ou *Installée* |
| **Catalogue en ligne** | les modèles publiés par le projet, avec leur poids : *≈ 2,6 Ko à installer*. Le navigateur doit avoir accès à Internet ; sinon : *Catalogue hors ligne.* |
| **Depuis un fichier** | une télécommande que vous avez dessinée : voir [Dessiner une télécommande virtuelle](../contribute/draw-a-virtual-remote.md#try) |

Le modèle sélectionné s'affiche en grand à gauche : *Aperçu : essayez les touches de la grande
télécommande, rien n'est émis tant que vous n'avez pas choisi.* La ligne du bas dit ce qui va se
passer : *Baie utilisera Telis 1 RTS.*, ou *Telis 1 RTS sera installée sur l'appareil (≈ 2,9 Ko)
et attribuée à Baie.*

Pour un équipement, hors assistant, **Aussi pour les autres équipements du même type** applique le
même choix à tous les équipements de même type et de même longueur de trame.

`Choisir`, ou `Installer et choisir` pour un modèle du catalogue, enregistre le choix.

L'appareil ne garde que les modèles en usage : un modèle que plus rien n'utilise est retiré au
choix suivant. Leur place est limitée ; si elle manque : *Plus de place pour une télécommande de
plus : choisissez-en une déjà sur l'appareil.*

### Le catalogue { #catalog }

| Modèle | Touches | Pour |
|---|---|---|
| **Situo 1 RTS** | Monter, My, Descendre, Prog | tous les équipements et groupes à commandes séparées |
| **Telis 1 RTS** | les mêmes, et l'interrupteur soleil | idem |
| **Smoove Origin RTS** | Monter, My, Descendre, Prog ; murale | idem |
| **Centralis Uno RTS** | les mêmes, et l'interrupteur soleil ; murale | idem |
| **Situo 1 Variation RTS** | Monter, My, Descendre, Prog et une molette annulaire | cibles en 80 bits |
| **Telis 4 Modulis** | Monter, My, Descendre, Prog et une molette | cibles en 80 bits |
| **Keygo RTS** | Actionner, Prog | types à une touche (garage, portail, interrupteur 1 bouton) |

Les dessins s'inspirent de télécommandes du commerce ; les marques citées appartiennent à leurs
propriétaires. Le catalogue s'enrichit sans mise à jour du firmware ; pour y proposer la vôtre, voir
[Dessiner une télécommande virtuelle](../contribute/draw-a-virtual-remote.md).

## Avancé { #advanced }

Sur un écran d'au moins 1 000 px, l'onglet **Avancé** ouvre une fenêtre plus large : la
télécommande reste à gauche, les fonctions s'affichent à droite. En dessous, une fenêtre
centrée ne montre que les fonctions, sans la télécommande.

![Onglet Avancé de la télécommande virtuelle](v3/img/telecommande-virtuelle-avance){ .on-glb }

| Section | Contenu |
|---|---|
| **Modèle de télécommande** | le modèle utilisé, et `Changer de télécommande`, qui ouvre la [fenêtre de choix](#window) |
| **Appuis simultanés** | *Pour suivre la notice du moteur.* `Monter et my`, `Descendre et my`, `Monter et descendre`, `Les trois touches`. *Ces combinaisons servent aux procédures de réglage (sens de rotation, fins de course, remise à zéro) : un appui de trop peut dérégler le moteur.* |
| **Capteur** | *Simule une trame du capteur soleil et vent.* Les cases `Soleil` et `Vent`, puis `Envoyer`. Plus bas, **Indicateur soleil** : `Activer l'indicateur soleil` ou `Désactiver l'indicateur soleil` |
| **Pas à pas** | *Trames 80 bits. Un appui = le nombre de pas choisi.* `Monter par pas`, `Descendre par pas`, le **Nombre de pas** de 1 à 127, et `Favori` |

Chaque combinaison est un bouton à part : il envoie en une trame le code de l'appui simultané,
comme le ferait la télécommande. Elles sont absentes pour un interrupteur, de même que le
capteur.

Un [groupe libre](../home/groups/index.md#free) n'émet rien en son nom : sa télécommande n'a ni
**Prog**, ni appuis simultanés, ni `Favori`. Pour l'appairer, voir
[Appairer un groupe libre](../home/groups/edit.md#pair-free).

`Soleil` et l'indicateur soleil n'apparaissent que si l'équipement a un **Capteur solaire**. Les
cases reprennent l'état réel de l'équipement à chaque ouverture ; pour un groupe, elles partent
décochées.

**Pas à pas** n'apparaît que pour une cible en 80 bits. Le nombre de pas repart de 1 à chaque
ouverture, et vaut aussi pour la molette de la télécommande. Il n'a rien à voir avec la **Taille du
pas** de la fiche, qui sert au suivi de la position.

## Exemple : un moteur sans télécommande { #example }

1. Remettez le moteur à zéro, selon la notice du fabricant.
2. Créez l'équipement avec l'[assistant](../home/devices/create.md), en répondant
   `Non, je n'en ai pas` à la question de la télécommande, puis `Finir plus tard`.
3. Ouvrez sa fiche, puis `Télécommande`.
4. Suivez la notice du moteur avec la télécommande et les appuis simultanés de l'onglet **Avancé** :
   appairage, sens, fins de course, comme avec une Telis ou une Situo.
5. Revenez à la [mise en service](../home/devices/create.md#resume) pour les
   temps de course et les options.

## Pages liées { #related }

* [Tableau de bord](index.md)
* [Modifier un équipement](../home/devices/edit.md)
* [Appairage et sens de rotation](../home/devices/pairing.md)
* [La fiche d'un groupe](../home/groups/edit.md)
* [Dessiner une télécommande virtuelle](../contribute/draw-a-virtual-remote.md)
