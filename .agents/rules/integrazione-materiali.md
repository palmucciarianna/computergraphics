---
trigger: model_decision
description: >-
  Attivare quando l'utente carica o segnala nuovi materiali, PDF, slide, laboratori o appunti nelle cartelle del corso di Computer Graphics e chiede di integrarli nel sito/portale.
---

# Regola di Integrazione Nuovi Materiali — Computer Graphics Hub

Ogni volta che vengono aggiunti nuovi file (slide PDF, appunti, laboratori o esercizi) nelle cartelle del corso (`modellazione geometrica/`, `pipeline rendering grafico/`, `OpenGL+GLSL/`, `intro/`, `progetti/`, `computer graphics 25:26/`), segui la skill `aggiorna-portale-studio` (`.agents/skills/aggiorna-portale-studio/SKILL.md`) per:

1. Individuare i file nuovi o modificati (`git status` / confronto con `portal/data/materials.json`).
2. Registrare eventuali nuovi PDF in `portal/data/materials.json` (senza spostare né duplicare i file originali).
3. Creare o aggiornare il relativo modulo di studio in `portal/data/study.json` mantenendo lo **stesso stile didattico** dei quaderni esistenti:
   - Spiegazioni chiare e rigorose con formule LaTeX (`\[...\]` / `\(...\)`) e tabelle riepilogative;
   - Esempi guidati (`example`);
   - Eventuali integrazioni teoriche chiaramente separate (`integration`);
   - Risposte sintetiche "da ripetere" per l'orale (`sintesi`);
   - Quiz interattivi (Scelta Multipla + Vero/Falso) con soluzioni e spiegazioni (`quizzes`).
4. Aggiornare il badge numerico dei moduli in `portal/index.html` se viene aggiunto un nuovo modulo.
5. Verificare che `portal/data/materials.json` e `portal/data/study.json` siano JSON validi e che tutti i percorsi relativi esistano.
