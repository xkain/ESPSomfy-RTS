# Options et position favorite

**Options** est la dernière étape de la mise en service. Elle vient en fin
d'[assistant de création](create.md#setup), ou seule depuis la tuile
[Mise en service](edit.md#setup) de la fiche. La question de la position favorite se
rouvre aussi seule par `Régler la position favorite`, dans la tuile
[Position "My"](edit.md#my) de la fiche.

## Les dernières questions { #options }

![Assistant, étape Options](v3/img/equipements-assistant-etape-options){ .on-glb }

La dernière étape, **Dernières questions**, pose quelques réglages. Si des étapes ont été passées,
elle le rappelle : *Tout ce qui est fait est déjà enregistré. Il reste des étapes : sa carte le
rappellera, et vous pourrez les reprendre depuis la liste des équipements.*

| Question | Réponses |
|---|---|
| **Votre moteur a-t-il une position favorite réglée (touche My) ?** | `Oui`, `Non`, `Je ne sais pas` : voir ci-dessous. Pas pour les types sans position favorite |
| **Un capteur soleil est-il associé à ce moteur ?** | `Oui`, `Non` : *Un petit capteur posé près de l'équipement, qui le commande selon l'ensoleillement.* Pas pour les portes de garage, les portails et les interrupteurs |
| **Que doit afficher 100 % ?** | `Fermé` ou `Ouvert` : *La position de l'équipement s'affiche en pourcentage, dans le sens de votre choix.* Pas pour un type à une touche |
| **Portée radio** | de *1 fois* à *20 fois* : *Chaque répétition prolonge l'émission, comme une touche tenue un peu plus longtemps : utile pour un moteur éloigné ou lent à réagir. Sur un équipement à lames orientables, elle peut changer un trajet complet en petit pas. Dans le doute, gardez « 1 fois » : vous pourrez changer ce réglage depuis sa fiche.* |
| **Faire clignoter la LED d'état à chaque commande ?** | `Oui`, `Non`. Seulement si une LED est configurée ; sur un boîtier officiel, la question parle de la **LED bleue** (édition Wi-Fi) ou **verte** (édition Ethernet) |

La position favorite et le capteur soleil demandent une réponse : *Une réponse est nécessaire pour
valider.* `Terminer` enregistre les options et ferme l'assistant : *« Store enrouleur » est prêt*, ou
*« Store enrouleur » est créé* s'il reste des étapes.

## La position favorite { #favorite-position }

*Une position intermédiaire enregistrée dans le moteur : un appui sur My à l'arrêt y envoie
l'équipement.* Avec `Je ne sais pas`, l'assistant propose de vérifier : l'équipement à l'arrêt,
**■ My** ; `Il est parti vers une position` ou `Il n'a pas bougé`.

**Le moteur en a une** : il faut l'apprendre à ESPSomfy-RTS. Sinon, quand vous appuyez sur My,
le moteur part bien à sa position, mais l'appareil ne sait pas où il s'arrête : la position
affichée devient fausse.

1. `Apprendre sa position`, puis amenez l'équipement **complètement ouvert** (**▲ Monter**) : c'est
   le point de départ de la mesure. `Il est complètement ouvert`.
2. **■ My** : l'équipement part vers sa position favorite. Cliquez sur `Il s'est arrêté` **dès
   qu'il s'arrête**.
3. Le résultat s'affiche, ajustable par pas de 1 %, avec le calcul : *Clic à 4,3 s, moins 0,3 s de
   temps de réaction : 4,0 s sur 11,7 s de descente utile.* `Enregistrer cette position`.

Le moteur s'arrête tout seul, sans rien émettre : le clic donne la durée du trajet, donc la
position. Si l'équipement n'a presque pas bougé, ou est allé jusqu'au bout de sa course, la
position favorite est peut-être tout en haut, ou n'est pas réglée : l'assistant le signale.
`Plus tard` reporte l'apprentissage ; d'ici là, la position affichée sera fausse après chaque appui
sur My.

**Le moteur n'en a pas** : *Vous pouvez en créer une :*

| Choix | Effet |
|---|---|
| `La régler sur le moteur` | *Elle sera enregistrée dans le moteur : la télécommande d'origine pourra aussi s'en servir.* On choisit la position au curseur ; `Enregistrer sur le moteur` y envoie l'équipement, puis un appui long sur My l'enregistre. L'assistant demande si le moteur a fait un **bref va-et-vient** : `Oui`, ou `Non, réessayer` |
| `La simuler` | *ESPSomfy-RTS amènera lui-même l'équipement à cette position quand vous appuierez sur My. La télécommande d'origine ne la connaîtra pas.* |
| `Pas de position favorite` | rien n'est enregistré |

Ces mesures demandent les temps de course : sans eux, l'assistant propose `Mesurer les temps de
course`. Pour un store vénitien à moteur d'orientation, à moteur unique ou en mode Euro, un second
curseur règle l'**Inclinaison favorite** des lames, **à l'œil** : le chrono ne mesure que la
course. Le bouton devient `Enregistrer ces positions`. Pour un store à orientation seule, la
position favorite des lames se règle depuis sa fiche.

## Pages liées { #related }

* [Créer un équipement](create.md)
* [Modifier un équipement](edit.md)
* [Appairage et sens de rotation](pairing.md)
* [Temps de course et lames](calibration.md)
