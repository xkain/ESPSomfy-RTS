# Factory Reset

## Troubleshooting & Factory Reset { #troubleshooting }

Si vous perdez l'accès à l'interface web (erreur de configuration réseau ou mot de passe oublié) ou si l'appareil se comporte de manière erratique, vous pouvez effectuer une réinitialisation pour restaurer l'appareil à son état "out-of-the-box".


!!! tip "Astuce"

    Utilisez ces procédures en dernier recours, si le bouton "Restore" dans l'interface web n'est plus accessible.

!!! important "Important"

    **Aucune LED témoin depuis la v2.5.4.** Quelle que soit votre carte, et quel que soit le
    boîtier, aucun voyant ne vous guidera : la procédure se fait **à l'aveugle**, en comptant les
    secondes. Le GPIO 02 a été libéré pour élargir la compatibilité entre les déclinaisons d'ESP32,
    le témoin est revenu avec la v3.0.0.

    De la v2.5.1 à la v2.5.3, sur un ESP32 classique, la LED reliée au GPIO 02 clignotait pendant
    la procédure.

    **Le firmware ne change pas :** après un reset, vous restez sur la version que vous aviez.

# La réinitialisation par cycles d'alimentation { #power-cycle-reset }

Deux paliers, pour ne pas perdre inutilement vos équipements, vos pièces et le reste.

**La fenêtre est de 5 secondes.** À chaque branchement, l'appareil attend cinq secondes avant de
démarrer pour de bon. Débrancher pendant ce délai compte un cycle. Laisser passer les cinq
secondes ne fait pas que rater le cycle : **le compteur repart de zéro**, et il faut tout
reprendre au début.

### Les deux paliers (v2.5.1+) { #two-levels }

1. **Réinitialisation réseau et sécurité : 3 cycles.**
   Débranchez puis rebranchez 3 fois, chaque fois dans les cinq secondes.

    *Résultat : Wi-Fi effacé, choix de l'Ethernet oublié, adresse IP repassée en DHCP et
    sécurité désactivée. Vos équipements, MQTT et le nom d'hôte sont conservés. L'appareil
    redémarre en mode Access Point : le réseau porte son nom d'hôte, `ESPSomfyRTS` si vous ne
    l'avez pas changé.*

2. **Réinitialisation complète : 6 cycles.**
   Continuez au même rythme jusqu'au 6ème branchement.

    *Résultat : retour à l'état « out-of-the-box », toutes les configurations sont perdues.
    L'appareil redémarre en mode Access Point, sous le nom par défaut `ESPSomfyRTS`.*

<figure>
  <iframe src="../img/factory-reset/index.html" title="Animation de la séquence de reset" loading="lazy"
    style="width:340px; max-width:100%; aspect-ratio:2/3; border:0;"></iframe>
  <figcaption>Animation de la séquence de reset, en accéléré. La lueur rouge est le voyant
  d'alimentation de la carte, quand elle en a un : il s'allume dès qu'elle est branchée, le
  firmware n'y est pour rien.</figcaption>
</figure>

### Le minutage, cycle par cycle { #timing }

| Après un branchement | Ce qu'il faut faire |
| :--- | :--- |
| **Les 5 premières secondes** | Débranchez pour compter un cycle. |
| **Au-delà de 5 secondes** | Trop tard : l'appareil démarre et le compteur revient à zéro. |
| **Au 3ème ou au 6ème cycle** | Ne débranchez plus. Laissez l'appareil terminer et redémarrer seul. |


!!! tip "Astuce"

    Une fois l'accès retrouvé (http://192.168.4.1), pensez à effectuer une sauvegarde de votre configuration. Cela vous évitera de devoir réappairer vos équipements en cas de futur reset complet.


!!! important "Important"

    **Disponibilité :** ce système à deux paliers existe depuis la **v2.5.1**. Les versions
    antérieures ne proposent pas cette réinitialisation manuelle.


