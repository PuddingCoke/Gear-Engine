#include"Common.hlsli"

cbuffer TrailFadeParam : register(PER_INVOKE_CONSTANTS)
{
    float fadeAlpha;
}

float4 main(const float2 texCoord : TEXCOORD) : SV_TARGET
{
    return float4(0.f, 0.f, 0.f, fadeAlpha);
}
