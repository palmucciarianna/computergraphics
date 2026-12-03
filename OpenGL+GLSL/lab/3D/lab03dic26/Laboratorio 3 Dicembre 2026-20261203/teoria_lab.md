# Riassunto Teorico — Laboratorio 3 Dicembre 2026

Riferimenti: `Laboratorio_3_12_2026_Popolare_una_Scena_3D.pdf` e `Texture_Cubemap.pdf`.

---

## 1. Separazione `Geometry` / `Instance` / `Object` (Architettura della Scena)

- **`Geometry`**: contiene i dati pesanti sulla GPU (vertici, normali, coordinate UV, indici). Viene creata **una sola volta** per ogni forma (cubo, sfera, cilindro o mesh importata) e non è visibile da sola.
- **`Instance`**: rappresenta una singola parte visibile (es. *Tronco*, *Chioma*, *Finestra*). Non duplica i vertici, ma conserva solo un riferimento alla `Geometry`, il materiale/colore e la sua **trasformazione locale**.
- **`Object`**: è il contenitore logico che raggruppa più `Instance` (es. *Albero*, *Palazzo*, *Nissan*) e possiede una **trasformazione globale**.
- **Perché si fa così:** risparmi memoria e tempo GPU (64 palazzi × 9 parti = 576 `Instance`, ma sempre **1 sola `Geometry`** del cubo in memoria) e puoi muovere un intero oggetto composto agendo solo sull'`Object`, senza ricalcolare le singole parti.

---

## 2. Matrici di Trasformazione: Gerarchia e Pivot

- **Due livelli di trasformazione:** ogni parte viene posizionata nel mondo tramite
  $$M_{\text{world}} = M_{\text{Object}} \cdot M_{\text{Instance}}$$
  L'`Instance` decide *come* sono disposte le parti dentro l'oggetto; l'`Object` decide *dove* si trova l'intero oggetto nella scena.
- **Ruolo del `pivot`:** la matrice `Transform` calcola
  $$M = T(\text{position}) \cdot T(\text{pivot}) \cdot R_z R_y R_x \cdot S \cdot T(-\text{pivot})$$
  Traslare di `-pivot` porta il punto di ancoraggio nell'origine prima di ruotare/scalare, e `+pivot` lo riporta al suo posto.  
  **Perché è fondamentale:** mettendo il pivot **alla base** (`y = 0`) di alberi e palazzi, se scali l'oggetto esso cresce verso l'alto anziché espandersi anche sotto il terreno.

---

## 3. Costruzione Procedurale (`GeneraAmbiente`) e Riuso di `.obj` (`duplicateObject`)

- **Separazione tra *come* e *dove*:** funzioni come `creaAlbero` o `creaPalazzo` assemblano l'oggetto nel suo riferimento locale e restituiscono il suo `id`, senza sapere dove verrà collocato. Il `main` decide posizione/rotazione/scala globale con `scene.object(id).setTRS(...)`.
- **Importazione `.obj` efficiente:** chiamare `ObjLoader::loadInto()` dentro un ciclo per 64 auto rileggerebbe il file da disco 64 volte duplicando i buffer geometrici. Si carica invece **una sola volta** e si usa `Scene::duplicateObject()`: vengono copiati solo i metadati leggeri (`Object`, `Instance`, materiali), mentre gli indici continuano a puntare alle stesse `Geometry` già caricate.

---

## 4. Selezione a due livelli e Feedback Visivo

- **Picking vs GUI:** il ray picking con il mouse clicca l'anchor e seleziona l'intero `Object`; dalla GUI scegli invece la singola `Instance` (parte) dell'oggetto selezionato.
- **Evidenziazione non distruttiva:** la parte selezionata viene disegnata una seconda volta in wireframe (`GL_LINE`) con `glPolygonOffset` solo durante il render. In questo modo l'evidenziazione è puramente visiva e **non sporca né sovrascrive** il materiale reale della parte.

---

## 5. Materiali, Colore e Texture 2D (`TextureLibrary` + Tiling)

- **Moltiplicazione dei colori nello shader:** quando il colore uniforme dell'istanza è attivo, lo shader calcola `C_base = C_Instance ⊙ C_diffuso` (prodotto componente per componente), e se è attiva una texture moltiplica anche per il texel campionato.  
  **Conseguenza pratica:** per vedere il colore puro del materiale diffuso o della texture senza scurirli, `C_Instance` (o `C_diffuso`) va tenuto su bianco `(1, 1, 1)`.
- **Coordinate UV e campionamento per frammento:** ogni vertice ha coordinate `(u, v) ∈ [0, 1]²`; durante la rasterizzazione vengono **interpolate con correzione prospettica** sui triangoli così il fragment shader campiona la texture pixel per pixel (e non un colore unico per triangolo).
- **`TextureLibrary` e `Texture2D`:** `TextureLibrary::load()` funziona da cache (se una texture è già caricata, restituisce quella esistente invece di ricreare la risorsa OpenGL `Texture2D`). Durante il disegno il `Renderer` fa `bind(0)` e attiva `uUseTexture`.
- **Tiling (`GL_REPEAT`):** su superfici molto grandi (come la strada 300×300), stirare un'unica immagine la renderebbe sgranata. Scalando le coordinate `(u', v') = (k_u u, k_v v)` con wrapping `GL_REPEAT`, la texture si ripete ordinatamente mantenendo il dettaglio.

---

## 6. Cubemap e Skybox

- **Cos'è una Cubemap:** invece di campionare un'immagine 2D con `(u, v)`, `samplerCube` (`GL_TEXTURE_CUBE_MAP`) campiona un ambiente attorno alla scena usando una **direzione 3D** `d = (d_x, d_y, d_z)` che punta verso una delle **6 facce** del cubo (`px`, `nx`, `py`, `ny`, `pz`, `nz`, caricate nell'ordine `GL_TEXTURE_CUBE_MAP_POSITIVE_X + i`).
- **Caricamento vs Attivazione:** la classe `Skybox` carica le 6 immagini PNG da `textures/skybox` già alla creazione del `Renderer`; la checkbox nella GUI non carica nulla da disco, ma attiva soltanto il disegno della skybox già pronta in GPU.
- **Perché si toglie la traslazione dalla matrice di vista (`V_sky`):** la matrice di vista contiene rotazione `R` e traslazione `t`. Per lo skybox si mantiene solo `R` azzerando `t`: così **ruotando** la camera cambia la porzione di cielo osservata, ma **spostandosi** nella scena il cielo non si avvicina mai, simulando uno sfondo a distanza infinita.

---

## 7. Righe di codice utili (Script rapido)

```cpp
// --- COSTRUZIONE OGGETTO COMPOSTO (GeneraAmbiente) ---
const std::size_t objId = scene.addObject("Oggetto");
const std::size_t partId = scene.addPart(objId, geoId, "Parte");
auto& part = scene.object(objId).instances[partId];
part.setTRS(glm::vec3(x, y, z), glm::vec3(rx, ry, rz), glm::vec3(sx, sy, sz));
part.useUniformColor = true;
part.color = glm::vec3(r, g, b);

// --- POSIZIONAMENTO GLOBALE E GRIGLIA CENTRATA ---
for (int r = 0; r < N; ++r) {
    for (int c = 0; c < N; ++c) {
        const std::size_t id = GeneraAmbiente::creaOggetto(scene, geoId);
        const float x = (c - (N - 1) / 2.0f) * passo;
        const float z = (r - (N - 1) / 2.0f) * passo;
        scene.object(id).setTRS(glm::vec3(x, 0.0f, z), glm::vec3(0.0f), glm::vec3(1.0f));
    }
}
scene.object(stradaId).excludeFromAutoFit = true;

// --- IMPORTAZIONE OBJ UNA VOLTA + DUPLICAZIONE ---
ObjLoader::loadInto(scene, textures, "percorso/modello.obj", true);
const std::size_t baseId = scene.objectCount() - 1;
scene.object(baseId).visible = false;

const std::size_t copyId = scene.duplicateObject(baseId);
scene.object(copyId).visible = true;
scene.object(copyId).setTRS(glm::vec3(x, y, z), glm::vec3(0.0f), glm::vec3(1.5f));

// --- TEXTURE 2D + TILING + SKYBOX ---
auto tex = textures.load("textures/immagine.jpg");
part.color = glm::vec3(1.0f);
part.material.diffuseTexture = tex;
part.material.useTexture = true;
part.material.uvTiling = glm::vec2(ku, kv);
renderer.setSkyboxEnabled(gui.showCubemap());
```
