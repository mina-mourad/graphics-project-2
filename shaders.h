// =====================================================================
//  shaders.h : all GLSL source code of the haunted house
//  (kept as strings, the same way Lab 5 keeps its shaders inside the
//   .cpp files - shader.h from Lab 5 compiles them)
// =====================================================================
#ifndef SHADERS_H
#define SHADERS_H

// ---------------------------------------------------------------------
// 1) Lighting shader for every textured model
// Source: Lab 5 - 6_multiple_lights.cpp (lightingVS / lightingFS)
// Changes:
//   * NR_POINT_LIGHTS is 2 (lamp/candle + TV/ghost glow) instead of 4.
//   * The Material samplers are named texture_diffuse1 / texture_specular1
//     because Lab 4's mesh.h sets exactly these names when it draws a mesh.
//   * objectTint multiplies the final colour (idea from Lab 2's u_Tint and
//     Lab 5 - 1_colors.cpp "lightColor * objectColor"). White (1,1,1) = no
//     change; it is used for the colour-change interactions/horror effects.
// ---------------------------------------------------------------------
const char* lightingVS = R"(
#version 430 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoords;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;   // normal matrix (Lab 5, chapter 2)
    TexCoords = aTexCoords;

    gl_Position = projection * view * vec4(FragPos, 1.0);
}
)";

const char* lightingFS = R"(
#version 430 core
out vec4 FragColor;

struct Material {
    sampler2D texture_diffuse1;    // diffuse map  (Lab 5, chapter 4: lighting maps)
    sampler2D texture_specular1;   // specular map (grey = how shiny)
    float shininess;
};

struct DirLight {        // moonlight (Lab 5 - 5_1_light_casters_directional.cpp)
    vec3 direction;

    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct PointLight {      // lamp / candle (Lab 5 - 5_2_light_casters_point.cpp)
    vec3 position;

    float constant;
    float linear;
    float quadratic;

    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct SpotLight {       // flashlight (Lab 5 - 5_3_light_casters_spot.cpp)
    vec3 position;
    vec3 direction;
    float cutOff;
    float outerCutOff;

    float constant;
    float linear;
    float quadratic;

    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

#define NR_POINT_LIGHTS 2

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

uniform vec3 viewPos;
uniform DirLight dirLight;
uniform PointLight pointLights[NR_POINT_LIGHTS];
uniform SpotLight spotLight;
uniform Material material;
uniform vec3 objectTint;

// function prototypes
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir);
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir);
vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir);

void main()
{
    // properties
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);

    // phase 1: directional lighting (moon)
    vec3 result = CalcDirLight(dirLight, norm, viewDir);
    // phase 2: point lights (lamp/candle and TV/ghost glow)
    for (int i = 0; i < NR_POINT_LIGHTS; i++)
        result += CalcPointLight(pointLights[i], norm, FragPos, viewDir);
    // phase 3: spot light (flashlight)
    result += CalcSpotLight(spotLight, norm, FragPos, viewDir);

    FragColor = vec4(result * objectTint, 1.0);
}

// calculates the color when using a directional light.
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir)
{
    vec3 lightDir = normalize(-light.direction);
    // diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);
    // specular shading
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    // combine results
    vec3 ambient = light.ambient * vec3(texture(material.texture_diffuse1, TexCoords));
    vec3 diffuse = light.diffuse * diff * vec3(texture(material.texture_diffuse1, TexCoords));
    vec3 specular = light.specular * spec * vec3(texture(material.texture_specular1, TexCoords));
    return (ambient + diffuse + specular);
}

// calculates the color when using a point light.
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir)
{
    vec3 lightDir = normalize(light.position - fragPos);
    // diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);
    // specular shading
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    // attenuation
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));
    // combine results
    vec3 ambient = light.ambient * vec3(texture(material.texture_diffuse1, TexCoords));
    vec3 diffuse = light.diffuse * diff * vec3(texture(material.texture_diffuse1, TexCoords));
    vec3 specular = light.specular * spec * vec3(texture(material.texture_specular1, TexCoords));
    ambient *= attenuation;
    diffuse *= attenuation;
    specular *= attenuation;
    return (ambient + diffuse + specular);
}

// calculates the color when using a spot light.
vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir)
{
    vec3 lightDir = normalize(light.position - fragPos);
    // diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);
    // specular shading
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    // attenuation
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));
    // spotlight intensity (soft edge)
    float theta = dot(lightDir, normalize(-light.direction));
    float epsilon = light.cutOff - light.outerCutOff;
    float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);
    // combine results
    vec3 ambient = light.ambient * vec3(texture(material.texture_diffuse1, TexCoords));
    vec3 diffuse = light.diffuse * diff * vec3(texture(material.texture_diffuse1, TexCoords));
    vec3 specular = light.specular * spec * vec3(texture(material.texture_specular1, TexCoords));
    ambient *= attenuation * intensity;
    diffuse *= attenuation * intensity;
    specular *= attenuation * intensity;
    return (ambient + diffuse + specular);
}
)";

// ---------------------------------------------------------------------
// 2) Light source shader (the glowing lamp bulb and candle flame)
// Source: Lab 5 - 6_multiple_lights.cpp (lightCubeVS / lightCubeFS)
// Change: instead of always white, it outputs lightColor
//         (Lab 5 - 1_colors.cpp uses the same uniform name).
// ---------------------------------------------------------------------
const char* lightCubeVS = R"(
#version 430 core
layout (location = 0) in vec3 aPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
)";

const char* lightCubeFS = R"(
#version 430 core
out vec4 FragColor;

uniform vec3 lightColor;

void main()
{
    FragColor = vec4(lightColor, 1.0);
}
)";

// ---------------------------------------------------------------------
// 3) GUI shader (buttons, icons, crosshair, horror indicator)
// Source: Lab 3 - Lab3ExtraNotes.cpp vertex shader (position only + u_Transform)
//         Lab 2 - main.cpp fragment shader (a colour uniform, like u_Tint)
// ---------------------------------------------------------------------
const char* guiVS = R"(
#version 430 core
layout (location = 0) in vec3 aPos;

uniform mat4 u_Transform;

void main()
{
    gl_Position = u_Transform * vec4(aPos, 1.0);
}
)";

const char* guiFS = R"(
#version 430 core
out vec4 FragColor;

uniform vec3 u_Color;

void main()
{
    FragColor = vec4(u_Color, 1.0);
}
)";

#endif
