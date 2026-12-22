# Balayage de fréquence

Le balayage parcourt la bande 433 MHz pendant que vous maintenez un bouton de votre télécommande,
et retient la fréquence où ESPSomfy-RTS l'entend le mieux. Il s'ouvre depuis l'onglet
[Réception](index.md#reception) de la page Radio : `Tester mes télécommandes physiques`, puis
le lien `Balayer la bande sans assistant` sous les conseils. Il ne change que la **fréquence
d'écoute**, jamais celle d'émission.

![Balayage de la bande](v3/img/radio-balayage){ .on-glb }

Pour plusieurs télécommandes à la fois, sans rien interpréter, préférez le
[test des télécommandes](remote-test.md).

## La colonne de gauche { #left-column }

La colonne de gauche (en haut sur téléphone) rappelle la **Fenêtre d'écoute actuelle**, par
exemple *433.420 MHz ± 50 kHz* : la fréquence d'écoute, plus ou moins la moitié de la largeur de
bande, soit ici de 433,370 à 433,470 MHz. Suit une légende pour **Lire le signal** :

| Couleur | Signal | Sens |
|---|---|---|
| Vert | −30 à −60 dBm | Excellent |
| Orange | −60 à −90 dBm | Faible |
| Gris | sous −90 dBm | Bruit |

## Lancer le balayage { #start }

`Commencer` démarre le balayage de 433,00 à 434,00 MHz : *Balayage en cours*. Gardez le bouton de la
télécommande enfoncé ; s'il s'arrête, relâchez et réappuyez. Ne collez pas la télécommande contre
l'antenne : à bout portant, le récepteur sature et fausse la mesure. Le signal mesuré ici ne dit
rien de la réception à l'endroit où vous utilisez d'habitude la télécommande.

Pendant le balayage :

* **Fréquence balayée** : celle que la radio écoute à cet instant, et son signal ;
* **Meilleur signal** : la fréquence qui vous intéresse. Ce n'est pas la barre la plus haute : dès
  que le signal a été entendu au-dessus de −75 dBm puis est retombé de part et d'autre, c'est le
  **milieu** de cette plage, une mesure plus stable d'une passe à l'autre (voir
  [Comment la mesure est faite](remote-test.md#how-it-is-measured)) ;
* le graphique **Signal reçu sur la bande** trace le signal mesuré, avec la fenêtre d'écoute
  actuelle en fond et la position du balayage ; le numéro de passe s'affiche au-dessus.

`Arrêter le balayage` y met fin, tout comme `Fermer` ou quitter la page : le balayage ne survit pas
à la fenêtre qui le montre. Pendant un balayage, l'appareil n'entend plus vos télécommandes. Si un
balayage tourne alors que cette fenêtre n'est pas ouverte, lancé depuis un autre navigateur par
exemple, un message *Balayage en cours* propose de `Voir` la fenêtre ou d'`Arrêter`.

## Appliquer le résultat { #apply }

![Balayage de la bande, fréquence retenue](v3/img/radio-balayage-resultat){ .on-glb }

| Résultat | Ce que propose la page |
|---|---|
| *Entendue au mieux à … MHz*, avec le signal reçu | `Écouter à …` recopie cette fréquence dans la **Fréquence d'écoute** de l'onglet Réception et y retourne. La fréquence retenue est marquée sur le graphique |
| *Aucun signal détecté* | maintenez le bouton enfoncé, approchez-vous et vérifiez la pile, puis `Relancer` |

La fréquence recopiée **n'est pas encore enregistrée** : `Enregistrer`, dans la barre en bas de la
page Radio, l'applique.

## Une seule télécommande à la fois { #one-remote }

Le balayage relève **une** fréquence. Si vos télécommandes n'émettent pas toutes sur la même,
les balayer une à une puis choisir une valeur ne donne qu'un compromis. Le
[test des télécommandes](remote-test.md) mesure chacune et calcule lui-même une fenêtre
d'écoute qui les couvre toutes.
