#include "GeneraAmbiente.h"
#include "Scene.h"

#include <glm/glm.hpp>

std::size_t GeneraAmbiente::creaAlbero(
    Scene& scene,
    std::size_t cylinderGeometry,
    std::size_t sphereGeometry)
{ 

    //Deve restituire l'id dell'albero
    return size_t(-1);
 
}

std::size_t GeneraAmbiente::creaStrada(
    Scene& scene,
    std::size_t cubeGeometry,
    float larghezza,
    float lunghezza)
{
   //Deve restituire stradaID, l'identificativo della strada
    return size_t(-1);
}

 

std::size_t GeneraAmbiente::creaPalazzo(
    Scene& scene,
    std::size_t cubeGeometry)
{
    //Deve restituire l'id del palazzo 

    return size_t(-1);
}
