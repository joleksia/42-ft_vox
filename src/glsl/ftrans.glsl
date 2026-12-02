#version 460 core

layout (location=0)
in vec3 v_position;

layout (location=1)
in vec2 v_texcoord;


layout (location=0)
out vec4 f_color;


layout (binding=0)
uniform sampler2D u_atlas;
uniform vec4 u_tint = vec4(1.0);


void main() {
    /* apply 'u_atlas' to 'f_color' */ 
    f_color = texture(u_atlas, v_texcoord);

    /* apply 'u_tint' to 'f_color' */
    f_color *= u_tint;
}
