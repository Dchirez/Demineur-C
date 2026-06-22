# Démineur en C

Reproduction du jeu du **Démineur** jouable en console, écrite en C.

## Fonctionnalités

- Génération dynamique d'une grille 15×15 avec répartition aléatoire des mines (ratio paramétrable).
- **Zone sécurisée** : la grille est générée au premier clic pour garantir une première case sans mine.
- Révélation en cascade des cases vides adjacentes (récursive).
- Pose et retrait de drapeaux par coordonnées.
- Affichage coloré (codes ANSI) et mode debug pour visualiser les mines.
- Détection automatique de victoire / défaite.

## Commandes en jeu

| Commande | Action |
|----------|--------|
| `r x y`  | Révéler la case (x, y) |
| `f x y`  | Poser / retirer un drapeau |
| `d`      | Afficher la grille en mode debug |
| `h`      | Afficher l'aide |
| `q`      | Quitter |

## Compilation & exécution

```bash
gcc -o demineur main.c
./demineur
```

Ou via CMake (projet CLion) :

```bash
cmake -B build && cmake --build build
```
