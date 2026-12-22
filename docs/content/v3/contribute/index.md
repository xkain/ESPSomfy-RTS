# Contribuer

ESPSomfy-RTS s'enrichit aussi de ce que ses utilisateurs lui apportent. Deux contributions ne
demandent ni compiler le firmware ni écrire de code : **une langue** pour l'interface, et **une
télécommande virtuelle** à l'image de la vôtre. Un éditeur de texte, Python 3 et un navigateur
suffisent.

| Contribution | Ce que vous fournissez | Page |
|---|---|---|
| Une langue | un fichier JSON de traductions | [Créer un pack de langue](language-pack.md) |
| Une télécommande virtuelle | un dessin SVG et la description de ses touches | [Dessiner une télécommande virtuelle](draw-a-virtual-remote.md) |

Les deux s'essaient d'abord sur votre propre appareil, sans rien flasher.

Pour modifier le firmware lui-même, [Compiler le firmware](build.md) explique comment le construire
et l'installer depuis les sources.

## Proposer votre travail { #propose }

Le dépôt de la v3 est [xkain/ESPSomfy-RTS](https://github.com/xkain/ESPSomfy-RTS). Une contribution s'y
propose par une *pull request* :

1. créez une copie du dépôt (*fork*) sur GitHub ;
2. ajoutez vos fichiers, aux emplacements que décrit chaque page ;
3. lancez les vérifications indiquées sur chaque page ;
4. ouvrez la *pull request* vers la branche `main`.

Le projet est sous licence **AGPL-3.0-or-later**, télécommandes virtuelles comprises : ce que vous
proposez est publié sous la même licence.

Pour signaler un défaut ou poser une question, ouvrez plutôt une *issue* sur le même dépôt.

## Pages liées { #related }

* [Gérer les langues](../controller/preferences/languages.md)
* [Télécommande virtuelle](../dashboard/virtual-remote.md)
