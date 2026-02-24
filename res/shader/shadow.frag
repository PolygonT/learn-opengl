#version 330 core

struct Material {
    sampler2D diffuse;
};

in vec2 TexCoords;

out vec4 FragColor;

uniform Material material;

void main()
{             
    vec4 texColor = texture(material.diffuse, TexCoords);
    if (texColor.a < 0.1)
        discard;
    // gl_FragDepth = gl_FragCoord.z;
    FragColor = texture(material.diffuse, TexCoords);

}
