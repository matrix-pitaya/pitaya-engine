#version 460 core

out V2F
{
	vec2 texCoord;
} v2f;

void main()
{
    // Map vertex IDs 0, 1 and 2 to UVs (0, 0), (2, 0) and (0, 2).
    v2f.texCoord = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);

    // Map UVs from [0, 2] to normalized device coordinates in [-1, 3].
    gl_Position = vec4( v2f.texCoord * 2.0 - vec2(1.0), 0.0, 1.0);
}
