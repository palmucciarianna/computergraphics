#pragma once

// Skybox didattico: cubemap OpenGL caricata da sei immagini PNG.
// Implementazione header-only: non occorre aggiungere uno .cpp al progetto VS.
// Richiede un unico stb_impl.cpp gia' presente nel progetto.

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <stb_image.h>
#include "Shader.h"
#include <array>
#include <iostream>
#include <string>

class Skybox {
public:
    explicit Skybox(const std::string& directory = "textures/skybox")
        : shader_("shaders/skybox.vert", "shaders/skybox.frag") {
        // Solo coordinate XYZ: un cubo centrato nell'origine.
        static const float vertices[] = {
            -1,-1,-1,  1, 1,-1,  1,-1,-1,  1, 1,-1, -1,-1,-1, -1, 1,-1,
            -1,-1, 1,  1,-1, 1,  1, 1, 1,  1, 1, 1, -1, 1, 1, -1,-1, 1,
            -1, 1, 1, -1, 1,-1, -1,-1,-1, -1,-1,-1, -1,-1, 1, -1, 1, 1,
             1, 1, 1,  1,-1,-1,  1, 1,-1,  1,-1,-1,  1, 1, 1,  1,-1, 1,
            -1,-1,-1,  1,-1,-1,  1,-1, 1,  1,-1, 1, -1,-1, 1, -1,-1,-1,
            -1, 1,-1,  1, 1, 1,  1, 1,-1,  1, 1, 1, -1, 1,-1, -1, 1, 1
        };
        glGenVertexArrays(1, &vao_);
        glGenBuffers(1, &vbo_);
        glBindVertexArray(vao_);
        glBindBuffer(GL_ARRAY_BUFFER, vbo_);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
        glBindVertexArray(0);

        glGenTextures(1, &cubemap_);
        glBindTexture(GL_TEXTURE_CUBE_MAP, cubemap_);
        const std::array<const char*, 6> names = {
            "right.png", "left.png", "top.png", "bottom.png", "front.png", "back.png"
        };
        // Caricamento delle sei facce della cubemap e impostazione dei filtri.
        // La lettura avviene senza flip verticale: importante per una cubemap.
        stbi_set_flip_vertically_on_load(0);
        for (unsigned i = 0; i < 6; ++i) {
            const std::string path = directory + "/" + names[i];
            // Usare stbi_load(path.c_str(), &w, &h, &components, 3).
            // Se il caricamento riesce, inviare i pixel con glTexImage2D
            // al target GL_TEXTURE_CUBE_MAP_POSITIVE_X + i e poi liberarli.
            // In caso di errore mantenere il colore di riserva.
            // Per ora ogni faccia e' blu: la cubemap OpenGL e' completa.
            // const unsigned char fallback[3] = {75, 122, 180};
            // glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0,
            //              GL_RGB8, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, fallback);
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
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    }

    ~Skybox() {
        if (cubemap_) glDeleteTextures(1, &cubemap_);
        if (vbo_) glDeleteBuffers(1, &vbo_);
        if (vao_) glDeleteVertexArrays(1, &vao_);
    }

    Skybox(const Skybox&) = delete;
    Skybox& operator=(const Skybox&) = delete;

    void draw(const glm::mat4& view, const glm::mat4& projection) const {
        GLint oldDepthFunc = GL_LESS;
        GLint oldPolygonMode[2] = {GL_FILL, GL_FILL};
        GLint oldActiveTexture = GL_TEXTURE0;
        GLint oldVao = 0;
        GLint oldProgram = 0;
        GLint oldCubemap = 0;
        GLboolean oldDepthMask = GL_TRUE;
        const GLboolean oldCull = glIsEnabled(GL_CULL_FACE);
        const GLboolean oldBlend = glIsEnabled(GL_BLEND);
        glGetIntegerv(GL_DEPTH_FUNC, &oldDepthFunc);
        glGetIntegerv(GL_POLYGON_MODE, oldPolygonMode);
        glGetBooleanv(GL_DEPTH_WRITEMASK, &oldDepthMask);
        glGetIntegerv(GL_ACTIVE_TEXTURE, &oldActiveTexture);
        glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &oldVao);
        glGetIntegerv(GL_CURRENT_PROGRAM, &oldProgram);

        glDepthMask(GL_FALSE); // Lo sfondo non modifica il depth buffer.
        glDepthFunc(GL_LEQUAL);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glDisable(GL_CULL_FACE);
        glDisable(GL_BLEND);
        shader_.use();
        // Si elimina la traslazione: il cielo rimane a distanza infinita.
        // il cielo ruota quando giri la camera, ma non si avvicina mai quando trasli
        shader_.setMatrix("uViewRotation", glm::mat4(glm::mat3(view)));
        shader_.setMatrix("uProjection", projection);
        shader_.setInt("uSkybox", 1);
        glActiveTexture(GL_TEXTURE1);
        glGetIntegerv(GL_TEXTURE_BINDING_CUBE_MAP, &oldCubemap);
        glBindTexture(GL_TEXTURE_CUBE_MAP, cubemap_);
        glBindVertexArray(vao_);
        glDrawArrays(GL_TRIANGLES, 0, 36);

        glBindVertexArray(static_cast<GLuint>(oldVao));
        glBindTexture(GL_TEXTURE_CUBE_MAP, static_cast<GLuint>(oldCubemap));
        glActiveTexture(static_cast<GLenum>(oldActiveTexture));
        glUseProgram(static_cast<GLuint>(oldProgram));
        glDepthMask(oldDepthMask);
        glDepthFunc(static_cast<GLenum>(oldDepthFunc));
        glPolygonMode(GL_FRONT, static_cast<GLenum>(oldPolygonMode[0]));
        glPolygonMode(GL_BACK, static_cast<GLenum>(oldPolygonMode[1]));
        if (oldCull) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
        if (oldBlend) glEnable(GL_BLEND); else glDisable(GL_BLEND);
    }

private:
    Shader shader_;
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLuint cubemap_ = 0;
};
