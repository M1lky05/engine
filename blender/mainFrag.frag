#version 330 core

in vec3 fragNormal;
in vec2 texCoords;
in vec3 FragPos;
in vec4 FragPosLightSpace[4];
in mat3 TBN;

layout (location = 0) out vec4 FragColor;
layout (location = 1) out vec4 BrightColor;  

uniform sampler2D diffuseMap;
uniform sampler2D specMap;
uniform sampler2D mappingStuff;
uniform sampler2D parMap;
uniform vec3 viewPos;
uniform vec3 lightPos[10];
uniform vec3 lightColour[10];
uniform vec3 direction[10];
uniform vec3 pointPos;
uniform float cutOff[10];
uniform float outcutOff[10];
uniform float reflectivity;
uniform float pointLocFarPlane;
uniform int pointLoc;
uniform samplerCube cubemap;
uniform sampler2D shadowMap[4];
uniform samplerCube pointShadow;
uniform int lightType[10];
uniform float ambient;
uniform int lightCount;
uniform int meep;
uniform vec3 tint;
uniform float specStrength;

uniform float height_scale;

vec2 ParallaxMapping(vec2 texCoordsMreh, vec3 viewDir){
    const float minLayers = 8.0;
    const float maxLayers = 32.0;
    
    float numLayers = mix(maxLayers, minLayers, max(dot(vec3(0.0, 0.0, 1.0), viewDir), 0.0));  

    float layerDepth = 1.0 / numLayers;

    float currentLayerDepth = 0.0;

    vec2 P = viewDir.xy * height_scale; 
    vec2 deltaTexCoords = P / numLayers;

    vec2 currentTexCoords = texCoordsMreh;
    float currentDepthMapValue = texture(parMap, currentTexCoords).r;

    while(currentLayerDepth < currentDepthMapValue)
    {
    // shift texture coordinates along direction of P
    currentTexCoords -= deltaTexCoords;
    // get depthmap value at current texture coordinates
    currentDepthMapValue = texture(parMap, currentTexCoords).r;  
    // get depth of next layer
    currentLayerDepth += layerDepth;  
    }

    vec2 prevTexCoords = currentTexCoords + deltaTexCoords;
    
    float afterDepth  = currentDepthMapValue - currentLayerDepth;
    float beforeDepth = texture(parMap, prevTexCoords).r - currentLayerDepth + layerDepth;

    float weight = afterDepth / (afterDepth - beforeDepth);
    vec2 finalTexCoords = prevTexCoords * weight + currentTexCoords * (1.0 - weight);
    
    return finalTexCoords;  

/*    float height =  texture(parMap, texCoordsMreh).r;    
    vec2 p = viewDir.xy / viewDir.z * (height * height_scale);
    return texCoordsMreh - p; */
}

float ShadowCalculation(vec4 fragPosLightSpace, sampler2D map)
{
    vec3 proj = fragPosLightSpace.xyz / fragPosLightSpace.w;
    proj = proj * 0.5 + 0.5;
    if (proj.z > 1.0) return 0.0;
    float bias = 0.001;
    float shadow = 0.0;
    vec2 texelSize = 1.0 / textureSize(map, 0);
    for (int x = -1; x <= 1; x++)
        for (int y = -1; y <= 1; y++)
        {
            float pcf = texture(map, proj.xy + vec2(x, y) * texelSize).r;
            shadow += (proj.z - bias > pcf) ? 1.0 : 0.0;
        }
    return shadow / 9.0;
}

float ShadowCalculationPoint(vec3 fragPos, samplerCube map)
{
    vec3 fragToLight = fragPos - pointPos;
    float closestDepth = texture(map, fragToLight).r;
    closestDepth *= pointLocFarPlane;
    float currentDepth = length(fragToLight);
    float bias = 0.05;
    float shadow = currentDepth - bias > closestDepth ? 1.0 : 0.0;
    return shadow;
}

void main()
{
    float s0 = ShadowCalculation(FragPosLightSpace[0], shadowMap[0]);
    float s1 = ShadowCalculation(FragPosLightSpace[1], shadowMap[1]);
    float s2 = ShadowCalculation(FragPosLightSpace[2], shadowMap[2]);
    float s3 = ShadowCalculation(FragPosLightSpace[3], shadowMap[3]);
    float sp0 = ShadowCalculationPoint(FragPos, pointShadow);

    vec3 viewDir   = normalize(viewPos - FragPos);
    vec3 viewDirTS = transpose(TBN) * viewDir;

    vec2 uv = texCoords;
    if (height_scale > 0.0)
    {
        uv = ParallaxMapping(texCoords, viewDirTS);
        if (uv.x > 1.0 || uv.y > 1.0 || uv.x < 0.0 || uv.y < 0.0)
            discard;
    }
    vec2 tuv = uv * meep;

    vec3 norm = normalize(TBN * (texture(mappingStuff, tuv).rgb * 2.0 - 1.0));
    vec3 R = reflect(-viewDir, normalize(fragNormal));
    vec3 lighting = vec3(0.0);
    float specMask = texture(specMap, tuv).r;

    for (int i = 0; i < lightCount; i++)
    {
        vec3 light = lightPos[i] - FragPos;
        float lightDist = length(light);
        vec3 lightDir = light / lightDist;
        float lightAtten = 1.0;
        float intensity = 1.0;
        vec3 strength = vec3(1.0);

        if (lightType[i] == 1)
        {
            float range = 10.0;
            float brightness = 0.045;
            float window = clamp(1.0 - pow(lightDist / range, 4.0), 0.0, 1.0);
            lightAtten = brightness * (window * window) / (1.0 + lightDist * lightDist);
        }

        if (lightType[i] == 3)
        {
            lightDir = normalize(lightPos[i]);
        }

        if (lightType[i] == 2)
        {
            float theta = dot(lightDir, normalize(-direction[i]));
            float epsilon = cutOff[i] - outcutOff[i];
            float t = clamp((theta - outcutOff[i]) / epsilon, 0.0, 1.0);
            intensity = t * t;
            intensity = max(intensity, 0.007);
            float range = 30.0;
            float window = clamp(1.0 - pow(lightDist / range, 4.0), 0.0, 1.0);
            lightAtten = window * window / (1.0 + lightDist * lightDist * 0.01);
        }

        vec3 halfway = normalize(lightDir + viewDir);
        float lit = max(dot(norm, lightDir), 0.0);
        float spec = pow(max(dot(norm, halfway), 0.0), 32.0);
        //vec3 ligcolgam = pow(lightColour[i], vec3(2.2));
        vec3 ligcolgam = lightColour[i];

        float shadowFactor = 1.0;
        if (i == 0) shadowFactor = 1.0 - s0;
        if (i == 1) shadowFactor = 1.0 - s1;
        if (i == 2) shadowFactor = 1.0 - s2;
        if (i == 3) shadowFactor = 1.0 - s3;
        if (i == pointLoc) shadowFactor = 1.0 - sp0;

        lighting += ligcolgam * (0.7 * lit + specStrength * spec * specMask) * lightAtten * intensity * shadowFactor;    
}

    vec3 reflected = texture(cubemap, R).rgb;
    float gamma = 2.2;
    vec3 texColour = pow(texture(diffuseMap, tuv).rgb, vec3(gamma));
    vec3 surface = mix(texColour, reflected, reflectivity);
    vec3 thing = pow(tint, vec3(2.2));
    vec3 colour = surface * thing * (ambient + lighting);

    // FragColor = vec4(norm * 0.5 + 0.5, 1.0);
    //FragColor = vec4(pow(colour.rgb, vec3(2.2)), 1.0);
    // FragColor = vec4(texCoords, 0.0, 1.0);
    FragColor = vec4(colour, 1.0);

    float brightness = dot(FragColor.rgb, vec3(0.2126, 0.7152, 0.0722));
    if(brightness > 1.0) {BrightColor = vec4(FragColor.rgb, 1.0);}
    else {BrightColor = vec4(0.0, 0.0, 0.0, 1.0);}

}