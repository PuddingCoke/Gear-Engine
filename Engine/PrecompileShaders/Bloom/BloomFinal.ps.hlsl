#include"Common.hlsli"

cbuffer BloomParam : register(PER_INVOKE_CONSTANTS)
{
    uint hdrTextureIdx;
    uint bloomTextureIdx;
    uint lensDirtTextureIdx;
    float threshold;
    float intensity;
    float softThreshold;
    float lensDirtIntensity;
    float radius;
}

static Texture2D<float4> hdrTexture = ResourceDescriptorHeap[hdrTextureIdx];

static Texture2D<float4> bloomTexture = ResourceDescriptorHeap[bloomTextureIdx];

static Texture2D<float4> lensDirtTexture = ResourceDescriptorHeap[lensDirtTextureIdx];

float4 main(float2 texCoord : TEXCOORD) : SV_TARGET
{
    float3 originColor = hdrTexture.Sample(linearClampSampler, texCoord).rgb;

    float2 texelSize;
    bloomTexture.GetDimensions(texelSize.x, texelSize.y);
    texelSize = radius / texelSize;

    float3 bloomColor = bloomTexture.Sample(linearClampSampler, texCoord + float2(-texelSize.x, -texelSize.y)).rgb;
    bloomColor += bloomTexture.Sample(linearClampSampler, texCoord + float2(0.0, -texelSize.y)).rgb * 2.0;
    bloomColor += bloomTexture.Sample(linearClampSampler, texCoord + float2(texelSize.x, -texelSize.y)).rgb;

    bloomColor += bloomTexture.Sample(linearClampSampler, texCoord + float2(-texelSize.x, 0.0)).rgb * 2.0;
    bloomColor += bloomTexture.Sample(linearClampSampler, texCoord).rgb * 4.0;
    bloomColor += bloomTexture.Sample(linearClampSampler, texCoord + float2(texelSize.x, 0.0)).rgb * 2.0;

    bloomColor += bloomTexture.Sample(linearClampSampler, texCoord + float2(-texelSize.x, texelSize.y)).rgb;
    bloomColor += bloomTexture.Sample(linearClampSampler, texCoord + float2(0.0, texelSize.y)).rgb * 2.0;
    bloomColor += bloomTexture.Sample(linearClampSampler, texCoord + float2(texelSize.x, texelSize.y)).rgb;

    bloomColor *= 0.0625;

    const float3 dirtColor = lensDirtTexture.Sample(linearClampSampler, texCoord).rgb * lensDirtIntensity;

    originColor += intensity * bloomColor * (float3(1.0, 1.0, 1.0) + dirtColor);

    return float4(originColor, 1.0);
}