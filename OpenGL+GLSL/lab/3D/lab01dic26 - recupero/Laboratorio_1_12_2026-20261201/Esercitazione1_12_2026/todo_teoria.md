# Spiegazione dei TODO — Laboratorio 1 Dicembre 2026

Guida completa ai quattro punti pratici dell'esercitazione (**T01**, **T02**, **T03a**, **T03b**): teoria, richiesta della consegna e codice implementato.

---

## TODO T01 — Illuminazione di Phong

**File:** `shaders/objects.vert` e `shaders/objects.frag`

### 1. Spiegazione teorica
Nel rendering 3D esistono tre modalità principali per calcolare l'illuminazione:
- **Flat Shading (`uShadingMode == 0`)**: usa un'unica normale geometrica costante per tutto il triangolo (ricavata con `cross(dFdx(vWorldPosition), dFdy(vWorldPosition))`), producendo facce nette.
- **Gouraud Shading (`uShadingMode == 1`)**: calcola l'illuminazione **per vertice** nel vertex shader e lascia alla GPU il compito di interpolare i valori sui frammenti; è più leggero ma può perdere riflessi speculari piccoli.
- **Phong Shading (`uShadingMode == 2`)**: interpola le **normali dei vertici** (`vNormal`) lungo il triangolo e valuta il modello di illuminazione **per ogni frammento** nel fragment shader.

#### Trasformazione della normale (Vertex Shader)
Le normali non si moltiplicano semplicemente per `uModel`, perché una scala non uniforme altererebbe la perpendicolarità alla superficie. Si usa la **Normal Matrix**:
$$M_{\text{normal}} = (M_{\text{model}}^{3\times 3})^{-T} = \text{transpose}(\text{inverse}(\text{mat3}(uModel)))$$

#### Modello di illuminazione (Fragment Shader)
Per ogni frammento in coordinate mondo (`vWorldPosition`) si normalizzano i vettori:
- $\mathbf{N} = \text{normalize}(vNormal)$ — normale alla superficie.
- $\mathbf{L} = \text{normalize}(uLightPosition - vWorldPosition)$ — direzione dal frammento verso la luce.
- $\mathbf{V} = \text{normalize}(uCameraPosition - vWorldPosition)$ — direzione dal frammento verso la camera.
- $\mathbf{R} = \text{reflect}(-\mathbf{L}, \mathbf{N})$ — direzione di riflessione ideale del raggio incidente $-\mathbf{L}$ attorno a $\mathbf{N}$.

I tre contributi combinati sono:
1. **Ambientale** (`0.18`): luce di base costante per evitare ombre completamente nere.
2. **Diffuso / Legge di Lambert** (`0.82 * lambert`): $I_d = \max(0, \mathbf{N} \cdot \mathbf{L})$, proporzionale al coseno dell'angolo tra normale e luce.
3. **Speculare** (`0.40 * uSpecularColor * specular`): $I_s = \max(0, \mathbf{R} \cdot \mathbf{V})^{\alpha}$ con $\alpha = \max(uShininess, 1.0)$. Viene calcolato **solo se `lambert > 0.0`**, perché le superfici rivolte dal lato opposto alla luce non devono avere riflessi speculari.

### 2. Spiegazione della richiesta
Completare il calcolo di luce diffusa e speculare nel fragment shader (`objects.frag`) preservando le tre modalità (`Flat`, `Gouraud`, `Phong`) e assicurandosi che il vertex shader (`objects.vert`) calcoli e passi `vNormal`, `vGouraudDiffuse` e `vGouraudSpecular` (necessari anche al linking GLSL su macOS Core Profile).

### 3. Codice implementato

In `shaders/objects.vert`:
```glsl
    mat3 normalMatrix = transpose(inverse(mat3(uModel)));
    vec3 N = normalize(normalMatrix * aNormal);
    vNormal = N;

    vec3 L = normalize(uLightPosition - world.xyz);
    vec3 V = normalize(uCameraPosition - world.xyz);
    vec3 R = reflect(-L, N);

    float lambert = max(dot(N, L), 0.0);
    float specular = (lambert > 0.0)
        ? pow(max(dot(R, V), 0.0), max(uShininess, 1.0))
        : 0.0;

    vGouraudDiffuse = 0.18 + 0.82 * lambert;
    vGouraudSpecular = 0.40 * uSpecularColor * specular;
```

In `shaders/objects.frag`:
```glsl
        // T01: Flat (0) o Phong (2)
        vec3 N = (uShadingMode == 0)
            ? normalize(cross(dFdx(vWorldPosition), dFdy(vWorldPosition)))
            : normalize(vNormal);

        vec3 L = normalize(uLightPosition - vWorldPosition);
        vec3 V = normalize(uCameraPosition - vWorldPosition);
        vec3 R = reflect(-L, N);

        float lambert = max(dot(N, L), 0.0);
        float specular = (lambert > 0.0)
            ? pow(max(dot(R, V), 0.0), max(uShininess, 1.0))
            : 0.0;

        lightFactor = 0.18 + 0.82 * lambert;
        specularColor = 0.40 * uSpecularColor * specular;
```

---

## TODO T02 — Texture bidimensionali

**File:** `shaders/objects.frag`

### 1. Spiegazione teorica
Una **texture 2D** mappa un'immagine sulla superficie di una mesh senza aggiungere triangoli:
- **Spazio 3D vs Spazio UV vs Spazio immagine**: ogni vertice ha coordinate UV fisse nei VBO (tipicamente in `[0, 1]²`) che la GPU interpola in modo prospetticamente corretto sui triangoli.
- **UV Tiling (`uUvTiling`) e Wrapping**: moltiplicando `vUV * uUvTiling` si ottengono coordinate oltre `1.0`. Con `GL_REPEAT` la texture riparte da capo ogni `1.0`, ripetendosi a mosaico sulla stessa geometria; con `GL_CLAMP_TO_EDGE` viene invece esteso il bordo.
- **Filtering e Mipmap**: `GL_NEAREST` (pixelato), `GL_LINEAR` (interpolazione bilineare) e `GL_LINEAR_MIPMAP_LINEAR` (filtro trilineare su mipmap pre-scalate per evitare sfarfallio/aliasing da lontano).
- **Texture Unit**: lato CPU l'immagine caricata con `stbi_load` viene inviata in GPU (`glTexImage2D`) e associata a una texture unit (`glActiveTexture(GL_TEXTURE0)` + `glBindTexture`); allo shader `sampler2D` si passa l'indice della unit (`0`).

### 2. Spiegazione della richiesta
Usare le coordinate `vUV` moltiplicate per `uUvTiling`, campionare `uDiffuseTexture` e moltiplicare il colore risultante per `base`, **solo** quando `uUseTexture != 0`.

### 3. Codice implementato (`shaders/objects.frag`)
```glsl
    // T02: Texture 2D con UV tiling
    if (uUseTexture != 0) {
        vec2 uv = vUV * uUvTiling;
        vec4 texColor = texture(uDiffuseTexture, uv);
        base *= texColor;
    }
```

### Come provarlo in ImGui
1. In **Oggetti**, seleziona un oggetto (es. un Cubo).
2. In **Materiali**, scrivi `textures/muromattoni.jpg` in **Texture PNG/JPG**, premi **Carica texture** e spunta **Usa texture**.
3. Aumenta **Ripetizione UV** (es. `4.0, 4.0`) per vedere i mattoni ripetersi a mosaico senza modificare la mesh.

---

## TODO T03a — Cubemap: caricamento delle sei facce

**File:** `include/Skybox.h`

### 1. Spiegazione teorica
Una **cubemap** (`GL_TEXTURE_CUBE_MAP`) è una texture formata da 6 immagini quadrate disposte sulle facce di un cubo (`+X, -X, +Y, -Y, +Z, -Z`: `right, left, top, bottom, front, back`).
- Va caricata **senza flip verticale** (`stbi_set_flip_vertically_on_load(0)`) per rispettare la convenzione OpenGL delle cubemap.
- Si imposta `GL_CLAMP_TO_EDGE` su tutti e tre gli assi (`S`, `T`, `R`) per evitare cuciture visibili sugli spigoli tra facce adiacenti.
- Gli enumeratori OpenGL delle 6 facce sono consecutivi a partire da `GL_TEXTURE_CUBE_MAP_POSITIVE_X`, quindi nel ciclo `for (unsigned i = 0; i < 6; ++i)` si usa `GL_TEXTURE_CUBE_MAP_POSITIVE_X + i`.

### 2. Spiegazione della richiesta
Nel costruttore di `Skybox`, caricare ognuna delle 6 immagini con `stbi_load(path.c_str(), &w, &h, &components, 3)`. Se il caricamento riesce, inviare i pixel in GPU con `glTexImage2D` sul target `GL_TEXTURE_CUBE_MAP_POSITIVE_X + i` e liberare la RAM con `stbi_image_free(pixels)`; in caso di errore mantenere il pixel blu di fallback (`1×1`).

### 3. Codice implementato (`include/Skybox.h`)
```cpp
        for (unsigned i = 0; i < 6; ++i) {
            const std::string path = directory + "/" + names[i];
            int w = 0, h = 0, components = 0;
            unsigned char* pixels = stbi_load(path.c_str(), &w, &h, &components, 3);
            if (pixels) {
                glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0,
                             GL_RGB8, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels);
                stbi_image_free(pixels);
            } else {
                const unsigned char fallback[3] = {75, 122, 180};
                glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0,
                             GL_RGB8, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, fallback);
            }
        }
```

---

## TODO T03b — Cubemap: campionamento nel fragment shader

**File:** `shaders/skybox.frag`

### 1. Spiegazione teorica
- Una cubemap non si campiona con coordinate UV 2D, ma con un **vettore direzione 3D** (`normalize(vDirection)`) tramite `samplerCube`.
- Per far sì che il cielo sia sempre a distanza infinita e dietro tutta la scena:
  - In `Skybox::draw()` la matrice di vista perde la traslazione (`glm::mat4(glm::mat3(view))`), mantenendo solo la rotazione: lo skybox ruota con la camera ma non si avvicina mai quando ci si sposta.
  - Si disabilita la scrittura nel depth buffer (`glDepthMask(GL_FALSE)`) con `glDepthFunc(GL_LEQUAL)` e in `shaders/skybox.vert` si imposta `gl_Position = clip.xyww` (profondità normalizzata massima `1.0`).

### 2. Spiegazione della richiesta
Sostituire il colore blu costante in `shaders/skybox.frag` con il campionamento della cubemap `uSkybox` lungo la direzione normalizzata `vDirection`.

### 3. Codice implementato (`shaders/skybox.frag`)
```glsl
void main() {
    // TODO T03b - CUBEMAP: CAMPIONAMENTO NEL FRAGMENT SHADER.
    // Sostituire il colore costante con texture(uSkybox, normalize(vDirection)).
    // FragColor = vec4(0.294, 0.478, 0.706, 1.0);
    FragColor = texture(uSkybox, normalize(vDirection));
}
```
