# Riassunto Teorico — Laboratorio 1 Dicembre 2026

Riferimenti: `Esercitazione_Computer_Graphics_1_12_2026.pdf`, `Strutture_Object_Instance_Phong_Cubemap.pdf`, `Texture_OpenGL_Concetti_e_Laboratorio.pdf` e `Mesh_Introduzione_OBJ.pdf`.

---

## 1. Mesh Poligonali, Attributi GPU e Formato `.obj`

- **Geometria vs Topologia:** una mesh approssima una superficie 3D tramite **Vertici** (dove sono i punti), **Spigoli** (collegamenti) e **Facce** (poligoni, tipicamente triangoli perché ogni triangolo è sempre planare ed è la forma standard per la rasterizzazione).
- **Mesh indicizzate su GPU (`Geometry`):** invece di ripetere vertici uguali, si memorizzano gli attributi in **4 VBO** distinti (`aPosition`, `aColor`, `aNormal`, `aTexCoord`), gli indici dei triangoli in **1 EBO**, e lo stato di collegamento in **1 VAO**, disegnando con `glDrawElements()`.
- **Normali di faccia vs normali ai vertici:** la normale di faccia è il prodotto vettoriale dei due lati (`e1 × e2` normalizzato) e dipende dal *winding* (ordine dei vertici). Per ottenere **smooth shading** si fa la media delle normali delle facce adiacenti sul vertice; per **spigoli vivi** o cuciture UV (es. cubo o cilindro) si duplicano le posizioni creando vertici OpenGL distinti con normali/UV diverse.
- **Formato Wavefront `.obj`:** file testuale con posizioni (`v`), UV (`vt`), normali (`vn`), materiali (`mtllib`/`usemtl`) e facce (`f v/vt/vn`) i cui **indici partono da 1** (e possono essere indipendenti tra posizione, UV e normale). Assimp legge il `.obj`, triangola eventuali facce >3 lati e costruisce `MeshData` compatibile con OpenGL.

---

## 2. Architettura `Scene → Object → Instance → Geometry` e Indici

- **Gerarchia e trasformazioni:** `Geometry` contiene i buffer GPU condivisi; `Instance` è una parte visibile con materiale e matrice locale; `Object` raggruppa più parti con una trasformazione globale. La matrice del mondo completa (inclusa l'importazione OBJ) è:
  $$M_{\text{world}} = M_{\text{Object}} \cdot M_{\text{normalizzazione}} \cdot M_{\text{Assimp}} \cdot M_{\text{Instance}}$$
- **Indice globale vs indice locale:**
  - `addInstance()` crea un nuovo `Object` con 1 `Instance` e restituisce l'**indice globale** della `Instance` nella scena (usato da `scene.instance(flat)` e da `ownerOf(flat)` per risalire all'`Object`).
  - `addPart(objectIndex, ...)` aggiunge una parte a un `Object` già esistente e restituisce l'**indice locale** dentro `object.instances[local]` (0, 1, 2...). **Non va mai confuso** con l'indice globale.
- **Attenzione ai riferimenti di `std::vector`:** poiché `addPart()` fa `push_back` su `object.instances`, il vector può riallocare in memoria invalidando eventuali reference (`Instance&`) presi prima. Va sempre recuperato il riferimento *dopo* aver aggiunto le parti.

---

## 3. Picking, Spostamento e Quattro Viste

- **Ray picking tramite anchor:** invece di testare tutti i triangoli di tutte le mesh, ogni `Object` ha un'ancora (il suo pivot, calcolabile al centro del bounding box con `centerObjectPivot()`). L'ancora viene proiettata su schermo e il cursore seleziona la più vicina entro una soglia in pixel.
- **Spostamento (`G` + mouse):** si lancia un raggio dal cursore, lo si interseca con il piano passante per l'ancora nella vista attiva (`ViewportManager`: 1 vista prospettica + 3 ortografiche XY/XZ/YZ con `F5`), e la differenza `deltaWorld` viene trasformata nello spazio locale per aggiornare `position` e ricostruire `modelMatrix`.

---

## 4. Modello di Illuminazione di Phong (T01)

- **Perché Phong nel fragment shader:** a differenza del *Flat* (1 normale per faccia) e del *Gouraud* (luce calcolata ai vertici e poi interpolata, che perde i riflessi speculari piccoli), **Phong** interpola le normali sul triangolo e calcola la luce **per ogni frammento**.
- **Vettori e contributi:** per ogni frammento si normalizzano `L` (verso la luce), `V` (verso la camera) e `R = reflect(-L, N)` (riflessione ideale di `-L` attorno a `N`):
  - **Ambientale:** luce di base costante (`0.18`).
  - **Diffuso (Lambert):** `max(dot(N, L), 0.0)` (`0.82`), proporzionale al coseno dell'angolo tra normale e luce.
  - **Speculare:** `pow(max(dot(R, V), 0.0), shininess)`, valutato **solo se Lambert > 0** (le superfici opposte alla luce non devono avere riflessi speculari); `shininess` controlla quanto è concentrato o ampio il riflesso.

---

## 5. Texture 2D in OpenGL: UV, Wrapping, Filtering, Mipmap (T02)

- **Tre spazi distinti:** **Spazio 3D** (posizione del vertice `(x, y, z)`), **Spazio UV** (coordinate `[0, 1]²` nella texture) e **Spazio immagine** (pixel del framebuffer). La GPU interpola le UV in modo prospetticamente corretto su ogni triangolo.
- **Wrapping (`S`, `T`):** decide cosa succede con UV fuori da `[0, 1]` (es. per il tiling `vUV * uUvTiling`): `GL_REPEAT` ripete il motivo, `GL_CLAMP_TO_EDGE` estende il bordo.
- **Filtering e Mipmap:** `GL_NEAREST` sceglie il texel più vicino (effetto pixelato), `GL_LINEAR` fa interpolazione bilineare. Da lontano molti texel cadono in un solo pixel causando **aliasing** (sfarfallio): le **Mipmap** (`glGenerateMipmap`) sono versioni pre-scalate `N×N, N/2×N/2, ...` e con `GL_LINEAR_MIPMAP_LINEAR` (filtro trilineare) eliminano lo sfarfallio.
- **Pipeline CPU → GPU → Shader:** `stbi_load` legge l'immagine in RAM (eventualmente con flip verticale coerente con le UV), `glTexImage2D` la carica nella GPU, `stbi_image_free` libera la RAM, `glActiveTexture(GL_TEXTURE0)` + `glBindTexture` la collegano alla **texture unit 0** (è l'indice della unit che si passa al `sampler2D`, non l'ID OpenGL della texture!).

---

## 6. Cubemap e Skybox (T03a / T03b)

- **Campionamento direzionale:** una cubemap (`GL_TEXTURE_CUBE_MAP`) raccoglie 6 immagini (`+X, -X, +Y, -Y, +Z, -Z`) caricate **senza flip verticale** su `GL_TEXTURE_CUBE_MAP_POSITIVE_X + i` e campionate con `samplerCube` tramite un vettore **direzione 3D** (`normalize(vDirection)`), usando `GL_CLAMP_TO_EDGE` su tutti e 3 gli assi `S, T, R` per evitare cuciture sugli spigoli.
- **Matrice di vista senza traslazione e depth buffer:** nello skybox si azzera la traslazione della camera mantenendo solo la rotazione (così il cielo ruota ma non si avvicina mai) e non si scrive nel depth buffer (così resta sempre dietro a tutta la scena).

---

## 7. Righe di codice utili (Script rapido)

```cpp
// --- GEOMETRIE E OGGETTI COMPOSTI (addInstance + ownerOf + addPart) ---
const std::size_t geoId = scene.addGeometry(ShapeGenerator::sphere());
const std::size_t instGlobal = scene.addInstance(geoId, "Parte1");
const std::size_t objId = scene.ownerOf(instGlobal);
Object& obj = scene.object(objId);

const std::size_t partLocal = scene.addPart(objId, geoId2, "Parte2");
Instance& part = obj.instances[partLocal];
part.setTRS(glm::vec3(x, y, z), glm::vec3(rx, ry, rz), glm::vec3(sx, sy, sz));
part.material.diffuseColor = glm::vec3(r, g, b);

// --- CUBEMAP / SKYBOX (Skybox.h) ---
stbi_set_flip_vertically_on_load(0);
int w = 0, h = 0, comp = 0;
unsigned char* pixels = stbi_load(path.c_str(), &w, &h, &comp, 3);
glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGB8, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels);
stbi_image_free(pixels);
```

```glsl
// --- ILLUMINAZIONE PHONG + TEXTURE 2D (shaders/objects.frag) ---
vec4 base = (uUseUniformColor != 0) ? vec4(uObjectColor, vertexColor.a) : vertexColor;
base.rgb *= uDiffuseColor;
if (uUseTexture != 0) {
    base *= texture(uDiffuseTexture, vUV * uUvTiling);
}

vec3 N = normalize(vNormal);
vec3 L = normalize(uLightPosition - vWorldPosition);
vec3 V = normalize(uCameraPosition - vWorldPosition);
vec3 R = reflect(-L, N);

float lambert = max(dot(N, L), 0.0);
float spec = (lambert > 0.0) ? pow(max(dot(R, V), 0.0), max(uShininess, 1.0)) : 0.0;
float lightFactor = 0.18 + 0.82 * lambert;
vec3 specularColor = 0.40 * uSpecularColor * spec;
FragColor = vec4(base.rgb * lightFactor + specularColor, base.a);

// --- CAMPIONAMENTO CUBEMAP (shaders/skybox.frag) ---
FragColor = texture(uSkybox, normalize(vDirection));
```
