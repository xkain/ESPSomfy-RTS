# Créer un groupe

Sur la page [Habitation](../index.md), le bloc `Ajouter Groupe` en tête de la liste, ou la ligne
`Ajouter ici` d'une pièce, ouvre l'assistant **Créer un groupe**, déjà réglé sur cette pièce dans le
second cas. La tuile **Groupes** du panneau
[Créer et gérer](../../dashboard/index.md#create-manage) du tableau de bord l'ouvre aussi. Il
mène du nom du groupe au choix de ses équipements, puis à son [type](index.md#types).

| Type choisi | Étapes |
|---|---|
| **Groupe libre** | trois : le nom, les équipements, le type. `Créer` termine |
| **Groupe appairé** | cinq : s'y ajoutent l'appairage de chaque équipement et les options. Le groupe est **créé en quittant l'étape du type** : l'appairage a besoin de son adresse |
| **Comme la télécommande…** | quatre : rien à appairer. Une cinquième demande un appui sur la télécommande si l'appareil ne l'a pas entendue depuis son démarrage. Proposé si une télécommande commande déjà tous les équipements cochés : voir [Reprendre une télécommande existante](#existing-remote) |
| Tous les équipements cochés sont câblés | quatre : le type n'est pas demandé, il n'y a rien à appairer |

Si les 14 groupes existent déjà, l'assistant ne s'ouvre pas : *Limite maximale de groupes
atteinte. Veuillez en supprimer un avant d'en créer un nouveau.*

## La fenêtre { #window }

| Zone | Contenu |
|---|---|
| **Colonne d'identité** | le titre **Créer un groupe**, le nom saisi (*Nouveau groupe* tant qu'il est vide) et *2 équipement(s)* |
| **Étapes** | **Nom et pièce**, **Équipements**, **Type**, **Appairage** (ou **Télécommande**), **Options**, chacune avec son résumé : le nom (ou *À choisir*), *2 choisi(s)*, *Groupe appairé*, *1 sur 2* appairés, *Sens et portée* |
| **Pied** | l'indication de ce qui manque pour continuer, puis les boutons de l'étape |

La disposition dépend de l'écran : sur ordinateur, les étapes sont listées dans la colonne de
gauche ; sur tablette, elles passent en bandeau au-dessus du contenu, réduites à leur nom ; sur
téléphone, la fenêtre occupe tout l'écran et le bandeau ne garde que l'étape en cours, par exemple *Étape 4 sur 5 ·
Appairage*, et une barre d'avancement.

Tant que le groupe n'est pas créé, `Annuler` (ou la croix) ferme l'assistant sans rien créer. Une
fois créé, ce bouton devient `Finir plus tard` : le groupe reste, avec les équipements déjà
appairés.

## Étape 1 : nom et pièce { #name }

![Étape 1 : nom et pièce](v3/img/groupes-etape-1){ .on-glb }

**Le nom du groupe**

| Champ | Contenu |
|---|---|
| **Nom** | de 1 à 20 caractères (*Entrer un nom*) |
| **Pièce** | *Sans pièce* par défaut. `Ajouter Pièce` crée une pièce sans quitter l'assistant et la choisit (voir [Pièces](../rooms.md#from-a-page)). Dessous : *Le groupe a sa propre adresse radio, distincte de celle de chaque équipement.* |
| **Options avancées** | repliées ; leur titre résume le protocole, la longueur de trame et l'ID proposés (*RTS · 56 bits · ID 123456*). Dépliées : **Bit** (56 ou 80) et **ID Groupe** |

Le protocole et la longueur de trame proposés sont ceux de la radio de l'appareil ; l'ID est le
premier libre. Il n'y a en général rien à changer ici.

`Continuer` reste grisé tant que le nom est vide (*Donnez-lui un nom*).

## Étape 2 : les équipements { #devices }

![Étape 2 : les équipements à réunir](v3/img/groupes-etape-2){ .on-glb }

**Quels équipements doit commander ce groupe ?** — *Cochez les équipements à commander
ensemble. Vous pourrez en ajouter d'autres plus tard.*

Chaque équipement s'affiche avec son icône, son nom, son type et sa pièce. Un clic le coche ou le
décoche.

| Cas | Ce qui se passe |
|---|---|
| Un équipement radio n'est pas appairé | il est grisé, marqué *non appairé* : il ne peut pas rejoindre un groupe tant que son moteur ne le connaît pas |
| Un équipement câblé (`IO-Relay`, `IO_Remote`) | proposé comme les autres : il n'a pas d'appairage, et rejoint le groupe sans étape Prog |
| Aucun équipement n'existe | *Aucun équipement à ajouter : créez d'abord un équipement.* : l'assistant ne peut pas aller plus loin |
| Une porte de garage ou un portail coché | sa ligne le rappelle : *Cet équipement s'ouvrira et se fermera avec le groupe* |
| Un store banne coché avec d'autres types | une note sous la liste : *Fermer déploiera aussi le store banne.* |
| Le premier équipement coché | la longueur de trame du groupe prend la sienne (56 ou 80 bits) |

`Continuer` reste grisé tant qu'aucun équipement n'est coché (*Choisissez au moins un
équipement*). `Retour` revient au nom.

## Étape 3 : le type { #type }

![Étape 3 : le type du groupe](v3/img/groupes-etape-3){ .on-glb }

**Quel type de groupe ?** L'étape est absente si tous les équipements cochés sont câblés.

| Choix | Ce que dit la carte |
|---|---|
| **Comme la télécommande « Globale »**, une carte par télécommande qui convient | *Rien à appairer : les moteurs obéissent déjà à cette télécommande. Ses 15 équipements rejoignent le groupe et partent en même temps. Seulement si vous n'utilisez presque plus la télécommande : chaque commande du groupe lui fait perdre environ un appui.* Voir [Reprendre une télécommande existante](#existing-remote) |
| **Groupe appairé** *(recommandé)*, choisi d'avance | *Plus efficace : une seule commande radio, tous partent en même temps. Chaque équipement est à appairer une fois.* |
| **Groupe libre** | *Plus modulable : sans appairage, équipements modifiables à tout moment. Ils partent l'un après l'autre (environ 1 s en tout).* Cette durée, du premier au dernier départ, est calculée d'après le nombre d'équipements radio cochés et le réglage de la radio |

Le bouton de l'étape **crée le groupe** : `Créer` pour un groupe libre, qui est aussitôt prêt et
ferme l'assistant (*Ajouté avec succès*) ; `Continuer` pour un groupe appairé, qui passe à
l'appairage. Avant, l'interface vérifie l'ID : un ID hors de 1 à 16777215, ou déjà porté par un
équipement ou un autre groupe, est refusé avec un message qui nomme son propriétaire. Le groupe
créé, il n'est plus possible de revenir aux étapes précédentes.

## Étape 4 : l'appairage { #pairing }

![Étape 4 : l'appairage, un équipement après l'autre](v3/img/groupes-etape-4){ .on-glb }

Les équipements câblés cochés font partie du groupe dès sa création : ils apparaissent en tête de
l'avancement, déjà marqués *appairé*. Les équipements radio cochés s'appairent ensuite **un par
un**. Pour chacun, le titre est **Appairer
Porte-fenêtre**, surmonté de *équipement 2 sur 2*, et deux tuiles se suivent. Une tuile **Avancement** liste tous
les équipements avec leur état : *appairé*, *passé*, *en cours* ou *à faire*.

Gardez l'équipement en vue : le seul retour du moteur est un **bref va-et-vient**.

### 1. Ouvrir la mémoire de l'équipement { #open-memory }

*ESPSomfy-RTS envoie un appui long sur Prog avec l'adresse de cet équipement. Son moteur doit
faire un bref va-et-vient : il est alors prêt à apprendre l'adresse du groupe.*

| Moment | Ce qui s'affiche |
|---|---|
| Avant l'envoi | le bouton `Ouvrir la mémoire` |
| Pendant l'envoi (quelques secondes) | *Ouverture de la mémoire…* |
| Après l'envoi | **« Porte-fenêtre » a-t-il fait un va-et-vient ?** `Non` / `Oui` |
| Sur `Non` | *Le moteur n'a pas reçu l'appui. Vérifiez que « Porte-fenêtre » est bien appairé et à portée, puis réessayez.* `Réessayer` relance l'appui ; `J'ai ouvert la mémoire autrement` passe à la suite, si vous avez ouvert la mémoire avec la télécommande d'origine (appui long sur Prog) |
| Sur `Oui` | *Mémoire ouverte* |

### 2. Appairer le groupe { #pair-group }

*Maintenez le bouton : le groupe envoie Prog avec sa propre adresse jusqu'à ce que le moteur fasse
un nouveau va-et-vient. Relâchez dès qu'il bouge.*

Le bouton `Maintenir pour appairer` reste grisé tant que la mémoire n'est pas ouverte. Tant qu'il
est maintenu (souris ou doigt), le groupe répète Prog. Au relâchement :

**« Porte-fenêtre » a-t-il refait un va-et-vient ?**

| Réponse | Effet |
|---|---|
| `Oui, il est appairé` | l'équipement est **enregistré comme membre** du groupe, tout de suite ; l'assistant passe au suivant |
| `Non, réessayer` | le bouton `Maintenir pour appairer` revient |

### Passer un équipement { #skip }

`Passer cette étape` (dans le pied sur ordinateur, sous le contenu sur tablette et téléphone)
laisse l'équipement de côté, marqué *passé* : il ne fait pas partie du groupe.

`Continuer` reste grisé tant que chaque équipement n'a pas été appairé ou passé (*Appairez chaque
équipement, un par un*).

### Mode expert { #expert-mode }

Pendant l'appairage, un menu ⋮ dans le coin de la colonne propose **Mode guidé** (*Étape par
étape*) ou **Mode expert** (*Les commandes seules, sans étapes*). Le choix est retenu par le
navigateur ; un badge **Mode expert** le rappelle.

En mode expert, l'équipement courant n'a plus que trois boutons, sans question :

| Bouton | Effet |
|---|---|
| `Ouvrir la mémoire` | envoie l'appui long sur Prog avec l'adresse de l'équipement (*Prog envoyé à « Porte-fenêtre »*) |
| `PROG du groupe` | à maintenir : le groupe répète Prog avec sa propre adresse (*PROG du groupe envoyé*) |
| `Il a refait un va-et-vient` | enregistre l'équipement comme membre et passe au suivant |

*Le second va-et-vient est le seul retour du moteur : ce bouton l'ajoute au groupe.*

!!! note "Ce n'est pas l'appairage d'un équipement"

    Les va-et-vient ressemblent à ceux de l'appairage d'un
    [équipement](../devices/index.md), mais ici c'est le **groupe** qui envoie Prog, avec sa
    propre adresse. Le moteur garde son adresse individuelle et ses télécommandes.

## Reprendre une télécommande existante { #existing-remote }

Vous aviez déjà une télécommande qui commande plusieurs volets à la fois ? Leurs moteurs
connaissent son adresse : un groupe qui utilise **cette même adresse** les commande tous, en une
seule trame, sans aucun appairage.

La carte **Comme la télécommande…** apparaît à l'étape du type quand :

* la télécommande est [associée](../devices/index.md) dans ESPSomfy-RTS à **chaque** équipement
  radio coché, et à deux au moins ;
* aucun de ses équipements n'est câblé ni non appairé ;
* aucun autre groupe n'utilise déjà son adresse.

**Tous** les équipements associés à la télécommande rejoignent le groupe, même ceux que vous
n'aviez pas cochés : leurs moteurs réagiront de toute façon à son adresse.

!!! warning "Associez la télécommande à tous les équipements qu'elle commande"

    ESPSomfy-RTS ne peut pas savoir ce que les moteurs ont en mémoire. Un volet qui obéit à la
    télécommande sans lui être associé ici bougera avec le groupe, mais sa position affichée ne
    suivra pas.

### L'appui sur la télécommande { #remote-press }

Le groupe doit connaître le [code](#rolling-code) de la télécommande. Si l'appareil l'a entendue depuis
son démarrage, il le connaît déjà et l'assistant passe directement aux options.

Sinon, il demande un appui : **Appuyez sur une touche de
« Globale »**. Maintenez une touche environ une seconde, près de l'appareil. Les équipements
bougent, l'assistant affiche *Code tournant reçu : le groupe peut commander ses équipements.*, et
`Continuer` mène aux options.

`Passer cette étape` crée le groupe quand même. Les moteurs peuvent alors l'ignorer jusqu'au
premier appui sur la télécommande entendu par l'appareil, à n'importe quel moment.

### Le code tournant { #rolling-code }

Chaque trame Somfy RTS porte un **code tournant**, un compteur qui augmente à chaque commande. Pour
chaque adresse, le moteur retient le dernier code reçu et ignore une trame dont le code n'est pas
plus récent. C'est pourquoi le groupe doit partir du compteur de la télécommande.

Ici, la télécommande et le groupe ont la même adresse : pour les moteurs, c'est **un seul
émetteur**, avec un seul compteur. Mais chacun tient le sien de son côté.

| Ce que vous faites | Effet |
|---|---|
| Un appui sur la télécommande, entendu par l'appareil | le groupe reprend son code s'il est plus récent : il continue de fonctionner, sans rien faire |
| Un appui sur la télécommande, **hors de portée** de l'appareil | le groupe prend du retard : ses commandes peuvent être ignorées, jusqu'à ce que son compteur dépasse celui de la télécommande ou que l'appareil entende un nouvel appui |
| Une commande du groupe | la télécommande prend du retard : elle n'écoute pas, et ne peut pas rattraper le groupe. Après 10 commandes du groupe, ses 10 appuis suivants environ restent sans effet, et la position affichée ne bouge pas non plus |

Une télécommande « en retard » n'est ni abîmée ni désappairée : quelques appuis de plus et elle
refonctionne. Les autres télécommandes des volets, et leurs commandes individuelles dans
ESPSomfy-RTS, ont leur propre adresse et ne sont pas touchées.

!!! tip "Télécommande encore utilisée tous les jours ?"

    Choisissez plutôt un **groupe appairé**, qui a sa propre adresse et son propre compteur, ou un
    **groupe libre**, sans appairage. La télécommande et le groupe ne se gênent alors jamais.

Le code du groupe se lit dans la tuile [Zone sensible](edit.md#sensitive-area) de sa fiche, et
celui de la télécommande dans la colonne **Code** du
[journal radio](../../controller/radio/index.md).

## Étape 5 : les options { #options }

![Étape 5 : les options du groupe](v3/img/groupes-etape-5){ .on-glb }

Le titre dit le résultat : **« Cuisine » est prêt** — *Tous les équipements répondent au groupe.* —,
ou **« Cuisine » est créé** si des équipements ont été passés : *Les équipements non appairés au groupe
n'en font pas partie : appairez-les plus tard avec « Associer un Équipement » sur la fiche du
groupe.*

| Tuile | Choix |
|---|---|
| **Sens des commandes** | `Normal` ou `Inversé`. *À inverser seulement si tous les équipements du groupe partent dans le mauvais sens quand le groupe monte.* |
| **Portée radio** | `Normale` (*1 fois*) ou `Renforcée` : *« Renforcée » prolonge chaque émission (3 répétitions), pour un groupe dont un équipement est éloigné. À éviter si le groupe contient un équipement à lames orientables.* **Choisir le nombre de répétitions** (replié) propose de 1 à 7 fois. *Dans le doute, laissez « Normale » : vous pourrez l'augmenter plus tard depuis sa fiche si un équipement ne répond pas toujours.* |
| **Retour lumineux** | `Oui` / `Non` : faire clignoter la LED de l'appareil à chaque commande du groupe (la question nomme la LED *bleue* ou *verte* sur les boîtiers officiels Wi-Fi et Ethernet). Présente seulement si une LED d'état est configurée |
| **Télécommande virtuelle du groupe** | *Facultatif. Seules les télécommandes qui conviennent à tous les équipements du groupe sont proposées.* Trois modèles, puis `Autres modèles` (voir [Choisir la télécommande](../../dashboard/virtual-remote.md#choose)). Le choix ne change que le dessin, pas les trames envoyées |

`Terminer` enregistre ces options (*Ajouté avec succès*) et ferme l'assistant. Le nouveau groupe
apparaît dans la liste.

Fermer l'assistant à cette étape, par `Finir plus tard` ou la croix, garde le groupe et ses
membres mais **n'enregistre pas** les options choisies : le groupe garde ses réglages d'origine,
modifiables dans sa [fiche](edit.md#general).

## Après la création { #after }

* Ajouter un équipement oublié ou passé : `Associer un Équipement`, dans l'onglet
  [Équipements](edit.md#devices) de la fiche.
* Commander le groupe : la fiche, ou la carte du groupe sur le
  [tableau de bord](../../dashboard/index.md).
* Programmer le groupe : [Plannings](../schedules/index.md).

## Pages liées { #related }

* [Groupes](index.md)
* [Modifier un groupe](edit.md)
* [Équipements](../devices/index.md)
* [Pièces](../rooms.md)
