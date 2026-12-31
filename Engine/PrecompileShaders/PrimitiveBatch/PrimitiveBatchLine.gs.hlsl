#include "Common.hlsli"

struct GeometryInput
{
    float4 pos : SV_Position;
    float width : POSITION;
    float4 color : COLOR;
};

struct GeometryOutput
{
    float4 color : COLOR;
    float4 pos : SV_Position;
};

[maxvertexcount(4)]
void main(line GeometryInput input[2], inout TriangleStream<GeometryOutput> outputs)
{
    const float2 p0 = input[0].pos.xy;

    const float2 p1 = input[1].pos.xy;

    const float r0 = max(input[0].width, 0.0f);

    const float r1 = max(input[1].width, 0.0f);

    if (r0 <= 0.0f && r1 <= 0.0f)
    {
        return;
    }

    const float2 diff = p1 - p0;

    const float dist = length(diff);

    if (dist <= 1e-5f)
    {
        return;
    }

    const float2 u = diff / dist;

    const float2 n = float2(-u.y, u.x);

    const float2 v0 = r0 * n;

    const float2 v1 = r1 * n;

    GeometryOutput output;

    output.color = input[0].color;

    output.pos = mul(float4(p0 - v0, 0.0, 1.0), perframeResource.proj);

    outputs.Append(output);

    output.pos = mul(float4(p0 + v0, 0.0, 1.0), perframeResource.proj);

    outputs.Append(output);

    output.pos = mul(float4(p1 - v1, 0.0, 1.0), perframeResource.proj);

    outputs.Append(output);

    output.pos = mul(float4(p1 + v1, 0.0, 1.0), perframeResource.proj);

    outputs.Append(output);
}