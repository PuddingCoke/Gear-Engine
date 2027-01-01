#include"Common.hlsli"

cbuffer BloomUpsampleParam : register(PER_INVOKE_CONSTANTS)
{
    uint sourceTextureIdx;
    float radius;
};

static Texture2D<float4> sourceTexture = ResourceDescriptorHeap[sourceTextureIdx];

float4 main(float2 texCoord : TEXCOORD) : SV_TARGET
{
    float2 texelSize;
    sourceTexture.GetDimensions(texelSize.x, texelSize.y);
    texelSize = radius / texelSize;

    float3 color = sourceTexture.Sample(linearClampSampler, texCoord + float2(-texelSize.x, -texelSize.y)).rgb;
    color += sourceTexture.Sample(linearClampSampler, texCoord + float2(0.0, -texelSize.y)).rgb * 2.0;
    color += sourceTexture.Sample(linearClampSampler, texCoord + float2(texelSize.x, -texelSize.y)).rgb;

    color += sourceTexture.Sample(linearClampSampler, texCoord + float2(-texelSize.x, 0.0)).rgb * 2.0;
    color += sourceTexture.Sample(linearClampSampler, texCoord).rgb * 4.0;
    color += sourceTexture.Sample(linearClampSampler, texCoord + float2(texelSize.x, 0.0)).rgb * 2.0;

    color += sourceTexture.Sample(linearClampSampler, texCoord + float2(-texelSize.x, texelSize.y)).rgb;
    color += sourceTexture.Sample(linearClampSampler, texCoord + float2(0.0, texelSize.y)).rgb * 2.0;
    color += sourceTexture.Sample(linearClampSampler, texCoord + float2(texelSize.x, texelSize.y)).rgb;

    return float4(color * 0.0625, 1.0);
}
