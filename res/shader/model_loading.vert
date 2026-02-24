#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoords;
out vec4 FragPosLightSpace;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 meshMatrix;
uniform mat4 lightSpaceMatrix;

void main()
{
    vec4 FragPos4 = model * vec4(aPos, 1.0);
    FragPos = vec3(FragPos4);
    //if have non-uniform scale, shoule multi normal matrix
    Normal = mat3(transpose(inverse(model))) * aNormal;

    TexCoords = aTexCoords;    
    FragPosLightSpace = lightSpaceMatrix * FragPos4;
    gl_Position = projection * view * meshMatrix * model * vec4(aPos, 1.0);

}
