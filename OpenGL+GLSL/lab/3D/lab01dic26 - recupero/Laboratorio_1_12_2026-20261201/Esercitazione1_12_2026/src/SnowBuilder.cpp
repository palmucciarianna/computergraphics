#include "SnowBuilder.h"
#include "Scene.h"

#include <glm/glm.hpp>
#include <cmath>
#include <cstddef>
#include <string>

namespace {

// ==============================================================
// 1. MATERIALI E PRIMITIVE
// ==============================================================
// Sfera: raggio locale 1. Cubo: lato locale 2.
// Cilindro e cono: altezza locale 2, asse Y.
// Le primitive condividono le mesh; cambiano soltanto le istanze.

void configureMaterial(Instance& item, const glm::vec3& color,
                       float shininess = 28.0f)
{
    item.useUniformColor = true;
    item.color = glm::vec3(1.0f);
    item.material.diffuseColor = color;
    item.material.specularColor = glm::vec3(0.20f);
    item.material.shininess = shininess;
    item.material.lighting = true;
    item.material.shadingMode = 2;
    item.selectable = false;

    // Compatibile con la GUI che ripristina i materiali procedurali.
    item.originalProceduralMaterial = item.material;
    item.originalProceduralColor = item.color;
    item.originalProceduralUseUniformColor = item.useUniformColor;
    item.hasOriginalProceduralMaterial = true;
}

std::size_t addPrimitive(Scene& scene, std::size_t geometryId,
                         const std::string& name,
                         const glm::vec3& center,
                         const glm::vec3& scale,
                         const glm::vec3& color,
                         bool selectable = false,
                         const glm::vec3& rotation = glm::vec3(0.0f))
{
    const std::size_t id = scene.addInstance(geometryId, name);
    Instance& part = scene.instance(id);
    configureMaterial(part, color);
    part.selectable = selectable;

    // La trasformazione della primitiva indipendente appartiene all'Object.
    // La sua unica Instance resta nel riferimento locale dell'Object.
    const std::size_t objectId = scene.ownerOf(id);
    Object& object = scene.object(objectId);
    object.setTRS(center, rotation, scale);
    scene.centerObjectPivot(objectId);
    return id;
}

void addBox(Scene& scene, const SnowGeometry& g, const std::string& name,
            const glm::vec3& center, const glm::vec3& size,
            const glm::vec3& color)
{
    addPrimitive(scene, g.cube, name, center, size * 0.5f, color);
}

void addSphere(Scene& scene, const SnowGeometry& g, const std::string& name,
               const glm::vec3& center, const glm::vec3& radius,
               const glm::vec3& color)
{
    addPrimitive(scene, g.sphere, name, center, radius, color);
}

// ==============================================================
// 2. PUPAZZI: OBJECT COMPOSTI DA INSTANCE
// ==============================================================
// Ogni pupazzo e' un Object; tutti gli elementi sono coordinate
// locali al suo pivot. G/T/R/H agiscono quindi sul pupazzo intero.

void addSnowmanPart(Scene& scene, std::size_t geometryId,
                    std::size_t objectId, const std::string& name,
                    const glm::vec3& localPosition, const glm::vec3& localScale,
                    const glm::vec3& color,
                    const glm::vec3& rotation = glm::vec3(0.0f)) {
    const std::size_t id = scene.addPart(objectId, geometryId, name);
    Instance& part = scene.object(objectId).instances.at(id);
    part.setTRS(localPosition, rotation, localScale);
    configureMaterial(part, color);
    part.selectable = true; // Picking dell'Object tramite una sola ancora.
}

void buildSnowman(Scene& scene, const SnowGeometry& g, int number,
                  float x, float z, float size)
{
    const glm::vec3 snow(0.92f, 0.96f, 0.99f);
    const glm::vec3 black(0.055f, 0.070f, 0.09f);
    const glm::vec3 carrot(1.00f, 0.38f, 0.07f);
    const glm::vec3 wood(0.39f, 0.22f, 0.11f);

    // Il corpo e' formato da tre sfere sovrapposte.
    const float h = 4.65f * size;
    const float pivotY = h * 0.5f;
    const std::size_t objectId = scene.addObject(
        "Pupazzo di neve " + std::to_string(number));
    Object& snowman = scene.object(objectId);
    snowman.position = glm::vec3(x, pivotY, z);
    snowman.updateModelMatrix();

    // Si usa localmente Y=(quota da terra - altezza pivot).
    addSnowmanPart(scene, g.sphere, objectId, "Base di neve",
        {0, 0.92f*size-pivotY, 0}, {0.92f*size, 0.92f*size, 0.92f*size}, snow);
    addSnowmanPart(scene, g.sphere, objectId, "Busto di neve",
        {0, 2.23f*size-pivotY, 0}, {0.72f*size, 0.72f*size, 0.72f*size}, snow);
    addSnowmanPart(scene, g.sphere, objectId, "Testa",
        {0, 3.28f*size-pivotY, 0}, {0.55f*size, 0.55f*size, 0.55f*size}, snow);

    // Occhi: due piccole sfere leggermente davanti al viso (asse +Z).
    for (int eye = -1; eye <= 1; eye += 2) {
        addSnowmanPart(scene, g.sphere, objectId, "Occhio",
            {0.21f*eye*size, 3.43f*size-pivotY, 0.49f*size},
            {0.095f*size, 0.095f*size, 0.085f*size}, black);
    }

    // Naso: cono ruotato dall'asse verticale verso la direzione +Z.
    addSnowmanPart(scene, g.cone, objectId, "Naso carota",
        {0, 3.25f*size-pivotY, 0.63f*size},
        {0.13f*size, 0.38f*size, 0.13f*size}, carrot,
        glm::vec3(90.0f, 0.0f, 0.0f));

    // Tre bottoni sul busto.
    for (int k = 0; k < 3; ++k) {
        addSnowmanPart(scene, g.sphere, objectId, "Bottone",
            {0, (1.90f + 0.28f*k)*size-pivotY, 0.72f*size},
            {0.09f*size, 0.09f*size, 0.08f*size}, black);
    }

    // Due braccia di legno; cilindri ruotati e appoggiati ai lati.
    addSnowmanPart(scene, g.cylinder, objectId, "Braccio sinistro",
        {-1.06f*size, 2.40f*size-pivotY, 0},
        {0.105f*size, 0.69f*size, 0.105f*size}, wood,
        glm::vec3(0, 0, 67.0f));
    addSnowmanPart(scene, g.cylinder, objectId, "Braccio destro",
        {1.06f*size, 2.40f*size-pivotY, 0},
        {0.105f*size, 0.69f*size, 0.105f*size}, wood,
        glm::vec3(0, 0, -67.0f));

    // Cappello: cilindro piatto per la tesa e cilindro alto per la corona.
    const glm::vec3 hat = number % 4 == 0
        ? glm::vec3(0.35f, 0.07f, 0.10f) : black;
    addSnowmanPart(scene, g.cylinder, objectId, "Tesa cappello",
        {0, 3.85f*size-pivotY, 0},
        {0.70f*size, 0.08f*size, 0.70f*size}, hat);
    addSnowmanPart(scene, g.cylinder, objectId, "Cappello",
        {0, 4.20f*size-pivotY, 0},
        {0.43f*size, 0.34f*size, 0.43f*size}, hat);

    // Sciarpa semplice: anello cilindrico intorno al collo.
    const glm::vec3 scarf = (number % 3 == 0)
        ? glm::vec3(0.10f, 0.32f, 0.68f)
        : (number % 3 == 1)
            ? glm::vec3(0.77f, 0.12f, 0.16f)
            : glm::vec3(0.20f, 0.54f, 0.31f);
    addSnowmanPart(scene, g.cylinder, objectId, "Sciarpa",
        {0, 2.88f*size-pivotY, 0},
        {0.47f*size, 0.105f*size, 0.47f*size}, scarf);

    // Il pivot coincide con il centro geometrico del pupazzo.
    scene.centerObjectPivot(objectId);
}

// ==============================================================
// 3. TERRENO INNEVATO, SENTIERI E PICCOLE COLLINE
// ==============================================================
void buildTerrain(Scene& scene, const SnowGeometry& g)
{
    // Superficie della neve a Y=0, area totale 230 x 230.
    addBox(scene, g, "Grande distesa innevata", {0,-0.75f,0},
           {230.0f,1.5f,230.0f}, {0.82f,0.88f,0.94f});

    // Sentieri ampi, leggermente azzurri: visualmente individuabili.
    addBox(scene, g, "Sentiero innevato Est-Ovest", {0,0.012f,0},
           {210.0f,0.025f,5.0f}, {0.67f,0.78f,0.87f});
    addBox(scene, g, "Sentiero innevato Nord-Sud", {0,0.015f,0},
           {5.0f,0.025f,210.0f}, {0.67f,0.78f,0.87f});

    // Una piazza circolare centrale ottenuta da un cilindro.
    addPrimitive(scene,g.cylinder,"Radura di neve",{0,0.022f,0},
        {11.0f,0.026f,11.0f},{0.73f,0.83f,0.92f});

    // Colline basse, costruite con sfere fortemente schiacciate.
    for (int k = 0; k < 10; ++k) {
        const float a = float(k) * 0.62831853f;
        const float r = 76.0f + float((k*13)%4)*8.0f;
        const float x = r * std::cos(a);
        const float z = r * std::sin(a);
        addSphere(scene,g,"Cumulo di neve",{x,0.35f,z},
            {4.0f+float(k%3),0.38f,3.8f+float((k+1)%3)},
            {0.87f,0.92f,0.97f});
    }
}

// ==============================================================
// 4. POSIZIONAMENTO AMPIO E DETERMINISTICO DEI PUPAZZI
// ==============================================================
void populateSnowmen(Scene& scene, const SnowGeometry& g)
{
    int number = 1;
    // Griglia 8 x 8, passo circa 28 unita', jitter +/-3 unita'.
    // Gli oggetti NON sono ammassati: si puo' navigare tra loro.
    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            float x = -98.0f + float(i) * 28.0f;
            float z = -98.0f + float(j) * 28.0f;
            x += 2.7f * std::sin(float(i*7+j*3));
            z += 2.7f * std::cos(float(i*4-j*5));

            // Lasciamo libera la radura centrale.
            if (x*x + z*z < 18.0f*18.0f) continue;
            const float size = 0.87f + 0.075f * float((i*3+j*5)%6);
            buildSnowman(scene,g,number,x,z,size);
            ++number;
        }
    }
}

// ==============================================================
// 5. PINI INNEVATI AI MARGINI DEL PAESAGGIO
// ==============================================================
// Ogni pino e' un singolo Object, con tre Instance in coordinate locali.
// Il pivot dell'Object e' alla base del tronco: si puo' ruotare/scalare
// il pino intero senza separarne le parti.
void buildPine(Scene& scene, const SnowGeometry& g, int number,
               float x, float z, float size)
{
    const std::string id = std::to_string(number);
    const std::size_t objectId = scene.addObject("Pino " + id);
    Object& pine = scene.object(objectId);
    pine.position = glm::vec3(x, 0.0f, z);
    pine.updateModelMatrix();

    // Posizioni relative al pivot del pino (non coordinate world).
    // I materiali sono indipendenti e modificabili per parte dalla GUI.
    addSnowmanPart(scene, g.cylinder, objectId, "Tronco pino",
        {0.0f, 1.6f*size, 0.0f},
        {0.26f*size, 1.6f*size, 0.26f*size},
        {0.35f, 0.25f, 0.17f});
    addSnowmanPart(scene, g.cone, objectId, "Rami pino",
        {0.0f, 4.0f*size, 0.0f},
        {1.85f*size, 2.4f*size, 1.85f*size},
        {0.14f, 0.33f, 0.28f});
    addSnowmanPart(scene, g.cone, objectId, "Neve sul pino",
        {0.0f, 5.35f*size, 0.0f},
        {1.27f*size, 1.6f*size, 1.27f*size},
        {0.89f, 0.94f, 0.97f});

    // Rotazione e scala dell'intero pino rispetto al centro geometrico,
    // non rispetto al piede del tronco.
    scene.centerObjectPivot(objectId);
}

void buildSnowyPines(Scene& scene, const SnowGeometry& g)
{
    for (int k = 0; k < 40; ++k) {
        const float angle = float(k) * 0.15707963f;
        const float radius = 105.0f + float(k%3)*3.0f;
        const float x = radius*std::cos(angle);
        const float z = radius*std::sin(angle);
        const float size = 0.9f + 0.12f*float(k%4);
        buildPine(scene, g, k+1, x, z, size);
    }
}

} // namespace

void buildSnowLandscape(Scene& scene, const SnowGeometry& geometry)
{
    buildTerrain(scene,geometry);
    populateSnowmen(scene,geometry);
    buildSnowyPines(scene,geometry);
}
