# Installateur Windows

L'installateur est genere automatiquement lorsqu'un tag de version `v*` est pousse sur GitHub.

## Creer une version

Depuis la branche `prototype-v0.1`, creer un tag, par exemple `v0.2.0`, puis le pousser :

```bash
git tag v0.2.0
git push origin v0.2.0
```

GitHub Actions compile la simulation pour Windows, rassemble l'executable et les DLL SFML necessaires, genere le ZIP portable et compile l'installateur Inno Setup. Les deux fichiers sont publies dans une GitHub Release.

## Installation et mise a jour

- **Installation complete** : installe les fichiers du programme dans le dossier choisi.
- **Mettre a jour** : selectionne le dossier de l'installation existante et remplace les fichiers du programme.
- Les donnees utilisateur doivent etre conservees dans `%LOCALAPPDATA%\SimulationDeLaVie`, hors du dossier du programme. L'installateur ne supprime pas ce dossier.

Pour mettre a jour, telecharger le dernier fichier `Simulation-de-la-vie-Setup.exe` depuis la page Releases puis choisir « Mettre a jour une installation existante ».

La publication n'a pas lieu a chaque commit : elle est declenchee par un tag de version.
