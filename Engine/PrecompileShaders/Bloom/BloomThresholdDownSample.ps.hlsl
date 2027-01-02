#include"Common.hlsli"

cbuffer BloomDownSampleParam : register(PER_INVOKE_CONSTANTS)
{
    uint sourceTextureIdx;
    float threshold;
    float softThreshold;
    uint useKaris;
    float strengthTweak;
};

static Texture2D<float4> sourceTexture = ResourceDescriptorHeap[sourceTextureIdx];

float RGBToLuminance(float3 color)
{
    return dot(color, float3(0.2126, 0.7152, 0.0722));
}

float KarisAverage(float3 col)
{
    const float luma = RGBToLuminance(max(col, float3(0.0, 0.0, 0.0))) * (1.0 - strengthTweak);
    return 1.0 / (1.0 + luma);
}

float3 thresholdColor(float3 color)
{
    color = max(color, float3(0.0, 0.0, 0.0));

    const float brightness = max(color.r, max(color.g, color.b));

    const float knee = threshold * softThreshold;

    float soft = brightness - threshold + knee;

    soft = clamp(soft, 0.0, 2.0 * knee);

    soft = soft * soft / (4.0 * knee + 0.00001);

    const float contribution = max(soft, brightness - threshold) / max(brightness, 0.00001);

    return color * contribution;
}

float3 sampleColor(float2 texCoord)
{
    return thresholdColor(sourceTexture.Sample(linearClampSampler, texCoord).rgb);
}

float4 main(float2 texCoord : TEXCOORD) : SV_TARGET
{
    float2 texelSize;
    sourceTexture.GetDimensions(texelSize.x, texelSize.y);
    texelSize = 1.0 / texelSize;

    const float2 t2 = texelSize * 2.0;

    const float3 a = sampleColor(texCoord + float2(-t2.x, t2.y));
    const float3 b = sampleColor(texCoord + float2(0.0, t2.y));
    const float3 c = sampleColor(texCoord + float2(t2.x, t2.y));

    const float3 d = sampleColor(texCoord + float2(-t2.x, 0.0));
    const float3 e = sampleColor(texCoord);
    const float3 f = sampleColor(texCoord + float2(t2.x, 0.0));

    const float3 g = sampleColor(texCoord + float2(-t2.x, -t2.y));
    const float3 h = sampleColor(texCoord + float2(0.0, -t2.y));
    const float3 i = sampleColor(texCoord + float2(t2.x, -t2.y));

    const float3 j = sampleColor(texCoord + float2(-texelSize.x, texelSize.y));
    const float3 k = sampleColor(texCoord + float2(texelSize.x, texelSize.y));
    const float3 l = sampleColor(texCoord + float2(-texelSize.x, -texelSize.y));
    const float3 m = sampleColor(texCoord + float2(texelSize.x, -texelSize.y));

    float3 color;

    if (useKaris != 0)
    {
        float3 groups[5];
        groups[0] = (a + b + d + e) * (0.125f / 4.0f);
        groups[1] = (b + c + e + f) * (0.125f / 4.0f);
        groups[2] = (d + e + g + h) * (0.125f / 4.0f);
        groups[3] = (e + f + h + i) * (0.125f / 4.0f);
        groups[4] = (j + k + l + m) * (0.5f / 4.0f);

        color = groups[0] * KarisAverage(groups[0]) + groups[1] * KarisAverage(groups[1]) +
                groups[2] * KarisAverage(groups[2]) + groups[3] * KarisAverage(groups[3]) +
                groups[4] * KarisAverage(groups[4]);
    }
    else
    {
        color = e * 0.125f;
        color += (a + c + g + i) * 0.03125f;
        color += (b + d + f + h) * 0.0625f;
        color += (j + k + l + m) * 0.125f;
    }

    return float4(color, 1.0);
}
