# Contribuer à ESPSomfy-RTS

[🇬🇧 English version](CONTRIBUTING.md)

Merci de vouloir aider. Cette page dit comment proposer un changement, et ce qui est vérifié avant
de l'accepter.

| Vous voulez… | Par où commencer |
|---|---|
| Poser une question | les [discussions](https://github.com/xkain/ESPSomfy-RTS/discussions) |
| Signaler un bug ou proposer une idée | une [issue](https://github.com/xkain/ESPSomfy-RTS/issues/new/choose) |
| Signaler une faille de sécurité | un [signalement privé](https://github.com/xkain/ESPSomfy-RTS/security/advisories/new), jamais une issue publique |
| Ajouter une langue | [Créer un pack de langue](https://xkain.github.io/ESPSomfy-RTS/guide/v3/contribute/language-pack/) |
| Ajouter une télécommande virtuelle | [Dessiner une télécommande virtuelle](https://xkain.github.io/ESPSomfy-RTS/guide/v3/contribute/draw-a-virtual-remote/) |
| Modifier le firmware ou l'interface | la suite de cette page |

Les échanges se font en français ou en anglais. Le tutoiement ne pose aucun problème : si vous me
tutoyez, je vous tutoierai ; si vous me vouvoyez, je vous vouvoierai. Ce qui compte, c'est la
courtoisie et la bonne entente. Toute personne agressive sera exclue du projet.

## Avant de coder

- **Ouvrez d'abord une issue** pour une nouvelle fonction, ou pour un changement d'interface, de
  protocole radio ou de format de sauvegarde. Un accord préalable évite un travail refusé à la fin.
- **Un petit correctif, une langue ou une télécommande virtuelle** peut arriver directement en pull
  request.
- **Jusqu'à la sortie de la v3.0.0, seules les corrections sont intégrées.** Les nouvelles fonctions
  peuvent être discutées, mais attendront la version suivante.
- **Les préréglages de cartes** sont réservés aux cartes génériques du commerce. Une carte
  artisanale ou de petite série se règle à la main dans l'interface.

## La pull request

- **Un seul sujet par pull request**, vers la branche `main`. Pas de reformatage ni de nettoyage sans
  rapport avec le sujet.
- **Le titre et les commits sont en anglais.** Le titre dit l'effet pour l'utilisateur, par exemple
  *Keep the stop of a move when a sensor frame arrives*.
- **La description**, en français ou en anglais, précise :
  - ce qui change, et pourquoi ;
  - ce que vous avez testé, avec la carte et le moteur utilisés ;
  - ce que vous n'avez **pas** testé.
- **Vous répondez de votre code.** Vous l'avez relu et vous savez l'expliquer, quel que soit l'outil
  qui a aidé à l'écrire.

Ne pas avoir pu tester sur une vraie carte n'est pas un motif de refus. Ne pas le dire en est un. Dans
tous les cas, il est préférable d'avoir testé ce que vous proposez.

### Si une IA a écrit du code

L'IA est un bon outil, mais elle invente encore : une fonction qui n'existe pas, un comportement
supposé, un test jamais lancé. Son travail se contrôle donc toujours.

- **Signalez-le dans la description**, en indiquant les parties concernées. Ce n'est pas un motif de
  refus. Tout le code est relu avant d'être intégré, d'où qu'il vienne.
- **Contrôlez avant de proposer** : relisez chaque ligne, compilez, et n'annoncez comme testé que ce
  que vous avez vu fonctionner. La relecture du mainteneur ne remplace pas la vôtre.
- **Pas d'IA en coauteur** : retirez des commits les lignes `Co-Authored-By: Claude` ou équivalentes,
  et de la description les mentions du type *Generated with…*. L'auteur, c'est vous.
- **Pas de pull requests à la chaîne.** Une IA en produit dix en une heure ; les relire et les essayer
  prend des jours à une seule personne, qui n'est pas une machine. Proposez-en peu à la fois, en
  commençant par la plus utile, et attendez les retours avant d'envoyer la suite.
- **Pas d'envoi automatique.** Une pull request ouverte par un robot, ou sans que personne ait
  constaté le problème ni relu le code, est fermée sans relecture.

## Le code

- **Il compile au moins pour `esp32`** : `pio run -e esp32`. Les autres cartes sont compilées
  automatiquement à l'ouverture de la pull request. L'installation des outils est décrite dans
  [Compiler le firmware](https://xkain.github.io/ESPSomfy-RTS/guide/v3/contribute/build/).
- **Les contrôles de compilation ne se contournent pas.** Quand l'un d'eux arrête la compilation, la
  marche à suivre est dans [tools/README.md](tools/README.md#when-the-build-stops).
- **La mémoire flash est comptée.** Pas de nouvelle bibliothèque sans accord. Pour une nouvelle
  fonction, indiquez le nombre de Ko ajoutés.
- **Pas d'appel réseau bloquant dans la boucle principale** : il retarde la radio et peut faire
  redémarrer l'appareil.
- **Les réglages existants survivent à la mise à jour.** Signalez dans la description tout champ
  ajouté aux données enregistrées.
- **Ne modifiez pas `data/`** : ce dossier est reconstruit à chaque compilation. Les sources de
  l'interface sont dans `data-dev/`.
- **Les commentaires sont courts**, et réservés aux pièges que le code ne montre pas. Évitez les
  gros pavés.

## Les textes et la documentation

- **Aucun texte écrit en dur dans l'interface.** Chaque texte est une clé, présente dans tous les
  fichiers de `locales/`. Signalez les traductions qui n'ont pas été relues par une personne parlant
  la langue.
- **En français, l'interface dit « équipement »**, jamais « volet » : elle pilote aussi des stores,
  des portails et des éclairages.
- **Un changement visible met à jour la documentation**, en français (`docs/content/`) et en anglais
  (`docs/content-en/`). Si vous n'écrivez que l'une des deux langues, dites-le : l'autre sera
  complétée.

## La relecture

Le projet est tenu sur du temps libre : une réponse peut prendre quelques jours.

Une pull request peut être acceptée, renvoyée avec des demandes de modification, refusée, ou reprise
sous une autre forme. Dans tous les cas, la raison est donnée.

## Où votre nom apparaît

Une fois votre contribution intégrée, votre pseudo GitHub est ajouté :

| Où | Ce qui est affiché |
|---|---|
| L'interface de l'appareil | **Système**, onglet **À propos**, tuile **Contributeurs du projet**, avec un lien vers votre profil |
| Le [site du projet](https://xkain.github.io/ESPSomfy-RTS/#contributeurs) | votre avatar, un lien vers votre profil et un résumé de votre apport |
| Les README français et anglais | votre pseudo, dans les remerciements |
| Le fichier [AUTHORS](AUTHORS) | votre pseudo, dans la liste des contributeurs |

Vous n'avez rien à modifier vous-même : le mainteneur s'en charge. Dans l'interface, votre nom arrive
avec la version suivante du firmware. Si vous préférez ne pas être cité, ou l'être sous un autre nom,
dites-le dans la pull request.

## La licence

Votre contribution est publiée sous la licence du projet, [AGPL-3.0-or-later](LICENSE), avec ses
[conditions d'attribution](LICENSE.ADDITIONAL-TERMS). En la proposant, vous confirmez avoir le droit
de la publier ainsi.

- Les attributions existantes restent en place.
- Chaque nouveau fichier de code porte l'en-tête de licence : `python3 tools/apply_spdx.py` liste ceux
  qui ne l'ont pas.

---

Ces règles peuvent sembler nombreuses. Un cadre clair fait gagner du temps à tout le monde, et c'est
ce qui permet au projet d'avancer plus facilement. Merci de les suivre, et merci pour votre aide.
