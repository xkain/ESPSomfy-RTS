# Restaurer le système

Réinstalle tout ou partie d'un fichier `.backup` : celui de cet appareil, ou celui d'un ancien
appareil que celui-ci remplace. La fenêtre s'ouvre depuis l'onglet **Sauvegarde** de la page
[Système](index.md#backup), bouton `Restaurer une sauvegarde`, ou depuis le lien
`Restaurer une sauvegarde` de l'assistant de première mise en service.

![Fenêtre Restauration](v3/img/systeme-fen-restauration){ .on-glb }

!!! note "Note"

    Si c'est l'**interface web elle-même** qui est endommagée (pas seulement la
    configuration), cette fenêtre ne peut pas vous aider : elle fait partie de cette même
    interface. L'interface fait partie du firmware : réinstallez-le depuis le
    [firmware de secours](rescue-firmware.md#install).

## Le fichier est lu avant l'envoi { #read-first }

Choisir un fichier n'envoie rien : votre navigateur le lit d'abord, et la fenêtre montre ce
qu'il contient. Pour une sauvegarde v3, une carte résume le fichier (nom, taille, date) avec
trois pastilles :

| Pastille | Ce qu'elle dit |
|---|---|
| `Cet appareil` ou `Un autre appareil` | si la sauvegarde a été faite sur cet appareil ou sur un autre |
| version | la version du firmware qui l'a faite, par exemple `v3.0.0` |
| puce · carte | la puce et le modèle de carte d'origine ; en orange s'ils diffèrent de cet appareil |

Une sauvegarde à l'**ancien format** (v2) n'est pas lue par le navigateur : la pastille
`Ancien format` la signale, et les lignes n'affichent ni comptes ni résumé. C'est l'appareil qui
la lit à l'envoi.

## Ce qu'il faut restaurer { #what-to-restore }

Une ligne `Oui` / `Non` par partie du fichier. Le compteur en haut à droite (`1 sur 7`) et le
bouton `Restaurer (1)` disent combien de parties seront réinstallées.

| Ligne | Ce qu'elle restaure | Ce que la ligne affiche |
|---|---|---|
| **Équipements, groupes et pièces** | vos équipements, leurs groupes et leurs pièces | les nombres du fichier et ceux de l'appareil |
| **Plannings** | vos programmations horaires | suit la ligne du dessus |
| **Scènes** | vos [scènes](../../home/scenes/index.md) | suit la ligne du dessus |
| **Répéteurs** | la liste des répéteurs radio | les nombres du fichier et de l'appareil |
| **Télécommandes écoutées** | les télécommandes et capteurs écoutés, avec leur nom | idem |
| **Paramètres système** | nom d'hôte, NTP, apparence, tableau de bord, témoin LED, position géographique, redémarrage préventif | le nom d'hôte du fichier |
| **Paramètres réseau** | Wi-Fi ou Ethernet, DHCP ou adresse fixe | le type de connexion et l'adresse |
| **Paramètres MQTT** | l'adresse du courtier et les topics | le courtier, ou `Désactivé` |
| **Paramètres radio** | le module radio : broches, fréquences, puissance | la fréquence |

Par défaut, seule la première ligne est à `Oui`. Depuis l'assistant de mise en service, toutes
le sont sauf **Paramètres réseau** : l'assistant règle le réseau juste après.

!!! warning "Plannings et scènes suivent les équipements"

    Un planning ou une scène vise ses équipements par numéro : ils ne peuvent être restaurés sans
    eux, ni leur survivre. Leur interrupteur est grisé et reprend celui de **Équipements, groupes
    et pièces**. Restaurer les équipements remplace donc aussi **tous** les plannings et toutes
    les scènes de l'appareil par ceux du fichier, même si vous ne cherchiez qu'à récupérer vos
    équipements. La fenêtre nomme les plannings qui disparaîtront (*Absents du fichier, donc
    supprimés : Réveil semaine*), et une sauvegarde v2, qui n'a jamais de scènes, le signale :
    *Ancien format, sans scènes : Oui efface les scènes actuelles (3).*

Une ligne en orange signale ce qui sera perdu ou à revoir :

- **Absents du fichier : Oui vide la liste actuelle (n).** : le fichier n'a aucun répéteur,
  aucune télécommande écoutée ou aucune scène, alors que l'appareil en a. Un fichier sans aucun
  équipement, groupe ni pièce met en plus la première ligne à `Non` d'office.
- **Même ID** : deux équipements ou télécommandes porteraient la même adresse radio après la
  restauration. Un équipement en double reçoit un nouvel ID et sera à réappairer ; une
  télécommande en double est ignorée.
- **Sauvegarde d'une autre carte** ou **d'une autre puce** (ligne radio) : avec une autre carte,
  vérifiez les broches dans [Radio](../radio/index.md) après coup ; avec une autre puce, le
  câblage radio de cet appareil est gardé, seuls les réglages (fréquences, puissance…) sont
  repris.
- **Fichier d'avant la v2.5.0** : les broches radio ne seront pas reprises correctement.

!!! note "Les codes tournants ne reculent jamais"

    Pour une adresse radio que l'appareil connaît déjà, il garde le plus élevé des deux codes
    tournants : une vieille sauvegarde ne fait pas repartir un équipement en arrière, ce qui
    l'empêcherait d'obéir. Voir les
    [règles de lecture](backup-anatomy.md#reading-rules) du fichier.

!!! warning "Jamais dans une sauvegarde"

    Le nom et le mot de passe du Wi-Fi, l'identifiant et le mot de passe MQTT, le code PIN ou le
    mot de passe de l'interface, et les packs de langue ne sont jamais sauvegardés : ce sont
    toujours ceux de cet appareil qui restent. Le câblage Ethernet d'une autre carte est aussi
    ignoré : il ne vaut que pour elle.

## Fichier accepté { #accepted-file }

Un fichier `.backup` de 64 Ko au plus : au-delà, il est refusé comme invraisemblable pour une
sauvegarde. Les sauvegardes v3 (NDJSON) et les anciennes sauvegardes v2, à partir de la v2.4.6,
sont acceptées. Voir [Anatomie du fichier de sauvegarde](backup-anatomy.md).

## Déroulement { #steps }

`Restaurer` demande une confirmation, puis envoie le fichier. Une fois lancée, la restauration
ne peut plus être interrompue : la fenêtre ne se ferme plus, gardez l'appareil sous tension.
L'appareil applique les parties choisies, puis **redémarre**, quelles que soient les lignes à
`Oui`. L'interface se reconnecte d'elle-même à son retour.
