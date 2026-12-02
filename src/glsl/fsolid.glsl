#version 460 core

/* inputs */

layout (location=0)
in vec3 v_position;

layout (location=1)
in vec2 v_texcoord;

layout (location=2)
in vec3 v_normal;

layout (location=3)
in vec4 v_ambient;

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

    /* apply 'ao' to 'f_color' */
    float ao0 = mix(v_ambient.x, v_ambient.y, fract(v_texcoord.x));
    float ao1 = mix(v_ambient.z, v_ambient.w, fract(v_texcoord.x));
    float ao  = mix(ao0, ao1, fract(v_texcoord.y));
    f_color.rgb *= ao;

    /* apply 'u_tint' to 'f_color' */
    f_color *= u_tint;
}
