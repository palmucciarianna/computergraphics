#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <limits>
#include "ShapeGenerator.h"
#include "Scene.h"
#include "Shader.h"
#include "Camera.h"
#include "Renderer.h"
#include "GuiLayer.h"
#include "TextureLibrary.h"
#include "Picker.h"
#include "ViewportManager.h"
#include <imgui.h>


// Solo lo stato temporaneo degli input: nessun puntatore a Scene/Camera/GuiLayer.
// Gli oggetti sono passati direttamente per riferimento a handleInput().
struct InputState {
    bool mouseDown = false;
    bool pickPending = false;
    double pickX=0,pickY=0;
    double pressedX=0,pressedY=0;
    bool canPick=false;
    bool draggingScene = false;
    int navigationRegionKind = -1;
    bool previousTab = false;
    bool previousSpace = false;
    bool previousDelete = false;
    bool previousF5 = false;
    bool previousF6 = false;
    bool freeLook = false;
    bool freeLookMouseReady = false;
    double freeLookLastX = 0.0;
    double freeLookLastY = 0.0;
    bool previousG = false;
    bool previousEscape = false;
    bool moveMode = false;
    bool moving = false;
    Transform* moveTarget = nullptr;
    glm::vec3 originalPosition{0.0f};
    glm::vec3 anchorAtPress{0.0f};
    glm::vec3 grabPoint{0.0f};
    glm::vec3 planeNormal{0.0f,1.0f,0.0f};
    glm::mat3 parentToWorld{1.0f};
    int dragRegionKind = 3;
    double lastX = 0.0;
    double lastY = 0.0;
};

// Restituisce la trasformazione selezionata e la matrice del suo sistema padre.
// La matrice serve a convertire gli spostamenti world in coordinate locali.
static bool selectedTransform(Scene& scene, const GuiLayer& gui,
                              Transform*& target, glm::mat3& parentLinear,
                              glm::vec3& anchor) {
    target=nullptr;
    parentLinear=glm::mat3(1.0f);
    if (gui.selected()<0 ||
        static_cast<std::size_t>(gui.selected())>=scene.objectCount()) return false;
    const std::size_t index=static_cast<std::size_t>(gui.selected());
    target=&scene.object(index);
    return scene.objectAnchorWorld(index,anchor);
}

// Intersezione con il piano scelto, escludendo raggi quasi paralleli.
static bool rayPlanePoint(const PickingRay& ray, const glm::vec3& point,
                          const glm::vec3& normal, glm::vec3& result) {
    const float denominator = glm::dot(ray.direction, normal);
    if (std::abs(denominator) < 1e-5f) return false;
    const float t = glm::dot(point - ray.origin, normal) / denominator;
    if (t < 0.0f) return false;
    result = ray.origin + t * ray.direction;
    return true;
}

// Verifica che il punto cliccato appartenga all'oggetto attualmente selezionato.
// Per gli OBJ il Picker restituisce una sotto-mesh rappresentativa del modello.
static bool isCurrentSelection(const Scene&, const GuiLayer& gui, int hit) {
    return hit >= 0 && gui.selected() == hit;
}

void handleInput(GLFWwindow* window, Camera& camera, Scene& scene,
                 GuiLayer& gui, const Picker& picker,
                 ViewportManager& viewportManager,
                 InputState& input, float dt) {
    const bool escapePressed = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;
    if (escapePressed && !input.previousEscape) {
        if (input.freeLook) {
            input.freeLook = false;
            input.freeLookMouseReady = false;
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        } else if (input.moving && input.moveTarget) {
            input.moveTarget->position = input.originalPosition;
            input.moveTarget->updateModelMatrix();
            input.moving = false;
            input.moveTarget = nullptr;
            input.moveMode = false;
            input.canPick = false;
        } else if (input.moveMode) {
            input.moveMode = false;
        } else {
            glfwSetWindowShouldClose(window, true);
        }
    }
    input.previousEscape = escapePressed;
    if (escapePressed) return;

    const bool f6 = glfwGetKey(window, GLFW_KEY_F6) == GLFW_PRESS;
    if (f6 && !input.previousF6 && !ImGui::GetIO().WantCaptureKeyboard) {
        // F6 e' disponibile soltanto nella vista singola.
        if (input.freeLook || !viewportManager.fourViews()) {
            input.freeLook = !input.freeLook;
            input.freeLookMouseReady = false;
            input.mouseDown = false;
            input.draggingScene = false;
            input.canPick = false;
            glfwSetInputMode(window, GLFW_CURSOR,
                             input.freeLook ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
        }
    }
    input.previousF6 = f6;

    if (input.freeLook) {
        double x = 0.0, y = 0.0;
        glfwGetCursorPos(window, &x, &y);
        if (input.freeLookMouseReady) {
            camera.rotateFreeLook(static_cast<float>(x - input.freeLookLastX),
                                  static_cast<float>(y - input.freeLookLastY), 0.003f);
        }
        input.freeLookLastX = x;
        input.freeLookLastY = y;
        input.freeLookMouseReady = true;
        const float step = 9.0f * dt;
        float forward = 0.0f, right = 0.0f, vertical = 0.0f;
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) forward += step;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) forward -= step;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) right += step;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) right -= step;
        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) vertical += step;
        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) vertical -= step;
        camera.moveFreeLook(forward, right, vertical);
        // F5 esce dal Free Look e attiva le quattro viste.
        const bool f5 = glfwGetKey(window, GLFW_KEY_F5) == GLFW_PRESS;
        if (f5 && !input.previousF5) {
            input.freeLook = false;
            input.freeLookMouseReady = false;
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
            viewportManager.toggleFourViews(scene);
        }
        input.previousF5 = f5;
        return;
    }
    // ImGui gestisce i click sui propri controlli e sui popup.

    // Verifica se il mouse è utilizzato da ImGui o si trova sopra una sua finestra.

    bool mouseOnGui = ImGui::GetIO().WantCaptureMouse ||
                      ImGui::IsWindowHovered(ImGuiHoveredFlags_AnyWindow);

    // Verifica se ImGui richiede di gestire gli input da tastiera,
    // ad esempio quando l'utente sta scrivendo in un campo di testo
    bool keyboardOnGui = ImGui::GetIO().WantCaptureKeyboard;

    //quando ImGui non richiede di gestire gli input da tastiera
    if (!keyboardOnGui) {
        bool tab = glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS;
        if (tab && !input.previousTab) gui.toggleNavigationMode();
        input.previousTab = tab;
        // F5: alterna vista singola e quattro viewport; un solo cambio per pressione.
        const bool f5 = glfwGetKey(window, GLFW_KEY_F5) == GLFW_PRESS;
        if (f5 && !input.previousF5) viewportManager.toggleFourViews(scene);
        input.previousF5 = f5;
        const bool g = glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS;
        if (g && !input.previousG && !input.moving) input.moveMode = !input.moveMode;
        input.previousG = g;
        bool space = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
        if (space && !input.previousSpace) gui.toggleWireframe();
        input.previousSpace = space;

        if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) gui.setAxis("X");
        if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS) gui.setAxis("Y");
        if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS) gui.setAxis("Z");
        // Nelle quattro viste, la tastiera muove SOLO la camera panoramica F5.
        // Nella vista singola, il comportamento originale resta invariato.
        if (viewportManager.fourViews()) {
            if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
                viewportManager.orbitPerspective(-dt, 0);
            if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
                viewportManager.orbitPerspective(dt, 0);
            if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
                viewportManager.orbitPerspective(0, dt);
            if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
                viewportManager.orbitPerspective(0, -dt);
            // La citta e' ampia: nella panoramica F5 usiamo una velocita' maggiore.
            const float step = 25.0f * dt;
            if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
                viewportManager.movePerspective(step, 0, 0);
            if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
                viewportManager.movePerspective(-step, 0, 0);
            if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
                viewportManager.movePerspective(0, -step, 0);
            if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
                viewportManager.movePerspective(0, step, 0);
            if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
                viewportManager.movePerspective(0, 0, step);
            if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
                viewportManager.movePerspective(0, 0, -step);
        } else {
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) camera.orbit(-dt, 0);
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) camera.orbit(dt, 0);
        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) camera.orbit(0, dt);
        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) camera.orbit(0, -dt);
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camera.moveLocal(5*dt,0,0);
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camera.moveLocal(-5*dt,0,0);
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camera.moveLocal(0,-5*dt,0);
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camera.moveLocal(0,5*dt,0);
        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) camera.moveLocal(0,0,5*dt);
        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) camera.moveLocal(0,0,-5*dt);
        }


// TRS sul solo Object selezionato: tutte le sue Instance seguono il movimento.
Transform* target=nullptr;
if (gui.selected()>=0 &&
    static_cast<std::size_t>(gui.selected())<scene.objectCount())
    target=&scene.object(static_cast<std::size_t>(gui.selected()));
if (target && !input.moving) {
    glm::vec3 axis(0.0f);
    if (gui.axis()=="X") axis.x=1;
    else if (gui.axis()=="Z") axis.z=1;
    else axis.y=1;
    bool changed=false;
    if (glfwGetKey(window,GLFW_KEY_T)==GLFW_PRESS) {
        target->position += axis*(3.0f*dt);
        gui.setOperation("Traslazione"); changed=true;
    }
    if (glfwGetKey(window,GLFW_KEY_R)==GLFW_PRESS) {
        target->rotation += axis*glm::degrees(dt);
        gui.setOperation("Rotazione"); changed=true;
    }
    if (glfwGetKey(window,GLFW_KEY_H)==GLFW_PRESS) {
        target->scale *= 1.0f+dt*0.5f;
        gui.setOperation("Scalatura"); changed=true;
    }
    if (changed) target->updateModelMatrix();
}
const bool del=glfwGetKey(window,GLFW_KEY_DELETE)==GLFW_PRESS;
if (del && !input.previousDelete) {
    if (gui.selected()>=0) {
        scene.removeObject(static_cast<std::size_t>(gui.selected()));
        gui.clearSelection();
    }
}
        input.previousDelete = del;
    }

    // Mouse: click breve seleziona, trascinamento con G sposta l'oggetto.
    double x = 0.0, y = 0.0;
    glfwGetCursorPos(window, &x, &y);
    const bool left = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;

    if (left && !input.mouseDown) {
        input.draggingScene = !mouseOnGui;
        input.canPick = !mouseOnGui;
        input.pressedX = x;
        input.pressedY = y;
        // Memorizza la vista in cui e' iniziato il gesto del mouse.
        input.navigationRegionKind = !mouseOnGui
            ? viewportManager.regionAtCursor(window, x, y) : -1;

        // La trasformazione si legge dalla stessa selezione usata dalla GUI.
        const int pressedHit = !mouseOnGui
            ? viewportManager.pickAtCursor(window, scene, camera, picker, x, y)
            : -1;
        // In modalita' G si trascina SOLO l'anchor della selezione corrente.
        // Cliccando un altro anchor si potra' selezionare il nuovo oggetto.
        if (input.moveMode && !mouseOnGui &&
            isCurrentSelection(scene, gui, pressedHit)) {
            Transform* target = nullptr;
            glm::mat3 parentLinear(1.0f);
            glm::vec3 anchor(0.0f);
            MouseRegionRay mouseRay;
            if (selectedTransform(scene, gui, target, parentLinear, anchor) &&
                target && viewportManager.cursorRay(window, camera, x, y, mouseRay)) {
                // Controllo di invertibilita' della trasformazione del padre.
                if (std::abs(glm::determinant(parentLinear)) > 1e-15f) {
                    glm::vec3 normal(0.0f, 1.0f, 0.0f); // Prospettica = XZ
                    if (mouseRay.kind == 0) normal = glm::vec3(0, 0, 1); // XY
                    if (mouseRay.kind == 1) normal = glm::vec3(0, 1, 0); // XZ
                    if (mouseRay.kind == 2) normal = glm::vec3(1, 0, 0); // YZ
                    glm::vec3 hit;
                    // Se in prospettiva il raggio e' parallelo a XZ,
                    // non iniziamo il drag anziche' produrre coordinate instabili.
                    if (rayPlanePoint(mouseRay.ray, anchor, normal, hit)) {
                        input.moving = true;
                        input.moveTarget = target;
                        input.originalPosition = target->position;
                        input.anchorAtPress = anchor;
                        input.grabPoint = hit;
                        input.planeNormal = normal;
                        input.parentToWorld = parentLinear;
                        input.dragRegionKind = mouseRay.kind;
                        input.canPick = false;
                        gui.setOperation("Traslazione mouse");
                    }
                }
            }
        }
    }

    if (input.moving && left && input.moveTarget) {
        MouseRegionRay mouseRay;
        if (viewportManager.cursorRay(window, camera, x, y, mouseRay) &&
            mouseRay.kind == input.dragRegionKind) {
            glm::vec3 hit;
            if (rayPlanePoint(mouseRay.ray, input.anchorAtPress,
                              input.planeNormal, hit)) {
                const glm::vec3 deltaWorld = hit - input.grabPoint;
                // Converte la traslazione nel sistema di riferimento del padre.
                const glm::vec3 deltaLocal =
                    glm::inverse(input.parentToWorld) * deltaWorld;
                // Lo spostamento e' relativo al mouse-down.
                // Aggiorniamo i parametri TRS come nel progetto originale.
                input.moveTarget->position = input.originalPosition + deltaLocal;
                input.moveTarget->updateModelMatrix();
            }
        }
    }

    if (!left && input.mouseDown) {
        if (input.moving) {
            input.moving = false;
            input.moveTarget = nullptr;
            input.canPick = false;
        } else if (input.canPick && !mouseOnGui &&
                   std::abs(x - input.pressedX) < 4.0 &&
                   std::abs(y - input.pressedY) < 4.0) {
            input.pickPending = true;
            input.pickX = x;
            input.pickY = y;
        }
    }

    // Orbita della camera anche quando G (moveMode) e' attivo.
    // Se il drag e' iniziato sull'anchor selezionato, input.moving e' true:
    // in tal caso si sposta l'oggetto e NON si orbita la camera.
    // Un piccolo movimento (< 4 pixel) resta un click per il picking.
    const double dxFromPress = x - input.pressedX;
    const double dyFromPress = y - input.pressedY;
    const bool isMouseDrag =
        dxFromPress * dxFromPress + dyFromPress * dyFromPress >= 16.0;

    if (left && input.mouseDown && input.draggingScene &&
        !input.moving && !mouseOnGui &&
        (gui.navigationMode() || viewportManager.fourViews()) && isMouseDrag) {
        input.canPick = false;
        const float dx = float(x - input.lastX);
        const float dy = float(y - input.lastY);
        if (!viewportManager.fourViews()) {
            camera.orbit(dx * 0.007f, -dy * 0.007f);
        } else if (viewportManager.regionAtCursor(window, x, y) ==
                   input.navigationRegionKind) {
            if (input.navigationRegionKind == 3) {
                // Prospettica F5: orbita la sua camera, non quella principale.
                viewportManager.orbitPerspective(dx * 0.007f, -dy * 0.007f);
            } else if (input.navigationRegionKind >= 0 &&
                       input.navigationRegionKind <= 2) {
                // Ortografiche: trascinando la scena eseguiamo un pan.
                int fw = 0, fh = 0;
                glfwGetFramebufferSize(window, &fw, &fh);
                viewportManager.panOrthographic(input.navigationRegionKind,
                                                dx, dy, fh / 2, fw / 2);
            }
        }
    }

    if (!left) input.draggingScene = false;
    input.mouseDown = left;
    input.lastX = x;
    input.lastY = y;

}
void setMaterial(
    Instance& instance,
    const glm::vec3& diffuse,
    float shine
)
{
    instance.material.diffuseColor = diffuse;
    instance.material.specularColor = glm::vec3(0.65f);
    instance.material.shininess = shine;
    instance.material.lighting = true;
    instance.material.shadingMode = 2;
}
void setMaterial(    Scene& scene, std::size_t index, const glm::vec3& diffuse, float shine)
{
    // Recuperiamo l'istanza dalla scena.
    Instance& obj = scene.instance(index);

    // Colore diffuso del materiale.
    obj.material.diffuseColor = diffuse;

    // Colore della riflessione speculare.
    obj.material.specularColor = glm::vec3(0.65f);

    // Esponente della riflessione speculare.
    obj.material.shininess = shine;

    // Attiviamo l'illuminazione.
    obj.material.lighting = true;

    // Modalità di shading: 2 = Phong.
    obj.material.shadingMode = 2;
}

int main() {
    // 1. Inizializzazione della finestra e del contesto OpenGL.
    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1100,750,"EDITOR 3D",nullptr,nullptr);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }
    glfwSwapInterval(1);
    glEnable(GL_DEPTH_TEST);

    // Lo scope distrugge le risorse OpenGL prima del contesto GLFW.
    {
        Shader shader("shaders/objects.vert", "shaders/objects.frag");
        Renderer renderer(shader);
        // Ray picking: sfera di raggio 0.20 centrata nell'anchor di ogni istanza.
        Picker picker(0.20f);
        Scene scene;
        TextureLibrary textures;
        Camera camera;

        // 2. GEOMETRIE: le forme sono definite nel riferimento locale.
        std::size_t cubeGeometry = scene.addGeometry(ShapeGenerator::cube());
        std::size_t planeGeometry = scene.addGeometry(ShapeGenerator::plane());
        std::size_t pyramidGeometry = scene.addGeometry(ShapeGenerator::pyramid());
        std::size_t sphereGeometry = scene.addGeometry(ShapeGenerator::sphere());
        std::size_t torusGeometry = scene.addGeometry(ShapeGenerator::torus());
        std::size_t cylinderGeometry = scene.addGeometry(ShapeGenerator::cylinder());
        std::size_t coneGeometry = scene.addGeometry(ShapeGenerator::cone());
        std::array<std::size_t,7> geometryIds = {
            cubeGeometry,planeGeometry,pyramidGeometry,sphereGeometry,torusGeometry,
            cylinderGeometry,coneGeometry
        };

        // Le geometrie registrate sopra vengono riutilizzate per creare
        // sette istanze distinte. Ogni istanza ha trasformazione e materiale propri.
       
        // Piano di appoggio. 

        const std::size_t plane = scene.addInstance(planeGeometry, "Piano");
        Object& planeObject = scene.object(scene.ownerOf(plane));
        planeObject.setTRS(glm::vec3(0.0f, -1.5f, 0.0f), glm::vec3(0.0f), glm::vec3(20.0f, 1.0f, 12.0f));
        setMaterial(scene, plane, glm::vec3(0.52f, 0.54f, 0.60f), 8.0f);

        // Prima fila: cubo, piramide, sfera e pianeta con anello.
        const std::size_t cube = scene.addInstance(cubeGeometry, "Cubo");
        Object& cubeObject = scene.object(scene.ownerOf(cube));
        cubeObject.setTRS(glm::vec3(-7.0f, -0.5f, -3.0f), glm::vec3(0.0f), glm::vec3(1.0f));
        setMaterial(scene, cube, glm::vec3(0.35f, 0.65f, 0.96f), 32.0f);

        const std::size_t pyramid = scene.addInstance(pyramidGeometry, "Piramide");
        Object& pyramidObject = scene.object(scene.ownerOf(pyramid));
        pyramidObject.setTRS(glm::vec3(-2.5f, -1.5f, -3.0f), glm::vec3(0.0f), glm::vec3(1.0f));
        setMaterial(scene, pyramid, glm::vec3(0.96f, 0.58f, 0.25f), 16.0f);

        const std::size_t sphere = scene.addInstance(sphereGeometry, "Sfera");
        Object& sphereObject = scene.object(scene.ownerOf(sphere));
        sphereObject.setTRS(glm::vec3(2.0f, -0.5f, -3.0f), glm::vec3(0.0f), glm::vec3(1.0f));
        setMaterial(scene, sphere, glm::vec3(0.30f, 0.85f, 0.55f), 64.0f);


        //
        // PIANETA CON ANELLO
        // Un Object contiene due Instance:
        // - un toro, che rappresenta l'anello;
        // - una sfera, che rappresenta il pianeta.
        //

        // 1. // Crea un Object contenente il toro.
        //  Restituisce l'indice GLOBALE dell'istanza.
        const std::size_t torus = scene.addInstance(torusGeometry, "Anello");

        // Individua l'Object proprietario.
        const std::size_t torusObjectIndex = scene.ownerOf(torus);
        Object& torusObject = scene.object(torusObjectIndex);

        torusObject.name = "Pianeta con anello";

        // Trasformazione dell'intero Object.
        // Agisce su tutte le Instance che lo compongono.
        torusObject.setTRS(
            glm::vec3(6.5f, -0.2f, -3.0f), // Posizione
            glm::vec3(0.0f),              // Rotazione
            glm::vec3(1.0f)               // Scala
        );


        // 2. Configurazione dell'anello.
        Instance& ringPart = scene.instance(torus);

        // Rotazione locale dell'anello di 90 gradi attorno a X.
        ringPart.setTRS(
            glm::vec3(0.0f),
            glm::vec3(90.0f, 0.0f, 0.0f),
            glm::vec3(1.0f)
        );

        // Materiale dell'anello.
        setMaterial(
            ringPart,
            glm::vec3(0.76f, 0.42f, 0.92f),
            48.0f
        );


        // 3. Aggiunta della sfera allo stesso Object.
        // addPart() restituisce l'indice locale della nuova Instance.
        const std::size_t planetLocalIndex = scene.addPart(
            torusObjectIndex,
            sphereGeometry,
            "Pianeta"
        );

        // Accesso alla nuova Instance.
        Instance& planetPart =
            torusObject.instances[planetLocalIndex];

        // Trasformazione locale della sfera.
        // Il pianeta è centrato rispetto all'Object.
        planetPart.setTRS(
            glm::vec3(0.0f),
            glm::vec3(0.0f),
            glm::vec3(0.60f)
        );

        // Materiale del pianeta.
        setMaterial(
            planetPart,
            glm::vec3(0.20f, 0.45f, 0.90f),
            32.0f
        );

         
        

        // Seconda fila: cilindro e cono.
        const std::size_t cylinder = scene.addInstance(cylinderGeometry, "Cilindro");
        Object& cylinderObject = scene.object(scene.ownerOf(cylinder));
        cylinderObject.setTRS(glm::vec3(-2.5f, -0.5f, 3.5f), glm::vec3(0.0f), glm::vec3(1.0f));
        setMaterial(scene, cylinder, glm::vec3(0.92f, 0.72f, 0.28f), 48.0f);

        const std::size_t cone = scene.addInstance(coneGeometry, "Cono");
        Object& coneObject = scene.object(scene.ownerOf(cone));
        coneObject.setTRS(glm::vec3(2.0f, -0.5f, 3.5f), glm::vec3(0.0f), glm::vec3(1.0f));
        setMaterial(scene, cone, glm::vec3(0.94f, 0.38f, 0.39f), 32.0f);

        // Le primitive indipendenti hanno il TRS sull'Object.
        // Il pianeta con anello ha anche TRS locali sulle due Instance.
        // Il pivot si calcola in coordinate locali, prima della rotazione.
        for (std::size_t o = 0; o < scene.objectCount(); ++o)
            scene.centerObjectPivot(o);

        // 4. Camera e luce iniziali per inquadrare le geometrie.
        camera.position = glm::vec3(12.0f, 8.0f, 19.0f);
        camera.target = glm::vec3(0.0f, -0.5f, 0.0f);
        camera.fovDegrees = 55.0f;
        renderer.setLightPosition(glm::vec3(5.0f, 10.0f, 7.0f));
        std::cout << "[GEOMETRIE] Istanze iniziali: "
                  << scene.instanceCount() << std::endl;

        GuiLayer gui(window,scene,geometryIds,textures);
        InputState input;
        ViewportManager viewportManager;
        double lastTime = glfwGetTime();

        // 5. CICLO DI RENDERING.
        while (!glfwWindowShouldClose(window)) {
            double time = glfwGetTime();
            float dt = std::min(float(time-lastTime),0.05f);
            lastTime = time;
            glfwPollEvents();
            gui.beginFrame();
            gui.draw(renderer, input.moveMode, input.moving);
            // Il raggio cliccabile segue il diametro visivo dell'anchor.
            picker.setAnchorPickRadiusPixels(renderer.anchorSizePixels() * 0.5f + 2.0f);
            renderer.setSkyboxEnabled(gui.showCubemap());

            handleInput(window, camera, scene, gui, picker,
                        viewportManager, input, dt);

            int width,height;
            glfwGetFramebufferSize(window,&width,&height);
            if (width < 2 || height < 2) continue;
            glViewport(0, 0, width, height);
            glClearColor(gui.background().r, gui.background().g,
                         gui.background().b, gui.background().a);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            // Clic breve: selezione anche quando G e' attivo.
            // Nessun movimento viene iniziato se il click non colpisce
            // l'anchor dell'oggetto gia' selezionato.
            if (!input.freeLook && input.pickPending) {
                const int selectedIndex = viewportManager.pickAtCursor(
                    window, scene, camera, picker,
                    input.pickX, input.pickY);
                gui.setSelected(selectedIndex);
                input.pickPending = false;
            }

            const int highlightedIndex = gui.selected();

            // HOVER: usiamo esattamente il Picker gia' impiegato dal click.
            // Non e' attivo mentre si trascina, ne' sopra un pannello ImGui.
            int hoveredIndex = -1;
            double mouseX = 0.0, mouseY = 0.0;
            glfwGetCursorPos(window, &mouseX, &mouseY);
            const bool mouseOnGui = ImGui::GetIO().WantCaptureMouse ||
                ImGui::IsWindowHovered(ImGuiHoveredFlags_AnyWindow);
            if (!input.freeLook && gui.showAnchor() && !mouseOnGui &&
                !input.moving && !input.mouseDown) {
                hoveredIndex = viewportManager.pickAtCursor(
                    window, scene, camera, picker, mouseX, mouseY);
            }

            // Il manager si occupa di viewport, camere, proiezioni e overlay.
            // Il nuovo parametro e' SOLO per il feedback visivo del mouse.
            viewportManager.draw(scene, renderer, camera, width, height,
                                 gui.wireframe(), gui.showAnchor(),
                                 highlightedIndex, hoveredIndex);

            // Nome dell'Object sotto il cursore.
            if (hoveredIndex >= 0 &&
                static_cast<std::size_t>(hoveredIndex) < scene.objectCount()) {
                const std::string label = scene.object(
                    static_cast<std::size_t>(hoveredIndex)).name;
                const ImVec2 textSize = ImGui::CalcTextSize(label.c_str());
                const ImVec2 display = ImGui::GetIO().DisplaySize;
                const ImVec2 cursor = ImGui::GetMousePos();
                const float labelWidth = textSize.x + 18.0f;
                const float labelHeight = textSize.y + 12.0f;
                const float x = std::max(0.0f,
                    std::min(cursor.x + 18.0f, display.x - labelWidth));
                const float y = std::max(0.0f,
                    std::min(cursor.y + 18.0f, display.y - labelHeight));
                ImDrawList* overlay = ImGui::GetForegroundDrawList();
                overlay->AddRectFilled(ImVec2(x, y),
                    ImVec2(x + labelWidth, y + labelHeight),
                    IM_COL32(24, 34, 48, 235), 4.0f);
                overlay->AddText(ImVec2(x + 9.0f, y + 6.0f),
                    IM_COL32(255, 242, 125, 255), label.c_str());
            }
            gui.render();
            glfwSwapBuffers(window);
        }
    }
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
