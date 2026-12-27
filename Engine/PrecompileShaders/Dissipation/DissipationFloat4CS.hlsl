#include"Common.hlsli"

cbuffer DissipationParam : register(PER_INVOKE_CONSTANTS)
{
    uint textureIndex;
    float dissipationSpeed;
}

static RWTexture2D<float4> texture = ResourceDescriptorHeap[textureIndex];

[numthreads(16, 16, 1)]
void main(const uint2 DTid : SV_DispatchThreadID)
{
    const float dissipation = exp(-dissipationSpeed * perframeResource.deltaTime);
    
    texture[DTid] *= dissipation;
}
