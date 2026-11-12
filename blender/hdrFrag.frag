#version 330 core
out vec4 FragColor;
in vec2 TexCoords;

uniform sampler2D screenTexture;   // unit 0: the HDR scene
uniform sampler2D bloomBlur;       // unit 1: the blurred bright pass
uniform float sus;                 // exposure

void main()
{
    const float gamma = 2.2;

    vec3 hdrColor = texture(screenTexture, TexCoords).rgb;
    hdrColor += texture(bloomBlur, TexCoords).rgb;   // add bloom before tone mapping
    hdrColor *= sus;                                  // exposure

    vec3 mapped = hdrColor / (hdrColor + vec3(1.0));  // Reinhard
    mapped = pow(mapped, vec3(2.2 / gamma));          // gamma encode

    FragColor = vec4(mapped, 1.0);
}