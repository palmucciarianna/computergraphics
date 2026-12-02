#pragma once
#include <cstddef>
class Scene;

// Le Geometry sono registrate una sola volta nella Scene.
// Tutti gli Object del paesaggio ne condividono i dati geometrici.
struct SnowGeometry {
    std::size_t cube = 0;
    std::size_t cylinder = 0;
    std::size_t sphere = 0;
    std::size_t cone = 0;
};

// Crea terreno, pupazzi e pini innevati (entrambi Object compositi).
void buildSnowLandscape(Scene& scene, const SnowGeometry& geometry);
