<p align="center">
  <img src="cover.png" width="100%" alt="Lucia Morph • dev by syst3m — illustration de couverture">
</p>

<h1 align="center">Change de look, garde le visage de Lucia.</h1>

<p align="center">Essaie les tenues et silhouettes des PNJ dans le mode histoire de GTA VI.<br>Fais tourner le modèle avant de choisir. Retrouve ta tenue à la prochaine partie.</p>

<p align="center">
  <a href="https://github.com/ssyst3mfr/lucia-morph/releases/download/v0.8.1/LuciaMorph-v0.8.1.zip"><img src="download-fr.svg" width="242" alt="Télécharger Lucia Morph v0.8.1 ZIP"></a>
  <a href="CATALOGUE.md"><img src="browse-fr.svg" width="242" alt="Catalogue des 709 entrées"></a>
</p>

<p align="center"><b>Windows x64</b> &nbsp; · &nbsp; GTA VI <b>1.0.2.1</b> &nbsp; · &nbsp; <a href="https://github.com/ACDevkit/vicehook">ViceHook</a> requis</p>

<p align="center"><a href="../README.md">English</a> · <a href="#installation">Installation</a> · <a href="#commandes">Commandes</a> · <a href="#dépannage">Dépannage</a> · <a href="https://github.com/ssyst3mfr/lucia-morph/releases/tag/v0.8.1">Notes de version</a></p>

## Premier essayage

À pied avec Lucia, appuie sur **F4**. Dans **Recommended**, commence par **Vicki** pour ses 15 tenues ou **Mandy** pour ses 9 variantes. Utilise **← / →** pour les parcourir avant de valider. Chaque pression sur **W / X** en AZERTY ou **Z / X** en QWERTY fait tourner le modèle de 45°.

![Schéma du menu anglais avec Vicki, le sélecteur de tenue et le choix de peau](first-look.svg)

| Ce que tu gardes | Ce que tu choisis | À la prochaine partie |
| --- | --- | --- |
| Le visage de Lucia, ses cheveux et son maquillage. | La silhouette et la tenue du PNJ. Appuie sur **T** pour comparer les deux modes de peau. | La dernière tenue validée revient automatiquement. **R** restaure le look de départ et efface la sélection. |

**Trois idées à essayer** · **Jobs → 028 Club DJ**, **Jobs → 125 Yacht captain** ou **Pedestrians → 170 Street artist**. Le numéro correspond à la ligne affichée dans le menu. Les touches **Page précédente / suivante** permettent de sauter neuf lignes à la fois.

<details>
<summary><b>Explorer les six catégories</b> · 709 entrées</summary>

| Catégorie du menu | Nombre | Exemples |
| --- | ---: | --- |
| [Recommended](CATALOGUE.md#recommended) | 2 | Vicki, Mandy |
| [Pedestrians](CATALOGUE.md#pedestrians) | 186 | Tenue de bureau, VTT, skate |
| [Jobs](CATALOGUE.md#jobs) | 180 | Hôtesse de l’air, DJ, pompière |
| [Public Services](CATALOGUE.md#public-services) | 45 | Police, patrouilles |
| [Groups](CATALOGUE.md#groups) | 9 | Cash City, Final Chapter, Guardia |
| [Missions](CATALOGUE.md#missions) | 287 | Figurantes, événements et scènes de rue |

**707 entrées proposent des tenues numérotées.** Motocross et Psychic fonctionnent uniquement en mode **Auto**. Certaines variantes se ressemblent et le jeu peut refuser des combinaisons incompatibles. [Ouvre le catalogue](CATALOGUE.md) et utilise **Ctrl + F** pour chercher un nom anglais.

</details>

## Installation

Le mod fonctionne avec GTA VI en mode histoire **1.0.2.1** (build `1794606036`), sous Windows x64, avec [ViceHook](https://github.com/ACDevkit/vicehook) déjà installé. Développé avec [VODKA](https://github.com/skuza-oss/vodka). Les autres versions du jeu sont bloquées. SixNG sert uniquement à compiler le mod.

### Installation manuelle

1. Ferme le jeu et [télécharge LuciaMorph-v0.8.1.zip](https://github.com/ssyst3mfr/lucia-morph/releases/download/v0.8.1/LuciaMorph-v0.8.1.zip).
2. Décompresse l’archive. Copie **`MorphMenu.asi`** et **`LuciaMorph.png`** depuis le dossier `mods` du ZIP à côté de `ViceHook.dll`. Sauvegarde les anciens fichiers avant de les remplacer.
3. Lance le mode histoire avec Lucia, sors du véhicule puis appuie sur <kbd>F4</kbd> ou maintiens <kbd>LB</kbd> et clique sur le stick droit.

### Installation en une commande

Ferme le jeu. Ouvre PowerShell **depuis le dossier de ton choix**. Remplace uniquement `D:\VODKA\mods` en fin de commande par le chemin complet du dossier contenant `ViceHook.dll`. Garde les guillemets autour du chemin.

```powershell
& ([scriptblock]::Create((Invoke-WebRequest -UseBasicParsing 'https://raw.githubusercontent.com/ssyst3mfr/lucia-morph/v0.8.1/install.ps1').Content)) -ModsDir 'D:\VODKA\mods'
```

La commande exécute [ce script](https://github.com/ssyst3mfr/lucia-morph/blob/v0.8.1/install.ps1). Il vérifie l’empreinte SHA-256 du ZIP et sauvegarde les deux anciens fichiers s’ils existent. Il préserve les autres mods et ta dernière sélection.

<details>
<summary><b>Vérifier le dossier et le téléchargement</b></summary>

```text
vodka/
└── mods/
    ├── ViceHook.dll         déjà présent
    ├── MorphMenu.asi        plugin
    ├── LuciaMorph.png       bannière du menu
    └── LuciaMorph.last      créé après le premier changement réussi
```

Dans le dossier de téléchargement, exécute `Get-FileHash .\LuciaMorph-v0.8.1.zip -Algorithm SHA256` et compare le résultat à [l’empreinte officielle](https://github.com/ssyst3mfr/lucia-morph/releases/download/v0.8.1/LuciaMorph-v0.8.1.zip.sha256). En cas de différence, télécharge à nouveau l’archive avant l’installation.

</details>

## Commandes

Le menu est en anglais et suit automatiquement la disposition du clavier actif dans Windows. **Windows + Espace** permet de la changer.

| Action | AZERTY | QWERTY | Manette |
|---|---|---|---|
| Ouvrir | F4 | F4 | LB + clic du stick droit |
| Fermer | F4 / Échap | F4 / Échap | B |
| Catégorie | A / E | Q / E | LB / RB |
| Modèle | ↑ / ↓ | ↑ / ↓ | Croix haut / bas |
| Tenue | ← / → | ← / → | Croix gauche / droite |
| Page | Page préc. / suiv. | Page préc. / suiv. | — |
| Rotation | W / X | Z / X | X dans un sens |
| Peau | T | T | — |
| Appliquer | Entrée | Entrée | A |
| Restaurer et oublier | R | R | Y dans le menu |

<details>
<summary><b>Voir la position des touches</b> · AZERTY et QWERTY</summary>

![Position des touches de catégorie et de rotation](keys.svg)

</details>

## Dépannage

<details>
<summary><b>F4 ne répond pas ou la bannière manque</b></summary>

Ferme la console ViceHook. Vérifie la version du jeu, le dossier mods et les conflits de touches, notamment avec Leonida Undead qui utilise aussi F4 par défaut. Cherche `Lucia Morph 0.8.1` dans `ViceHook.log`. Si le titre apparaît seul, remets `LuciaMorph.png` à côté du plugin.

</details>

<details>
<summary><b>L’aperçu est masqué, la tenue est refusée ou la peau change</b></summary>

Le mannequin est placé dans le monde du jeu. Essaie dehors, loin des murs. Entrée permet de tenter l’application directe. Le mod vérifie la présence des vêtements et tente de rétablir ton apparence si le contrôle échoue.

Appuie sur **T** pour comparer **Lucia’s skin** et **NPC skin**. Les tatouages, la silhouette et le raccord du cou peuvent varier selon les pièces. Depuis la tenue 01, appuie sur **←** pour essayer **Auto**. La tenue choisie par le jeu peut varier entre deux parties.

</details>

<details>
<summary><b>Ma tenue ne revient pas ou je veux repartir de zéro</b></summary>

Valide une tenue numérotée. Au lancement suivant, laisse Lucia à pied pendant environ quatre secondes. Ouvrir F4 avant la fin du délai annule la reprise pour cette session. Vérifie que le mod peut écrire dans son dossier. La sélection est partagée entre les sauvegardes de cette installation.

**R / Y** dans le menu efface le choix mémorisé. En cas de difficulté au démarrage, ferme le jeu et déplace `LuciaMorph.last` hors de mods. Si le souci persiste, retire aussi `MorphMenu.asi`.

</details>

<details>
<summary><b>Mettre à jour, revenir en arrière ou désinstaller</b></summary>

Pour une mise à jour, utilise la commande de la nouvelle version une fois le jeu fermé. Pour revenir en arrière, récupère les deux fichiers du dossier `LuciaMorph-backup-…` et retire leurs extensions `.bak`. Pour désinstaller, restaure Lucia avec **R**, ferme le jeu, puis supprime uniquement `MorphMenu.asi`, `LuciaMorph.png` et l’éventuel `LuciaMorph.last`.

</details>

[Signaler un problème](https://github.com/ssyst3mfr/lucia-morph/issues/new) en précisant la version du jeu, le clavier, la catégorie, le numéro de ligne, la tenue et la peau. Retire les chemins personnels des extraits de `ViceHook.log`.

[Compilation](BUILD.md) · [Historique](../CHANGELOG.md) · [Licence MIT](../LICENSE) · [Crédits](../NOTICE.md)

<sub>Mod indépendant de syst3m pour le mode solo, sans affiliation avec Rockstar Games ou Take-Two Interactive. Couverture illustrée générée par IA et schéma du menu. Le rendu en jeu varie selon le modèle.</sub>
