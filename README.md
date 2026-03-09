# EditeurPlayerAudio

Éditeur et lecteur audio WAV en C++17 avec interface graphique SFML.

## Fonctionnalités

### Effets Audio
- **Cut** - Couper une section
- **Copy/Paste** - Copier/coller des sections
- **Mute** - Supprimer l'audio d'une section
- **Amplify** - Amplifier l'audio
- **Fade In/Out** - Fondus d'entrée et de sortie
- **Normalize** - Normaliser le volume
- **Reverse** - Inverser l'audio
- **Speed** - Modifier la vitesse
- **Mix** - Mixer avec un autre fichier WAV
- **Echo** - Ajouter un écho

### Lecture
- **Play/Stop/Restart** - Contrôles de base
- **Panoramisation** - Balance gauche/droite
- **Vu-mètre** - Visualisation du niveau audio en temps réel
- **Timeline** - Affichage temps écoulé/total

## Prérequis

- Visual Studio 2022
- C++17
- Git

## Installation

### 1. Cloner le repo

### 2. Installer vcpkg

### 3. Installer les dépendances

### 4. Ajouter les ressources
Créer le dossier `resources/` et ajouter `arial.TTF`

### 5. Compiler
Ouvrir `EditeurAudio.sln` dans Visual Studio 2022 et appuyer sur F5

## Utilisation

1. Lancer l'application
2. Sélectionner un fichier WAV
3. Utiliser les boutons pour la lecture
4. Utiliser la console pour appliquer des effets

**Commandes console :** `1-13` pour les effets, `history`, `clear`, `quit`

## License

MIT