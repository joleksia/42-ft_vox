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
out vec4 v_ambient;

/* uniforms */

uniform mat4 u_model;
uniform mat4 u_proj;
uniform mat4 u_view;

/* constants */

const uvec2 BLOCK_SIZE = uvec2(16, 16);
const uvec2 ATLAS_SIZE = uvec2(256, 256);


const vec2 FT_VOX_CUBE_TEXCOORD[] = vec2[](vec2(0.0, 0.0),
                                           vec2(1.0, 0.0),
                                           vec2(0.0, 1.0),
                                           vec2(1.0, 1.0));


const vec3 FT_VOX_CUBE_NORMAL[] = vec3[](vec3( 0.0,  0.0, -1.0),
                                         vec3( 0.0,  0.0,  1.0),
                                         vec3(-1.0,  0.0,  0.0),
                                         vec3( 1.0,  0.0,  0.0),
                                         vec3( 0.0, -1.0,  0.0),
                                         vec3( 0.0,  1.0,  0.0));


const float FT_VOX_CUBE_AMBIENT[] = float[](0.10f, 0.25f, 0.50f, 1.00f);


void main() {
    /* get quad corner 'index' */
    uint index = uint(gl_VertexID) & 0x3u; /* similar to 'gl_VertexID / 8' */

    /* get 'position' */
    vec3 position = vec3((a_vertex.x >>  0) & 0xffu,
                         (a_vertex.x >>  8) & 0xffu,
                         (a_vertex.x >> 16) & 0xffu);

    /* get 'normal' */
    vec3 normal = FT_VOX_CUBE_NORMAL[(a_vertex.x >> 24) & 0xffu];

    /* get 'texcoord' */
    vec2 texaspect = ATLAS_SIZE / BLOCK_SIZE;
    vec2 texoffset = FT_VOX_CUBE_TEXCOORD[index];
    vec2 texcoord = vec2((a_vertex.y >> 0) & 0xffu,
                         (a_vertex.y >> 8) & 0xffu);

    /* get 'ambient' */
    uvec4 ambient = uvec4(FT_VOX_CUBE_AMBIENT[(a_vertex.y >> 16) & 0xffu]);

    /* set 'v_position' */
    v_position = position;

    /* set 'v_texcoord' */
    v_texcoord = (vec2(texcoord.x, texaspect.y - 1.0 - texcoord.y) + texoffset) / texaspect;

    /* set 'v_normal' */
    v_normal = normal;

    /* set 'v_ambient' */
    v_ambient = ambient; 

    /* set 'gl_Position' */
    gl_Position = u_proj * u_view * u_model * vec4(v_position, 1.0);
}
