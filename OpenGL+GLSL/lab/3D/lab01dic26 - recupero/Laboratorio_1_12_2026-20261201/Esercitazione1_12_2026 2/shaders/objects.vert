#version 330 core
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec4 aColor;
layout(location = 2) in vec3 aNormal;
layout(location = 3) in vec2 aTexCoord;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;
uniform vec3 uCameraPosition;
uniform vec3 uLightPosition;
uniform vec3 uSpecularColor;
uniform vec3 uDiffuseColor;
uniform vec3 uObjectColor;
uniform int uUseUniformColor;
uniform float uShininess;

out vec4 vertexColor;
out vec2 vUV;
out vec3 vNormal;
out vec3 vWorldPosition;
out float vGouraudDiffuse;
out vec3 vGouraudSpecular;
out vec3 vGouraudColor;

void main() {
    vec4 world = uModel * vec4(aPosition, 1.0);
    gl_Position = uProjection * uView * world;
    vertexColor = aColor;
    vUV = aTexCoord;
    vWorldPosition = world.xyz;

   
    vGouraudColor = (uUseUniformColor != 0) ? uObjectColor : aColor.rgb;
}
