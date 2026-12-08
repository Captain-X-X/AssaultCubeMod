#version 330 core
// this shader needs a better name...

out vec4 FragColor;
in vec3 vPosition;
in vec4 vColour;
in vec2 vUV;
in int vTextureid;

uniform sampler2D[6] u_Texture0;

void main()
{
    if (vTextureid > 5) {
        FragColor = vColour;
    }
    else {
        FragColor = texture(u_Texture0[vTextureid], vUV) * vColour;
        //FragColor = texture(u_Texture0[vTextureid], vUV);
    }
}