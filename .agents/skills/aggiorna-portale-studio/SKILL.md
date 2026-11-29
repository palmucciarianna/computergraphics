---
name: aggiorna-portale-studio
description: >-
  Procedura completa per integrare nuovi materiali didattici (PDF, slide, appunti, laboratori) nel portale web Computer Graphics Hub (portal/data/materials.json e portal/data/study.json). Usare ogni volta che l'utente aggiunge nuovi file in cartella.
---

# Aggiorna Portale Studio — Procedura Operativa

Quando l'utente segnala che ha caricato nuovi materiali o chiede di aggiornare il sito con nuovi argomenti:

## 1. Rilevamento dei nuovi file
- Esegui `git status -u` per individuare file nuovi o modificati nelle cartelle del corso (`modellazione geometrica/`, `pipeline rendering grafico/`, `OpenGL+GLSL/`, `intro/`, `progetti/`, `computer graphics 25:26/`).
- Controlla quali file PDF non sono ancora presenti in `portal/data/materials.json`.

## 2. Registrazione in `portal/data/materials.json`
Per ogni nuovo PDF trovato:
- Non spostare e non duplicare il file originale.
- Aggiungi una voce in `portal/data/materials.json` con i campi:
  - `id`: identificativo univoco derivato dal path;
  - `title`: titolo leggibile;
  - `filename`: nome esatto del file;
  - `relPath`: percorso relativo dalla root del repository;
  - `category`: categoria coerente (es. `Modellazione Geometrica`, `Pipeline Rendering Grafico`, `OpenGL & GLSL`, `Introduzione & Geometria`, `Progetti & Esame`);
  - `tags`: lista di tag pertinenti;
  - `size`: dimensione leggibile (es. `741 KB`, `2.1 MB`);
  - `description`: breve descrizione didattica;
  - `academicYear`: `"2026/2027"` (o `"2025/2026"` per archivio).

## 3. Creazione/Aggiornamento modulo in `portal/data/study.json`
Leggi il contenuto del nuovo PDF/materiale (usando `read_file`) e aggiungi un nuovo modulo in `modules` dentro `portal/data/study.json` (oppure aggiorna un modulo esistente se è un'estensione dello stesso argomento).

Struttura richiesta per ogni modulo:
- `id`, `badge`, `badgeColor` (`cyan` | `purple` | `emerald` | `amber`), `title`, `subtitle`, `note`, `relatedPdf` (percorso relativo al PDF).
- `sections`: array di sezioni, ciascuna con `id`, `title` e `blocks` usando i tipi supportati da `portal/assets/js/study.js`:
  - `text` (con `title` opzionale e `text` con supporto a `**grassetto**`, `` `codice` `` e LaTeX inline `\(...\)`),
  - `list` (`items`, `title` opzionale),
  - `formula` (`latex` con `\[...\]`),
  - `code` (`code`),
  - `example` (`title`, `text`),
  - `integration` (`title`, `text`),
  - `sintesi` (`title`, `text` — risposta breve da ripetere per l'orale),
  - `table` (`headers`, `rows`).
- `quizzes`: almeno 1 quiz con domande a scelta multipla (4 opzioni) e/o Vero/Falso (`["Vero", "Falso"]`), indice `answer` (0-based) e `explanation` dove utile.
- `checklist` (opzionale): gruppi di autoverifica per il ripasso.

## 4. Aggiornamento UI & Verifica
- Se il numero di moduli in `portal/data/study.json` cambia, aggiorna il badge in `portal/index.html` (`<span>Studio & Quiz</span><span class="nav-badge" ...>N Moduli</span>`).
- Verifica con `python3` che `portal/data/materials.json` e `portal/data/study.json` siano JSON validi e che tutti i `relPath` / `relatedPdf` esistano su disco.
