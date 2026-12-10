#version 330 core

out vec4 FragColor;

uniform vec3 glowColor;
uniform float glowIntensity;
uniform float glowAlpha;

void main()
{
    FragColor = vec4(
        glowColor * glowIntensity,
        glowAlpha
    );
}