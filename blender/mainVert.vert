#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 texCoord;
layout(location = 3) in vec3 aTangent;
layout(location = 4) in vec3 aBitangent;

out vec3 fragNormal;
out vec2 texCoords;
out vec3 FragPos;
out vec4 FragPosLightSpace[4];
out mat3 TBN;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 lightSpaceMatrix[4];

void main()
{
    FragPos = vec3(model * vec4(aPos, 1.0));
    gl_Position = projection * view * vec4(FragPos, 1.0);
    fragNormal = transpose(inverse(mat3(model))) * aNormal;
    texCoords = texCoord;
    vec3 N = normalize(vec3(model * vec4(aNormal, 0.0)));
    vec3 T = normalize(vec3(model * vec4(aTangent, 0.0)));
    T = normalize(T - dot(T, N) * N);
    vec3 Bw = vec3(model * vec4(aBitangent, 0.0));
    float sgn = (dot(cross(N, T), Bw) < 0.0) ? -1.0 : 1.0;
    vec3 B = cross(N, T) * sgn;
    TBN = mat3(T, B, N);
    FragPosLightSpace[0] = lightSpaceMatrix[0] * vec4(FragPos, 1.0);
    FragPosLightSpace[1] = lightSpaceMatrix[1] * vec4(FragPos, 1.0);
    FragPosLightSpace[2] = lightSpaceMatrix[2] * vec4(FragPos, 1.0);
    FragPosLightSpace[3] = lightSpaceMatrix[3] * vec4(FragPos, 1.0);
}