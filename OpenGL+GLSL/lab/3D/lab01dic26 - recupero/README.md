# Laboratorio 1 Dicembre 2026 — OpenGL 3D (Scena, Illuminazione, Texture e Cubemap)

Progetto C++17 / OpenGL 3.3 Core per l'esercitazione su architettura `Scene → Object → Instance → Geometry`, illuminazione di Phong, texture 2D e skybox cubemap.

---

## Struttura principale

- `Laboratorio_1_12_2026-20261201/Esercitazione1_12_2026/` — Progetto principale CMake/Makefile:
  - `src/main_geometrie.cpp` — Scena con primitive geometriche, oggetto composto (*Pianeta con anello*), modelli `.obj` e controllo illuminazione/materiali.
  - `src/main_neve.cpp` — Scena invernale dedicata (*Esercitazione_Neve*).
  - `shaders/` — Shader usati dall'eseguibile (`objects.vert`, `objects.frag`, `skybox.vert`, `skybox.frag`).
  - `include/Skybox.h` — Caricamento cubemap e rendering dello skybox.
  - `teoria_lab.md` — Riassunto teorico e snippet di riferimento.
- `shaders_compl/` — Versione completa e commentata degli shader di riferimento.
- `Laboratorio_1_12_2026-20261201/*.pdf` — Dispense dell'esercitazione (`Esercitazione_Computer_Graphics_1_12_2026.pdf`, `Strutture_Object_Instance_Phong_Cubemap.pdf`, `Texture_OpenGL_Concetti_e_Laboratorio.pdf`, `Mesh_Introduzione_OBJ.pdf`).

---

## Requisiti (macOS)

Installare le dipendenze con Homebrew:

```bash
brew install cmake glfw glm assimp
```

*(GLAD e ImGui sono già inclusi in `Laboratorio_1_12_2026-20261201/CG_OpenGL_3D_Template/dependencies_GL_GLFW/`.)*

---

## Compilazione e Avvio

Spostarsi nella cartella del progetto:

```bash
cd "Laboratorio_1_12_2026-20261201/Esercitazione1_12_2026"
```

### Con `Makefile` (consigliato)

```bash
make build   # Compila entrambi gli eseguibili (Esercitazione_Geometrie ed Esercitazione_Neve)
make run     # Compila e avvia Esercitazione_Geometrie
make neve    # Compila e avvia Esercitazione_Neve
make clean   # Rimuove build ed eseguibili
```

### Con `run.sh`

```bash
./run.sh        # Compila e avvia Esercitazione_Geometrie
./run.sh neve   # Compila e avvia Esercitazione_Neve
```

### Con `CMake` manuale

```bash
cmake -B build
cmake --build build
./Esercitazione_Geometrie   # oppure ./Esercitazione_Neve
```

> **Nota:** Il `CMakeLists.txt` copia automaticamente `shaders/` e `textures/` nella directory dell'eseguibile e copia gli eseguibili nella radice di `Esercitazione1_12_2026/`. Avviare sempre gli eseguibili da dentro `Esercitazione1_12_2026/` affinché trovino correttamente `shaders/` e `textures/`.

---

## Comandi Utili in Esecuzione

### Camera e Viste
| Tasto | Azione |
| :--- | :--- |
| `W` / `S` | Avanti / Indietro |
| `A` / `D` | Sinistra / Destra |
| `Q` / `E` | Su / Giù |
| `Frecce` | Orbita camera |
| `F5` | Alterna vista singola e **4 viste** (Prospettica + XY/XZ/YZ) |
| `F6` | Ripristina la camera iniziale (nella vista singola) |
| `TAB` | Alterna modalità di navigazione |
| `ESC` | Chiude la finestra |

### Selezione e Trasformazione Oggetti (`Object`)
| Tasto / Azione | Azione |
| :--- | :--- |
| `Click sinistro` | Seleziona l'oggetto più vicino (tramite anchor) |
| `G` + `Trascina` | Sposta l'oggetto selezionato sul piano della vista attiva |
| `1` / `2` / `3` | Seleziona l'asse attivo (`X` / `Y` / `Z`) |
| `T` | Trasla lungo l'asse attivo |
| `R` | Ruota attorno all'asse attivo |
| `H` | Scala l'oggetto |
| `Canc` (`DELETE`) | Rimuove l'oggetto selezionato |
| `SPAZIO` | Attiva/disattiva modalità Wireframe |
