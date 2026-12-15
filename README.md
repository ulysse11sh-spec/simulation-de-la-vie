# Simulation de la vie — prototype 0.2

Simulation 2D C++20 d'un monde artificiel compose de particules fictives. Le but est de faire emerger des assemblages stables, puis d'etudier un premier modele de protocellule.

**Ce projet ne simule pas la chimie reelle.** Les particules, forces, temperatures et regles sont des mecanismes imaginaires propres a cette experience.

## Compiler

Dependances : C++20, CMake 3.20+ et SFML 2.5/2.6.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Sous Windows, tu peux installer SFML avec vcpkg :

```powershell
vcpkg install sfml
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="C:/chemin/vers/vcpkg/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release
```

L'application cherche une police dans `assets/DejaVuSans.ttf`, puis dans les polices systeme courantes de Windows et Linux. Si aucune n'est trouvee, la simulation tourne mais les textes ne s'affichent pas.

## Particules

| Particule | Regle |
|---|---|
| Orgen | S'attire lui-meme, attire Potrom et conduit la chaleur le long de ses liaisons. |
| Potrom | Forme des liaisons tres solides. |
| Droitium | Derive vers la droite quand il fait chaud et vers la gauche quand il fait froid. |
| Heater | Lie a Potrom, il produit de la chaleur. |
| Forcium | Tres rare ; augmente la resistance des liaisons de sa molecule aux impacts. |
| Grabium | Attire les particules proches et facilite leur retention dans un assemblage. |
| Selectium | Ne peut avoir que deux partenaires : sa molecule contient donc au maximum trois particules. Les deux partenaires doivent etre du meme type. |
| Batdium | Derive vers le bas quand la temperature augmente. |
| Brisonium | Ne se lie qu'au Forcium et rend les assemblages qui le contiennent plus fragiles. |
| Gravitron | Attire les molecules par impulsions periodiques ; ne se lie qu'a un autre Gravitron. Deux Gravitron s'attirent fortement. |
| Catalium | Catalyseur fictif : provoque une petite agitation periodique qui facilite les rencontres entre particules. |

Une molecule contenant plus de six types de particules differents reste possible, mais ses liaisons deviennent beaucoup plus fragiles.

## Premiere protocellule : regle experimentale

Le premier assemblage connecte contenant au moins cinq particules et reunissant **Grabium + Potrom + Forcium + Catalium** est declare « premiere protocellule » par le modele.

A cet instant, le programme enregistre un premier plan fonctionnel :
- **Entrees :** ressources de structure (Potrom) et transport thermique (Orgen), avec mobilite thermique si Droitium est present.
- **Sorties :** assemblages renforces ; chaleur si le groupe contient Heater lie a Potrom ; fragments si Brisonium est present.
- **Effet sur le monde :** la temperature ambiante evolue doucement vers une cible associee a la sortie de cette protocellule.
- **Optimisation :** un indicateur d'efficacite progresse avec le temps. Il s'agit d'un premier indicateur experimental, pas encore d'une evolution darwinienne ni d'une cellule biologique reelle.

Cette condition est une definition de jeu provisoire, pas une affirmation sur l'origine de la vie terrestre.

## Interface

- Survoler une particule surligne toute sa molecule.
- Cliquer sur une particule selectionne sa molecule.
- Le panneau affiche sa composition, son age et sa stabilite.
- L'age d'une molecule commence lorsque cette composition connectee apparait ; si elle se casse puis se reforme, son age repart.

### Commandes

| Touche | Action |
|---|---|
| Espace | Pause / reprise |\n| E | Activer / desactiver le mode editeur |\n| PageUp / PageDown | Doubler / diviser la vitesse du temps |
| R | Reinitialiser |
| 1 | Ajouter un melange aleatoire |
| O | Ajouter Orgen |
| 2 | Ajouter Potrom |
| 3 | Ajouter Droitium |
| 4 | Ajouter Heater |
| 5 | Ajouter Forcium |
| 6 | Ajouter Grabium |
| 7 | Ajouter Selectium |
| 8 | Ajouter Batdium |
| 9 | Ajouter Brisonium |
| 0 | Ajouter Gravitron |
| C | Ajouter Catalium |
| [ / ] | Diminuer / augmenter la temperature de 5 degres |
| Echap | Quitter |

Les particules ajoutees avec les raccourcis apparaissent au centre de la zone de simulation. En mode editeur, le clic gauche les place a l'endroit choisi. Les touches de type servent alors a choisir la particule a placer (1 = Orgen, 2 = Potrom, etc.).

## Structure du projet

- `include/particle_types.hpp` : catalogue des particules fictives.
- `include/simulation.hpp` : modeles des particules, molecules et protocellule.
- `src/simulation.cpp` : forces, liaisons, chaleur et formation des molecules.
- `src/main.cpp` : fenetre, controles, mode editeur, vitesse du temps, survol et panneau d'information.

## Prochaines etapes

1. Tester et equilibrer les parametres des particules.
2. Ajouter de vraies reactions de transformation entre particules.
3. Faire evoluer le plan entree/sortie en fonction des ressources et de la survie.
4. Introduire des membranes et une reproduction imparfaite.
5. Etudier selection, mutation et evolution des protocellules.
