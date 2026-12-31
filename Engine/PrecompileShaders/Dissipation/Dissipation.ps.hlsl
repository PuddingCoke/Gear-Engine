#include"Common.hlsli"

cbuffer DissipationParam : register(PER_INVOKE_CONSTANTS)
{
    uint inputTextureIndex;
    float dissipationSpeed;
}

static Texture2D inputTexture = ResourceDescriptorHeap[inputTextureIndex];

float4 main(const float2 texCoord : TEXCOORD) : SV_TARGET
{
    const float dissipation = exp(-dissipationSpeed * perframeResource.deltaTime);
    
    return inputTexture.Sample(linearClampSampler, texCoord) * dissipation;
}
