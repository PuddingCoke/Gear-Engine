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
    uint useFinalTent;
}

static Texture2D<float4> hdrTexture = ResourceDescriptorHeap[hdrTextureIdx];

static Texture2D<float4> bloomTexture = ResourceDescriptorHeap[bloomTextureIdx];

static Texture2D<float4> lensDirtTexture = ResourceDescriptorHeap[lensDirtTextureIdx];

float4 main(float2 texCoord : TEXCOORD) : SV_TARGET
{
    float3 originColor = hdrTexture.Sample(linearClampSampler, texCoord).rgb;

    float3 bloomColor;

    // useFinalTent 开启时额外做 3x3 tent（9 次采样），观感更柔和但全分辨率开销更高；
    // 关闭时只做 1 次双线性采样（COD 流程原始做法）
    if (useFinalTent != 0)
    {
        float2 texelSize;
        bloomTexture.GetDimensions(texelSize.x, texelSize.y);
        texelSize = radius / texelSize;

        bloomColor = bloomTexture.Sample(linearClampSampler, texCoord + float2(-texelSize.x, -texelSize.y)).rgb;
        bloomColor += bloomTexture.Sample(linearClampSampler, texCoord + float2(0.0, -texelSize.y)).rgb * 2.0;
        bloomColor += bloomTexture.Sample(linearClampSampler, texCoord + float2(texelSize.x, -texelSize.y)).rgb;

        bloomColor += bloomTexture.Sample(linearClampSampler, texCoord + float2(-texelSize.x, 0.0)).rgb * 2.0;
        bloomColor += bloomTexture.Sample(linearClampSampler, texCoord).rgb * 4.0;
        bloomColor += bloomTexture.Sample(linearClampSampler, texCoord + float2(texelSize.x, 0.0)).rgb * 2.0;

        bloomColor += bloomTexture.Sample(linearClampSampler, texCoord + float2(-texelSize.x, texelSize.y)).rgb;
        bloomColor += bloomTexture.Sample(linearClampSampler, texCoord + float2(0.0, texelSize.y)).rgb * 2.0;
        bloomColor += bloomTexture.Sample(linearClampSampler, texCoord + float2(texelSize.x, texelSize.y)).rgb;

        bloomColor *= 0.0625;
    }
    else
    {
        bloomColor = bloomTexture.Sample(linearClampSampler, texCoord).rgb;
    }

    const float3 dirtColor = lensDirtTexture.Sample(linearClampSampler, texCoord).rgb * lensDirtIntensity;

    originColor += intensity * bloomColor * (float3(1.0, 1.0, 1.0) + dirtColor);

    return float4(originColor, 1.0);
}