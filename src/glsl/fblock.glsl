#version 460 core

/* inputs */

layout (location=0)
in vec3 v_position;

layout (location=1)
in vec2 v_texcoord;

layout (location=2)
in vec3 v_normal;

layout (location=3)
in float v_ambient;

/* outputs */

layout (location=0)
out vec4 f_color;

/* uniforms */

layout (binding=0)
uniform sampler2D u_atlas;

uniform vec4 u_tint = vec4(1.0);


void main() {
    /* apply 'u_atlas' to 'f_color' */ 
    f_color = texture(u_atlas, v_texcoord);

    /* apply 'v_ambient' to 'f_color' */
    f_color.rgb *= v_ambient;

    /* apply 'u_tint' to 'f_color' */
    f_color *= u_tint;
}
