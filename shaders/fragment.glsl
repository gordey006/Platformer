#version 330 core

in vec3 FragPos;
in vec3 Normal;

out vec4 FragColor;

uniform vec3 objectColor;
uniform vec3 lightPos;
uniform vec3 viewPos;

void main()
{
    // Нормаль поверхности
    vec3 norm = normalize(Normal);

    // Направление света
    vec3 lightDir = normalize(lightPos - FragPos);

    // Диффузное освещение
    float diff = max(dot(norm, lightDir), 0.0);

    // Фоновое освещение
    vec3 ambient = 0.25 * objectColor;

    // Основное освещение
    vec3 diffuse = diff * objectColor;

    // Отраженный свет
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);

    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);

    vec3 specular = vec3(0.35) * spec;

    vec3 result = ambient + diffuse + specular;

    FragColor = vec4(result, 1.0);
}
