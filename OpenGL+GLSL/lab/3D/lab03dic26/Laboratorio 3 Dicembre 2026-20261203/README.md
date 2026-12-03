# Popolare una Scena 3D (OpenGL + Dear ImGui + Assimp)

Progetto per il Laboratorio di Computer Graphics A.A. 2026/2027 (Esercitazione del 3 Dicembre 2026).  
Configurato con **CMake** cross-platform per **macOS**, **Windows** e **Linux** (GLAD, Dear ImGui e `stb_image.h` sono già inclusi in `dependencies_GL_GLFW/`).

---

## 1. Avvio su macOS (Apple Silicon / Intel)

### Prerequisiti
Installa le dipendenze tramite **Homebrew**:
```bash
brew install cmake glfw glm assimp
```

### Come avviare
Dalla cartella del progetto (`Laboratorio 3 Dicembre 2026-20261203`):

- **Metodo 1 — Script rapido (consigliato):**
  ```bash
  ./run.sh
  ```
- **Metodo 2 — Makefile:**
  ```bash
  make run      # compila e avvia
  make build    # compila soltanto
  make clean    # pulisce build ed eseguibile
  ```
- **Metodo 3 — CMake manuale:**
  ```bash
  cmake -B build
  cmake --build build
  ./PopolareScena3D
  ```

---

## 2. Avvio su Windows

### Prerequisiti
- **CMake** (3.16+) e **Visual Studio 2022** (con workload *Sviluppo di applicazioni desktop con C++*)
- **vcpkg** per le librerie esterne:
  ```powershell
  vcpkg install glfw3:x64-windows glm:x64-windows assimp:x64-windows
  ```

### Come avviare
Da PowerShell o Prompt dei comandi nella cartella del progetto:
```powershell
cmake -B build -DCMAKE_TOOLCHAIN_FILE=C:/percorso/a/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release
.\PopolareScena3D.exe
```
*(In alternativa puoi aprire direttamente la cartella in Visual Studio come progetto CMake o usare l'eseguibile copiato nella root del progetto / dentro `build/Release/`.)*

---

## 3. Avvio su Linux

### Prerequisiti
- **Ubuntu / Debian:**
  ```bash
  sudo apt update
  sudo apt install cmake build-essential libglfw3-dev libglm-dev libassimp-dev libgl1-mesa-dev
  ```
- **Arch Linux:**
  ```bash
  sudo pacman -S cmake base-devel glfw glm assimp
  ```

### Come avviare
```bash
cmake -B build
cmake --build build
./PopolareScena3D
```

---

## Note d'uso

- **Asset richiesti a runtime:** l'eseguibile va avviato dalla cartella che contiene `shaders/` e `textures/` (la build CMake li copia automaticamente anche accanto al binario in `build/` e nella root del progetto).
- **Importazione OBJ e Texture:** su Windows è disponibile il pulsante *Sfoglia* con il selettore file nativo; su macOS e Linux puoi incollare/digitare direttamente il percorso del file `.obj` o dell'immagine `.png`/`.jpg` nei campi di testo della GUI ImGui.

---

## Risorse Online per Modelli OBJ e Texture

- **Modelli `.obj` gratuiti:**
  - [Poly Pizza](https://poly.pizza/) — modelli low-poly puliti e leggeri, ottimi per OpenGL
  - [Kenney.nl](https://kenney.nl/assets) — pack gratuiti di città, auto, alberi e personaggi
  - [The Models Resource](https://www.models-resource.com/) — personaggi Pokémon, Mario, ecc. (spesso da convertire/esportare in `.obj` con Blender)
  - [Sketchfab](https://sketchfab.com/) — filtrando per *Downloadable* + *Free*
- **Texture 2D e Cubemap / HDRI:**
  - [Poly Haven](https://polyhaven.com/textures) — texture PBR e HDRI per skybox
  - [AmbientCG](https://ambientcg.com/) — asfalto, mattoni, erba, legno

