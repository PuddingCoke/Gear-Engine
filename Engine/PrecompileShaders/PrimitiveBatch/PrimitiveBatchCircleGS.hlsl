#include "Common.hlsli"

#define CIRCLE_SEGMENTS 63

struct GeometryInput
{
    float4 pos : SV_Position;
    float radius : TEXCOORD0;
    float width : TEXCOORD1;
    float4 color : COLOR;
};

struct GeometryOutput
{
    float4 color : COLOR;
    float4 pos : SV_Position;
};

[maxvertexcount((CIRCLE_SEGMENTS + 1) * 2)]
void main(point GeometryInput input[1], inout TriangleStream<GeometryOutput> outputs)
{
    const float innerRadius = max(input[0].radius - input[0].width * 0.5f, 0.0f);

    const float outerRadius = input[0].radius + input[0].width * 0.5f;

    GeometryOutput output;

    output.color = input[0].color;

    for (uint i = 0; i <= CIRCLE_SEGMENTS; ++i)
    {
        const float angle = 6.283185307179586f * float(i) / float(CIRCLE_SEGMENTS);

        const float2 dir = float2(cos(angle), sin(angle));

        output.pos = mul(float4(input[0].pos.xy + innerRadius * dir, 0.0, 1.0), perframeResource.proj);

        outputs.Append(output);

        output.pos = mul(float4(input[0].pos.xy + outerRadius * dir, 0.0, 1.0), perframeResource.proj);

        outputs.Append(output);
    }
}