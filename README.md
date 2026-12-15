# Simulation de la vie

Prototype C++20 en 2D : un bac a sable de particules atomiques avec affichage temps reel et panneau de statistiques.

> **Portee scientifique :** cette premiere version est un modele pedagogique simplifie. Les particules, interactions et liaisons ne constituent pas une simulation quantique ni une reproduction exacte de la chimie reelle. Les regles seront progressivement remplacees par des modeles mieux documentes.

## Objectifs de la version 0.1

- Simulation 2D avec integration temporelle stable.
- Elements de depart : hydrogene, carbone, azote et oxygene.
- Interactions locales, collisions, liaisons simplifiees et limites de valence.
- Affichage des particules, liaisons, energie et statistiques.
- Pause, reprise, reinitialisation et ajout de particules.

## Technologies

- C++20
- SFML 2.5 ou 2.6 (fenetre, dessin et evenements)
- CMake 3.20+

## Compilation

Installe un compilateur C++20, CMake et SFML 2.5/2.6, puis :

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Lance ensuite `simulation-de-la-vie` (ou `simulation-de-la-vie.exe` sous Windows) depuis le dossier de compilation.

### Windows

Tu peux installer SFML avec vcpkg :

```powershell
vcpkg install sfml
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="C:/chemin/vers/vcpkg/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release
```

Si CMake ne trouve pas SFML, indique `SFML_DIR` ou configure le prefix de vcpkg.

## Commandes

- `Espace` : pause / reprise
- `R` : reinitialiser le monde
- `1` : ajouter de l'hydrogene
- `2` : ajouter du carbone
- `3` : ajouter de l'azote
- `4` : ajouter de l'oxygene
- `Echap` : quitter

## Organisation

- `include/` : types et interfaces
- `src/` : moteur, rendu et point d'entree
- `tests/` : tests du modele

## Feuille de route

1. Stabiliser le moteur de particules et les mesures.
2. Formaliser les liaisons et reactions avec des regles chimiques explicites.
3. Ajouter temperature, energie et environnement.
4. Etudier les molecules complexes et la compartimentation.
5. Explorer des modeles prebiotiques et des systemes auto-entretenus.
6. Ajouter des modeles de cellules et d'evolution, sans supposer que la vie apparaitra automatiquement.
