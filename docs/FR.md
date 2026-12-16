![Lucia Morph, dev by syst3m](LuciaMorph.png)

# Guide français

**Lucia Morph** permet d’essayer la silhouette et les vêtements de PNJ tout en conservant le visage, les cheveux et le maquillage du personnage contrôlé. Il est conçu pour Lucia en mode histoire sur Windows x64, GTA VI **1.0.2.1** (1794606036). Il faut déjà disposer d’un chargeur fonctionnel avec [ViceHook](https://github.com/ACDevkit/vicehook). Le mod a été développé avec [VODKA](https://github.com/skuza-oss/vodka).

## Installation en une commande

Ferme le jeu. Ouvre PowerShell **depuis le dossier de ton choix**. Remplace uniquement `D:\VODKA\mods` en fin de commande par le chemin complet du dossier contenant `ViceHook.dll`. Garde les guillemets autour du chemin.

```powershell
& ([scriptblock]::Create((Invoke-WebRequest -UseBasicParsing 'https://raw.githubusercontent.com/ssyst3mfr/lucia-morph/v0.8.1/install.ps1').Content)) -ModsDir 'D:\VODKA\mods'
```

La commande exécute [ce script](../install.ps1). Il vérifie l’empreinte SHA-256 du ZIP et sauvegarde les deux anciens fichiers s’ils existent. Il préserve les autres mods et ta dernière sélection.

**Installation manuelle** — Télécharge [le ZIP de la release](https://github.com/ssyst3mfr/lucia-morph/releases/download/v0.8.1/LuciaMorph-v0.8.1.zip). Décompresse-le. Copie `MorphMenu.asi` et `LuciaMorph.png` à côté de `ViceHook.dll`. Évite de créer un dossier `mods/mods`. Tu n’as besoin ni de SixNG ni des sources pour jouer.

## Premier essai

Le menu est en anglais par défaut. Les touches suivent toujours le clavier actif, AZERTY ou QWERTY.

1. Passe sur Lucia et sors du véhicule. Ouvre le menu avec **F4** ou **LB + clic du stick droit**.
2. Dans **Recommended**, choisis Vicki ou Mandy avec ↑ / ↓. Le catalogue comporte 707 entrées dans six catégories. Certaines sont incompatibles. Les numéros distinguent les modèles qui ont le même intitulé.
3. Parcours les tenues avec ← / →. Vicki en propose 15 et Mandy 9. À gauche de la première, **Auto** utilise la tenue choisie par le jeu, qui peut varier.
4. Appuie sur **T** pour comparer la peau de Lucia et celle du PNJ. Le mod reconstruit l’aperçu avec le visage du personnage actif. Selon les pièces, la silhouette, les tatouages et les raccords peuvent changer.
5. Valide avec **Entrée / A**. La dernière sélection validée est enregistrée dans `LuciaMorph.last`. À la prochaine session, attends quelques secondes à pied avec Lucia. Ouvrir F4 pendant ce délai annule la reprise pour cette session.
6. **R / Y** dans le menu restaure l’apparence de départ et efface la reprise. **F4 / B** ferme le menu.

![Positions des touches](keys.svg)

| Action | AZERTY | QWERTY | Manette |
|---|---|---|---|
| Catégorie | A / E | Q / E | LB / RB |
| Rotation | W / X | Z / X | X dans un sens |
| Modèle | ↑ / ↓ | ↑ / ↓ | Croix haut / bas |
| Tenue | ← / → | ← / → | Croix gauche / droite |
| Page | Page précédente / suivante | Page précédente / suivante | — |
| Peau | T | T | — |

## Dépannage

- **F4 ne répond pas** — Ferme la console ViceHook. Vérifie la version du jeu, le dossier mods et les conflits de touches. Cherche `Lucia Morph 0.8.1` dans `ViceHook.log`.
- **Touches inversées** — Utilise Windows + Espace dans le jeu pour choisir la disposition active.
- **Aperçu masqué** — Le mannequin est dans la scène. Essaie dans une zone dégagée, loin des murs. Entrée permet de tenter l’application directe.
- **Tenue refusée ou incomplète** — Essaie T, une autre variante ou Auto. Le mod vérifie la présence des vêtements et refuse les combinaisons qu’il ne peut pas valider.
- **Reprise bloquée** — Ferme le jeu et déplace `LuciaMorph.last` hors de mods. Vérifie les droits d’écriture et réapplique une tenue numérotée. Le choix est partagé entre les sauvegardes de cette installation.
- **Installation interrompue** — Vérifie que le jeu est fermé et que le fichier correspond au SHA-256 de la release. Les fichiers précédents sont conservés dans le dossier de sauvegarde créé par l’installateur lors d’une mise à jour.

Pour désinstaller, restaure Lucia, ferme le jeu, puis retire uniquement `MorphMenu.asi`, `LuciaMorph.png` et le fichier `LuciaMorph.last` s’il existe encore.

[Signaler un souci](https://github.com/ssyst3mfr/lucia-morph/issues) avec la version, le modèle, la tenue, le mode de peau et les lignes pertinentes du journal, après suppression des chemins personnels.
