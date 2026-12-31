#include"Common.hlsli"

cbuffer DissipationParam : register(PER_INVOKE_CONSTANTS)
{
    uint textureIndex;
    float dissipationSpeed;
    uint numChannels;
}

[numthreads(16, 16, 1)]
void main(const uint2 DTid : SV_DispatchThreadID)
{
    const float dissipation = exp(-dissipationSpeed * perframeResource.deltaTime);
    
    if (numChannels == 1)
    {
        RWTexture2D<float> texture = ResourceDescriptorHeap[textureIndex];
        
        texture[DTid] *= dissipation;
    }
    else if (numChannels == 2)
    {
        RWTexture2D<float2> texture = ResourceDescriptorHeap[textureIndex];
        
        texture[DTid] *= dissipation;
    }
    else if (numChannels == 4)
    {
        RWTexture2D<float4> texture = ResourceDescriptorHeap[textureIndex];
        
        texture[DTid] *= dissipation;
    }
}
