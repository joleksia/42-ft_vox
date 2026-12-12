#version 460 core

/* inputs */

layout (location=0)
in uvec2 a_vertex;

/* outputs */

layout (location=0)
out vec3 v_position;

layout (location=1)
out vec2 v_texcoord;

layout (location=2)
out vec3 v_normal;

layout (location=3)
out float v_ambient;

/* uniforms */

uniform mat4 u_matrix_p = mat4(1.0);
uniform mat4 u_matrix_v = mat4(1.0);
uniform mat4 u_matrix_m = mat4(1.0);
uniform float u_ambient_curve[4] = float[4](0.45, 0.65, 0.82, 1.0);

/* constants */

const uvec2 BLOCK_SIZE = uvec2(16, 16);
const uvec2 ATLAS_SIZE = uvec2(256, 256);


void main() {
    /* get 'lo' and 'hi' values */
    uint lo = a_vertex.x;
    uint hi = a_vertex.y;


    /* get 'position' */
    vec3 position = vec3((lo >>  0) & 0xffu,
                         (lo >>  8) & 0xffu,
                         (lo >> 16) & 0xffu);
    
    /* set 'v_position' */
    v_position = position;


    /* get 'texcoord' */
    vec2 texaspect = ATLAS_SIZE / BLOCK_SIZE;
    vec2 texcoord = vec2((hi >> 0) & 0xffu,
                         (hi >> 8) & 0xffu);

    /* set 'v_texcoord' */
    v_texcoord = vec2(texcoord.x, texcoord.y) / texaspect;


    /* get 'normal' */
    uint normal = (lo >> 24) & 0xffu;

    /* set 'v_normal' */
    v_normal = vec3(((normal >> 0) & 0x1) * (1.0 - 2.0 * ((normal >> 1) & 0x1)),
                    ((normal >> 2) & 0x1) * (1.0 - 2.0 * ((normal >> 3) & 0x1)),
                    ((normal >> 4) & 0x1) * (1.0 - 2.0 * ((normal >> 5) & 0x1)));


    /* get 'ambient' */
    uint ambient = (hi >> 16) & 0xffu;

    /* set 'v_ambient' */
    v_ambient = u_ambient_curve[ambient]; 


    /* set 'gl_Position' */
    gl_Position = u_matrix_p *
                  u_matrix_v *
                  u_matrix_m *
                  vec4(v_position, 1.0);
}
