#version 460 core

layout (location = 0) in vec3 aPos;
layout (location = 4) in vec4 aBoneWeights;
layout (location = 5) in vec4 aBoneIndices;

layout(std140, binding = 0) uniform CameraSnapshot
{
    mat4 View;
    mat4 Projection;
    mat4 ViewProjection;
    vec4 Position;
};

struct InstanceInfo
{
    mat4 Model;
    mat4 Normal;
	uvec4 Params;
};

layout(std430, binding = 0) readonly buffer InstanceInfoSSBO
{
    InstanceInfo InstanceInfos[];
};

layout(std430, binding = 1) readonly buffer BoneMatrices
{
    mat4 Bones[];
};

void main()
{
    uint index = gl_BaseInstance + gl_InstanceID;
    uvec2 palette = InstanceInfos[index].Params.zw;
    mat4 boneTransform = mat4(0.0);
    float totalWeight = 0.0;
    for (int i = 0; i < 4; ++i)
    {
        int boneId = int(aBoneIndices[i]);
        float weight = aBoneWeights[i];
        if (weight > 0.0 && boneId >= 0 && uint(boneId) < palette.y)
        {
            boneTransform += Bones[palette.x + uint(boneId)] * weight;
            totalWeight += weight;
        }
    }
    boneTransform = totalWeight > 0.0 ? boneTransform / totalWeight : mat4(1.0);
    vec4 skinnedPos = boneTransform * vec4(aPos, 1.0);
    gl_Position = ViewProjection * InstanceInfos[index].Model * skinnedPos;
}
