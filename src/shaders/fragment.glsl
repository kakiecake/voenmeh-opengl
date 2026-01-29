#version 330 core

out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;


uniform float ambientStrength;
struct Material {
    sampler2D diffuse;
    float diffuseStrength;
    float specularStrength;
    float shininess;
};

uniform Material material;

uniform vec3 viewPos;

const vec3 lightPos = vec3(0, 2, 1.5);
const vec3 lightColor = vec3(1.0);

void main()
{
    vec3 albedo = texture(material.diffuse, TexCoords).rgb;

    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);

    vec3 ambient = ambientStrength * albedo;

    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = material.diffuseStrength * diff * albedo * lightColor;

    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(norm, halfwayDir), 0.0), material.shininess);
    vec3 specular = material.specularStrength * spec * lightColor;

    vec3 result = ambient + diffuse + specular;
    FragColor = vec4(result, 1.0);
}
