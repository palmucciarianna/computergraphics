#version 330 core
in vec3 vDirection;
out vec4 FragColor;
uniform samplerCube uSkybox;
void main() {
    // TODO T03b - CUBEMAP: CAMPIONAMENTO NEL FRAGMENT SHADER.
    // Sostituire il colore costante con texture(uSkybox, normalize(vDirection)).
    // FragColor = vec4(0.294, 0.478, 0.706, 1.0);
    FragColor = texture(uSkybox, normalize(vDirection));
}
