#version 330 core

out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

uniform sampler2D texture_diffuse1;
uniform vec3 viewPos;

// const vec3 lightPos = vec3(1.5,2.0,2.0);
const vec3 lightPos = vec3(0, 2, 1.5);
// const vec3 lightColor = vec3(1.0);
const vec3 lightColor = vec3(1.0);

void main()
{
    vec3 ambient = 0.2 * lightColor;

    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm,lightDir),0.0);
    vec3 diffuse = 0.8 * diff * lightColor;

    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(norm,halfwayDir),0.0),32.0);
    vec3 specular = 1.0 * spec * lightColor;

    vec3 texColor = texture(texture_diffuse1, TexCoords).rgb;
    vec3 result = (ambient + diffuse + specular) * texColor;

    FragColor = vec4(result,1.0);
}

// #version 330 core
//
// out vec4 FragColor;
//
// in vec2 TexCoords;
// in vec3 Normal;
// in vec3 FragPos;
//
// uniform sampler2D texture_diffuse1;
//
// void main()
// {
//     vec3 albedo = texture(texture_diffuse1, TexCoords).rgb;
//     FragColor = vec4(albedo, 1.0);
// }
