#version 460 core

layout (location=0)
in uint a_vertex;


layout (location=0)
out vec3 v_position;

layout (location=1)
out vec3 v_normal;

layout (location=2)
out vec2 v_texcoord;


uniform mat4 u_model;
uniform mat4 u_proj;
uniform mat4 u_view;


const uvec2 BLOCK_SIZE = uvec2(16, 16);
const uvec2 ATLAS_SIZE = uvec2(256, 256);

const vec3 FT_VOX_CUBE_POSITION[] = vec3[](vec3(0.0, 0.0, 0.0),
                                           vec3(1.0, 0.0, 0.0),
                                           vec3(0.0, 0.9, 0.0),
                                           vec3(1.0, 0.9, 0.0),
                                           vec3(0.0, 0.0, 1.0),
                                           vec3(1.0, 0.0, 1.0),
                                           vec3(0.0, 0.9, 1.0),
                                           vec3(1.0, 0.9, 1.0));

const vec3 FT_VOX_CUBE_NORMAL[] = vec3[](vec3( 0.0,  0.0, -1.0),
                                         vec3( 0.0,  0.0,  1.0),
                                         vec3(-1.0,  0.0,  0.0),
                                         vec3( 1.0,  0.0,  0.0),
                                         vec3( 0.0, -1.0,  0.0),
                                         vec3( 0.0,  1.0,  0.0));

const vec2 FT_VOX_CUBE_TEXCOORD[] = vec2[](vec2(0.0, 0.0),
                                           vec2(1.0, 0.0),
                                           vec2(0.0, 1.0),
                                           vec2(1.0, 1.0));


void main() {
    /* unpack: 'position' (12-bit) */
    uint x = (a_vertex >>  0) & 0xfu,
         y = (a_vertex >>  4) & 0xfu,
         z = (a_vertex >>  8) & 0xfu;
    uint b = (a_vertex >> 12) & 0xfu;
    uint f = (a_vertex >> 16) & 0xfu;
    uint u = (a_vertex >> 20) & 0xfu,
         v = (a_vertex >> 24) & 0xfu;
   
    /* get 'position' */
    vec3 posoffset = FT_VOX_CUBE_POSITION[b];
    vec3 position = vec3(float(x),
                         float(y),
                         float(z));
    
    /* get 'normal' */
    vec3 normal = FT_VOX_CUBE_NORMAL[f];
    
    /* get 'texcoord' */
    vec2 texaspect = ATLAS_SIZE / BLOCK_SIZE;
    vec2 texoffset = FT_VOX_CUBE_TEXCOORD[gl_VertexID & 0x3u];
    vec2 texcoord = vec2(float(u), texaspect.y - 1.0f - float(v));
    
    /* set 'v_position' */
    v_position = position + posoffset;

    /* set 'v_normal' */
    v_normal = normal;

    /* set 'v_texcoord' */
    v_texcoord = (texcoord + texoffset) / texaspect;

    /* set 'gl_Position' */
    gl_Position = u_proj * u_view * u_model * vec4(v_position, 1.0);
}
