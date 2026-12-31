#include"Common.hlsli"

cbuffer BurstFlashParam : register(PER_INVOKE_CONSTANTS)
{
    float2 centerUV;
    float radius;
    float padding;
}

float4 main(const float2 texCoord : TEXCOORD) : SV_TARGET
{
    const float2 deltaPixels = (texCoord - centerUV) * perframeResource.screenSize;
    const float t = length(deltaPixels) / radius;

    const float4 white = float4(1.f, 1.f, 1.f, 1.f);
    const float4 orangeOuter = float4(1.f, 160.f / 255.f, 20.f / 255.f, 0.2f);
    const float4 orangeMid = float4(1.f, 140.f / 255.f, 20.f / 255.f, 0.11f);
    const float4 orangeEdge = float4(1.f, 120.f / 255.f, 20.f / 255.f, 0.f);

    if (t <= 0.024f)
    {
        return white;
    }

    if (t < 0.125f)
    {
        return lerp(white, orangeOuter, (t - 0.024f) / (0.125f - 0.024f));
    }

    if (t < 0.32f)
    {
        return lerp(orangeOuter, orangeMid, (t - 0.125f) / (0.32f - 0.125f));
    }

    if (t < 1.f)
    {
        return lerp(orangeMid, orangeEdge, (t - 0.32f) / (1.f - 0.32f));
    }

    return float4(0.f, 0.f, 0.f, 0.f);
}
