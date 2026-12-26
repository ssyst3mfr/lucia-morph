<p align="center">
  <img src="cover.png" width="100%" alt="Lucia Morph • dev by syst3m — illustration de couverture">
</p>

<h1 align="center">Change de look, garde le visage de Lucia.</h1>

<p align="center">Porte le corps et la tenue de n’importe quel PNJ dans le mode histoire de GTA VI, avec la tête de Lucia.<br>Vérifie le résultat sur un mannequin en direct, règle la peau, puis compose tes propres tenues pièce par pièce.</p>

<p align="center">
  <a href="https://github.com/ssyst3mfr/lucia-morph/releases/download/v0.9.1/LuciaMorph-v0.9.1.zip"><img src="download-fr.svg" width="242" alt="Télécharger Lucia Morph v0.9.1 ZIP"></a>
  <a href="CATALOGUE.md"><img src="browse-fr.svg" width="242" alt="Catalogue des 709 entrées"></a>
  <a href="https://ko-fi.com/ssyst3m" title="Tu veux me soutenir ? Paie-moi un café"><img src="support-fr.svg" width="242" alt="Tu veux me soutenir ? Paie-moi un café"></a>
</p>

<p align="center"><b>Windows x64</b> &nbsp; · &nbsp; GTA VI <b>1.0.2.1</b> &nbsp; · &nbsp; <a href="https://github.com/ACDevkit/vicehook">ViceHook</a> requis</p>

<p align="center"><a href="../README.md">English</a> · <a href="#installation">Installation</a> · <a href="#commandes">Commandes</a> · <a href="#dépannage">Dépannage</a> · <a href="https://github.com/ssyst3mfr/lucia-morph/releases/tag/v0.9.1">Notes de version</a></p>

## Nouveautés de la 0.9.1

- **Réparation d’une Lucia invisible.** Si une sauvegarde la charge sans tête, le mod lui rend sa tête et son corps et garde les vêtements qu’elle porte encore. **Restore Lucia** fait la même chose à la demande.
- **Son look la suit.** Quand tu joues Jason et que Lucia te rejoint, ou quand tu reprends Lucia, le mod remet le dernier look appliqué si le jeu l’a retiré.

La version 0.9.0 a apporté :

- **Le vrai corps du PNJ.** Chaque modèle donne à Lucia sa silhouette et sa tenue, lues sur le PNJ exact, tandis que Lucia garde sa tête et sa taille. Le look tient après un changement de tenue, un passage en magasin ou un rechargement.
- **Outfit Maker.** Parcours 5 476 vêtements, accessoires et options beauté (21 595 variantes de couleur) par rubrique et catégorie. Clique sur un article pour l’essayer sur le mannequin, choisis une couleur dans les pastilles, puis appuie sur **Apply to Lucia**.
- **Remove all clothes.** Un clic retire tous les vêtements, y compris ceux du PNJ, pour partir d’un corps nu. La tête, la peau, la silhouette, les cheveux, le maquillage, les tatouages et les piercings restent. **Undo** remet le look précédent.
- **Un nouveau menu.** Une présentation plus claire, utilisable à la souris, un mannequin en direct à droite, une recherche en anglais ou en français, des favoris, des curseurs de teinte de peau et une barre de cadrage.

## Premier essayage

À pied avec Lucia, appuie sur **F4**. Le menu s’ouvre à gauche ; le mannequin à droite montre ce que tu vas obtenir. Le menu est en anglais.

<p align="center">
  <img src="menu-models.png" width="49%" alt="Menu Lucia Morph : liste des modèles, choix de la tenue, réglages de peau et Apply look">
  <img src="menu-outfit-maker.png" width="49%" alt="Outfit Maker : rubriques, catégories, articles, pastilles de couleur et Remove all clothes">
</p>
<p align="center"><sub>Disposition du menu. En jeu, la moitié droite affiche le mannequin en direct.</sub></p>

1. Commence dans **Featured** avec **Vicki** (15 tenues) ou **Mandy** (9). Utilise **‹ ›** à côté de *Outfit 3 of 9* pour parcourir les variantes.
2. Dans **Skin**, choisis **Lucia** pour garder la peau de Lucia ou **NPC** pour celle du PNJ. Fais glisser les curseurs pour ajuster la teinte, ou active **Auto match**.
3. Appuie sur **Apply look**. Ton choix revient tout seul à la prochaine partie avec Lucia. **Restore Lucia** remet son apparence d’origine.
4. Ouvre **Outfit Maker** pour changer une pièce à la fois. **Remove all clothes** te donne une base propre. Les articles cliqués ne changent que le mannequin jusqu’à **Apply to Lucia**.

**Tu cherches quelque chose ?** Appuie sur **Ctrl + F** et tape *DJ*, *police*, *bikini* ou *plage*. La recherche marche en français et en anglais. Appuie sur **F** ou sur l’étoile pour ajouter un modèle aux **Favorites**.

<details>
<summary><b>Explorer les onglets</b> · 709 entrées</summary>

| Onglet | Nombre | Exemples |
| --- | ---: | --- |
| [Featured](CATALOGUE.md#recommended) | 2 | Vicki, Mandy |
| [City](CATALOGUE.md#pedestrians) | 186 | Tenue de bureau, VTT, skate |
| [Jobs](CATALOGUE.md#jobs) | 180 | Hôtesse de l’air, DJ, pompière |
| [Services](CATALOGUE.md#public-services) | 45 | Police, patrouilles |
| [Groups](CATALOGUE.md#groups) | 9 | Cash City, Final Chapter, Guardia |
| [Story](CATALOGUE.md#missions) | 287 | Figurantes, événements et scènes de rue |
| Favorites | — | Les modèles que tu as mis en favori |

Certaines variantes se ressemblent et le jeu peut refuser des combinaisons incompatibles. [Ouvre le catalogue complet](CATALOGUE.md).

</details>

## Installation

Le mod fonctionne avec GTA VI en mode histoire **1.0.2.1** (build `1794606036`), sous Windows x64, avec [ViceHook](https://github.com/ACDevkit/vicehook) déjà installé. Développé avec [VODKA](https://github.com/skuza-oss/vodka). Les autres versions du jeu sont bloquées. [ExtendedShops](https://github.com/iMex6K/ExtendedShops) est facultatif : s’il est installé, ses styles apparaissent dans Outfit Maker.

### Installation manuelle

1. Ferme le jeu et [télécharge LuciaMorph-v0.9.1.zip](https://github.com/ssyst3mfr/lucia-morph/releases/download/v0.9.1/LuciaMorph-v0.9.1.zip).
2. Décompresse l’archive. Copie **`MorphMenu.asi`** et **`LuciaMorph.png`** depuis le dossier `mods` du ZIP à côté de `ViceHook.dll`. Sauvegarde les anciens fichiers avant de les remplacer.
3. Lance le mode histoire avec Lucia, sors du véhicule puis appuie sur <kbd>F4</kbd> ou maintiens <kbd>LB</kbd> et clique sur le stick droit.

### Installation en une commande

Ferme le jeu. Ouvre PowerShell **depuis le dossier de ton choix**. Remplace uniquement `D:\VODKA\mods` en fin de commande par le chemin complet du dossier contenant `ViceHook.dll`. Garde les guillemets autour du chemin.

```powershell
& ([scriptblock]::Create((Invoke-WebRequest -UseBasicParsing 'https://raw.githubusercontent.com/ssyst3mfr/lucia-morph/v0.9.1/install.ps1').Content)) -ModsDir 'D:\VODKA\mods'
```

L’[installeur](https://github.com/ssyst3mfr/lucia-morph/blob/v0.9.1/install.ps1) vérifie l’empreinte SHA-256 du ZIP et sauvegarde l’ancien plugin et la bannière avant la mise à jour. Il garde ton look enregistré, ViceHook et tes autres mods.

## Commandes

Tout le menu se clique. Fais glisser le mannequin pour le déplacer. Le clavier et la manette marchent toujours :

| Action | QWERTY | AZERTY | Manette |
|---|---|---|---|
| Ouvrir / fermer | F4 | F4 | LB + clic stick droit / B |
| Changer d’onglet | Q / E | A / E | LB / RB |
| Choisir un modèle ou un article | ↑ / ↓ | ↑ / ↓ | Croix haut / bas |
| Changer de tenue ou de couleur | ← / → | ← / → | Croix gauche / droite |
| Sauter une page | Page préc. / suiv. | Page préc. / suiv. | — |
| Tourner le mannequin | Z / X | W / X | — |
| Rechercher | Ctrl + F | Ctrl + F | — |
| Favori | F | F | — |
| Changer la base de peau | T | T | — |
| Appliquer | Entrée | Entrée | A |
| Retour aux modèles (Outfit Maker) | Retour arrière | Retour arrière | B |

Les indications suivent la disposition clavier Windows de la fenêtre active. Change-la avec **Win + Espace**.

## Dépannage

<details>
<summary><b>F4 ne fait rien ou la bannière manque</b></summary>

Ferme la console ViceHook. Vérifie qu’il n’y a pas de dossier mods imbriqué, d’ASI en double ou un autre mod sur F4. Cherche `Lucia Morph 0.9.1` dans `ViceHook.log`. Vérifie la version du jeu et de ViceHook. Garde `LuciaMorph.png` à côté de l’ASI, sinon un titre texte s’affiche.

</details>

<details>
<summary><b>Le mannequin est caché, la tenue est refusée ou le corps semble faux</b></summary>

Le mannequin se tient à un endroit fixe et le menu règle l’heure sur midi tant qu’il est ouvert. L’heure, la date et la pause reviennent à la fermeture. Si un modèle ne se charge pas, le mannequin montre sa tenue sans le profil de corps du PNJ, et `ViceHook.log` l’indique. Le mod vérifie chaque changement et remet ton look précédent si le jeu le refuse.

La peau **Lucia** garde la peau de Lucia ; **NPC** garde celle du PNJ. Compare les deux pour les raccords et les tatouages.

</details>

<details>
<summary><b>Ma sélection a disparu ou je veux la réinitialiser</b></summary>

Applique un look et attends la confirmation. Au lancement suivant, laisse Lucia à pied quelques secondes avant d’ouvrir le menu. Le dossier mods doit être accessible en écriture. Le dernier look est commun à toutes les sauvegardes de cette installation.

Pour réinitialiser, appuie sur **Restore Lucia**. Si le jeu ne démarre plus, ferme-le et sors `LuciaMorph.last` du dossier mods. Si le problème continue, sors aussi `MorphMenu.asi`.

</details>

<details>
<summary><b>Lucia est invisible, ou n’a plus de tête ou de corps</b></summary>

La sauvegarde a sans doute gardé le look d’un mod qui n’est plus installé : le jeu charge alors Lucia sans les morceaux qu’il ne trouve plus. Tout mod qui change les personnages peut en être la cause.

1. Installe Lucia Morph 0.9.1 ou plus récent et charge la sauvegarde.
2. Reste à pied avec Lucia une dizaine de secondes. Si sa tête manque, le mod remet seulement les morceaux absents et l’affiche à l’écran.
3. Si rien ne se passe, appuie sur **F4**, puis sur **Restore Lucia**.
4. Quand elle est redevenue normale, sauvegarde dans un **nouvel emplacement** et garde l’ancien.

Si ça ne marche pas, charge une sauvegarde faite avant l’installation de l’autre mod. Lucia Morph ne modifie jamais Jason, il ne peut donc pas le réparer. Cette réparation n’a été vérifiée que hors du jeu : [dis-nous](https://github.com/ssyst3mfr/lucia-morph/issues/new) si elle marche, avec les lignes `repair` de `ViceHook.log`.

</details>

<details>
<summary><b>Mettre à jour, revenir en arrière ou désinstaller</b></summary>

Pour mettre à jour, lance l’installeur de la nouvelle version, jeu fermé. Pour revenir en arrière, remets les deux fichiers du dossier `LuciaMorph-backup-…` et retire leur extension `.bak`. Pour désinstaller, appuie sur **Restore Lucia**, puis **sauvegarde ta partie** avant de fermer le jeu : la sauvegarde garde le look que Lucia porte à ce moment-là. Ferme ensuite le jeu et supprime seulement `MorphMenu.asi`, `LuciaMorph.png` et les fichiers `LuciaMorph.last*`. Garde les dépendances partagées.

</details>

[Signale un problème](https://github.com/ssyst3mfr/lucia-morph/issues/new) avec la version du jeu, la disposition clavier, le modèle, la tenue, le mode de peau et les lignes utiles de `ViceHook.log`. Retire tes chemins personnels avant.

## Développement et crédits

[Compiler et tester](BUILD.md) · [Journal des versions](../CHANGELOG.md) · [GPL-3.0-or-later](../LICENSE) · [Crédits et dépendances](../NOTICE.md)

Disposition des contrôles de corps, pose de l’aperçu et mesures de peau : **KLVS and Z-ROX**, via le ModMee Character Editor (GPL-3.0-or-later). Catalogue de vêtements : Kerosene (MIT), via VISE. Merci à ViceHook, VISE, SixNG et MinHook.

<sub>Fait par <a href="https://github.com/ssyst3mfr">syst3m</a> pour un usage solo. Projet de fan indépendant, sans lien avec Rockstar Games ou Take-Two Interactive. La couverture est une illustration générée par IA. Les images du menu sont rendues par le code de dessin du mod avec un mannequin de substitution. Le résultat en jeu dépend du modèle choisi.</sub>
