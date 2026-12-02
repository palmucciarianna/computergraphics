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
    
    FragColor = vec4(uDiffuseColor, 1.0);
}
