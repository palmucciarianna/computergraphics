#version 330 core
in vec4 vertexColor;
in vec2 vUV;
in vec3 vNormal;
in vec3 vWorldPosition;
in float vGouraudDiffuse;
in vec3 vGouraudSpecular;
in vec3 vGouraudColor;
out vec4 FragColor;

uniform vec3 uObjectColor;
uniform int uUseUniformColor;
uniform vec3 uDiffuseColor;
uniform vec3 uSpecularColor;
uniform float uShininess;
uniform int uUseTexture;
uniform sampler2D uDiffuseTexture;
uniform vec2 uUvTiling;
uniform int uLighting;
uniform int uShadingMode;
uniform vec3 uCameraPosition;
uniform vec3 uLightPosition;

void main() {
    vec4 base = (uUseUniformColor != 0)
        ? vec4(uObjectColor, vertexColor.a)
        : vertexColor;

    base.rgb *= uDiffuseColor;

    // T02: Texture 2D con UV tiling
    if (uUseTexture != 0) {
        vec2 uv = vUV * uUvTiling;
        vec4 texColor = texture(uDiffuseTexture, uv);
        base *= texColor;
    }

    if (uLighting == 0) {
        FragColor = base;
        return;
    }

    float lightFactor = 1.0;
    vec3 specularColor = vec3(0.0);

    if (uShadingMode == 1) {
        // Gouraud (calcolato nel vertex shader)
        lightFactor = vGouraudDiffuse;
        specularColor = vGouraudSpecular;
        base.rgb *= vGouraudColor;
    } else {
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
    }

    FragColor = vec4(base.rgb * lightFactor + specularColor, base.a);
}
