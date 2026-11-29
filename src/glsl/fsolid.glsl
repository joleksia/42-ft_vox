#version 460 core

layout (location=0)
in vec3 v_position;

layout (location=1)
in vec3 v_normal;

layout (location=2)
in vec2 v_texcoord;


layout (location=0)
out vec4 f_color;


layout (binding=0)
uniform sampler2D u_atlas;
uniform vec4 u_tint = vec4(1.0);


void main() {
    /* get 'sampler' pixel color from 'u_atlas' at 'v_texcoord' */
    vec4 sampler = texture(u_atlas, v_texcoord);

    /* get 'shading' */
    float shading = 0.75 + 0.25 * v_normal.y - 0.1 * abs(v_normal.x);

    /* set 'f_color' */
    f_color = vec4(sampler.rgb * shading, sampler.a) * u_tint;
}
