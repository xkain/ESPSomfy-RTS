# Domotique

L'appareil fonctionne seul : télécommandes, plannings et scènes ne demandent rien d'autre. Un
système domotique peut en plus piloter vos équipements, suivre leur position et réagir à vos
télécommandes. Il dispose pour cela de quatre moyens, tous sur votre réseau local, sans cloud.

| Moyen | Pour quoi faire | Page |
|---|---|---|
| **Intégration Home Assistant** | la voie la plus simple avec Home Assistant : équipements, groupes, plannings et sauvegardes y apparaissent tout seuls | [Home Assistant](#home-assistant) |
| **MQTT** | tout système qui parle MQTT (Home Assistant, Jeedom, Node-RED…) : l'état est publié, les commandes sont écoutées | [MQTT](mqtt/index.md) |
| **API REST** | de simples requêtes HTTP, depuis un script, un autre logiciel ou le navigateur | [API REST](api.md) |
| **Déclencheurs** | une télécommande RTS qui ne pilote aucun équipement devient un bouton pour vos automatisations | [Déclencheurs](triggers.md) |

L'appareil annonce aussi chaque mouvement en temps réel sur un canal WebSocket, sur le port
`8080` : c'est lui qu'utilisent l'interface web et l'intégration Home Assistant.

## Home Assistant { #home-assistant }

L'appareil fonctionne seul. L'intégration **ESPSomfy-RTS Enhanced** le relie en plus à Home
Assistant : vos équipements et vos groupes y deviennent des entités `cover`. Vous pouvez alors
les piloter à la voix, depuis l'application mobile ou dans vos automatisations. Tout passe par
votre réseau local, sans cloud.

![Page de l'intégration ESPSomfy-RTS Enhanced dans Home Assistant](v3/img/domotique-ha-integration){ .on-glb }

| Domaine | Ce que vous obtenez |
|---|---|
| **Équipements et groupes** | une entité `cover` chacun, avec position, inclinaison des lames et position favorite (My) |
| **État en temps réel** | un mouvement lancé depuis une télécommande physique ou depuis l'interface de l'appareil se voit aussitôt dans Home Assistant |
| **Plannings** | les plannings de l'appareil, à activer, créer ou modifier depuis Home Assistant |
| **Sauvegardes et mises à jour** | une copie de la configuration gardée dans Home Assistant, et le micrologiciel mis à jour comme n'importe quel appareil |
| **Télécommandes écoutées** | chaque appui devient un événement, utilisable dans une automatisation |
| **Panneau ESPSomfy RTS** | une page dans la barre latérale pour renommer, régler et regrouper sans quitter Home Assistant |

![Panneau ESPSomfy RTS, onglet Équipements](v3/img/domotique-ha-panneau){ .on-glb }

Pour aller plus loin : [Présentation de l'intégration](../../home-assistant/index.md).

### Installation { #installation-ha }

!!! note "Note"

    À partir de Home Assistant **2026.11**, HACS est intégré à Home Assistant et devient le **Marketplace** (**Paramètres → Marketplace**). Rien n'est à télécharger : le catalogue et les dépôts personnalisés sont les mêmes. Avant cette version, passez encore par HACS.

L'intégration s'installe depuis le Marketplace (ou HACS avant 2026.11) ; le bouton ci-dessous
l'y ouvre directement. Le détail est dans [Installation et connexion](../../home-assistant/installation.md).

| Ressource | Lien de téléchargement |
| :--- | :--- |
| **Dépôt Intégration** | [ESPSomfy-RTS enhanced pour Home Assistant](https://github.com/xkain/ESPSomfy-RTS-enhanced) |

<br />

<a href="https://my.home-assistant.io/redirect/hacs_repository/?owner=xkain&repository=ESPSomfy-RTS-enhanced">
  <img src="https://my.home-assistant.io/badges/hacs_repository.svg" alt="Open your Home Assistant instance and open a repository inside the Home Assistant Community Store.">
</a>

---

### L'intégration d'origine (rstrouse) { #rstrouse }

L'intégration d'origine de rstrouse ([ESPSomfy-RTS-HA](https://github.com/rstrouse/ESPSomfy-RTS-HA)) fonctionne avec l'appareil, avec une limite : son bouton de notes de version pointe vers le dépôt de rstrouse.

Quand une mise à jour est proposée, Home Assistant n'affiche donc pas les notes de cette version.

!!! important "Important"

    **Pourquoi c'est critique ?** <br>
    Depuis la **v3.0.0**, le firmware nécessite une [mise à jour manuelle](../controller/system/updates.md#manual) (le fichier firmware à téléverser). Sans les notes de version visibles, vous risquez de lancer une mise à jour automatique qui échouera.

!!! tip "Astuce"

    Si vous mettez à jour depuis une version **v2.5.3 à v2.5.8**, un défaut de ces versions
    empêchait la fiche de découverte MQTT d'atteindre Home Assistant lorsqu'un *root topic*
    était configuré — corrigé en v3.0.0. Après la mise à jour, **redémarrez Home Assistant**
    une fois : HA garde en mémoire l'échec de découverte précédent et ne retente pas de
    lui-même tant qu'il n'a pas relu les fiches depuis le courtier.

#### Corriger le lien des notes de version { #rstrouse-notes }

Pour que l'intégration originale pointe vers le bon dépôt et affiche correctement les notes de mise à jour, vous devez modifier manuellement un fichier de l'intégration.

1. Ouvrez le fichier suivant sur votre serveur Home Assistant :
    `/config/custom_components/espsomfy_rts/update.py`
2. Repérez la fonction `release_url`, vers la **ligne 133**.
3. Remplacez le bloc de code existant :

```python
@property
def release_url(self) -> str | None:
    """URL to the full release notes of the latest version available."""
    if (version := self.latest_version) is None:
        return None
    return f"https://github.com/rstrouse/ESPSomfy-RTS/releases/tag/{version}"
```

par :

```python
@property
def release_url(self) -> str | None:
    """URL to the full release notes of the latest version available."""
    if (version := self.latest_version) is None:
        return None
    return f"https://github.com/xkain/ESPSomfy-RTS/releases/tag/{version}"
```

4. Redémarrez Home Assistant.



