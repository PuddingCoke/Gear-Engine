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

#define CAP_SEGMENTS 16
#define DISK_SEGMENTS 32

static const float PI = 3.14159265358979323846f;

void Emit(inout TriangleStream<GeometryOutput> outputs, const float4 color, const float2 worldPos)
{
    GeometryOutput output;

    output.color = color;

    output.pos = mul(float4(worldPos, 0.0, 1.0), perframeResource.proj);

    outputs.Append(output);
}

[maxvertexcount(128)]
void main(line GeometryInput input[2], inout TriangleStream<GeometryOutput> outputs)
{
    const float4 color = input[0].color;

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

    //两个圆重合或发生包含时，凸包退化为较大半径的圆
    if (dist <= 1e-5f || abs(r1 - r0) >= dist)
    {
        const float2 center = (r1 >= r0) ? p1 : p0;

        const float radius = max(r0, r1);

        const float2 u = (dist > 1e-5f) ? diff / dist : float2(1.0f, 0.0f);

        const float2 n = float2(-u.y, u.x);

        Emit(outputs, color, center - radius * u);

        for (uint i = 1; i < DISK_SEGMENTS; ++i)
        {
            const float t = float(i) / float(DISK_SEGMENTS);

            const float aTop = PI - t * PI;

            const float aBottom = PI + t * PI;

            Emit(outputs, color, center + radius * (cos(aTop) * u + sin(aTop) * n));

            Emit(outputs, color, center + radius * (cos(aBottom) * u + sin(aBottom) * n));
        }

        Emit(outputs, color, center + radius * u);

        return;
    }

    const float2 u = diff / dist;

    const float2 n = float2(-u.y, u.x);

    //两端圆的半径差决定公切线的倾斜角
    const float s = (r1 - r0) / dist;

    const float beta = asin(s);

    const float c = cos(beta);

    const float2 nPlus = -s * u + c * n;

    const float2 nMinus = -s * u - c * n;

    //起点端与终点端圆弧的半张角
    const float startHalfAngle = PI * 0.5f - beta;

    const float endHalfAngle = PI * 0.5f + beta;

    //从起点端的后缘极值点开始
    Emit(outputs, color, p0 - r0 * u);

    for (uint i = 1; i < CAP_SEGMENTS; ++i)
    {
        const float t = float(i) / float(CAP_SEGMENTS);

        const float angleUpper = PI - t * startHalfAngle;

        const float angleLower = PI + t * startHalfAngle;

        Emit(outputs, color, p0 + r0 * (cos(angleUpper) * u + sin(angleUpper) * n));

        Emit(outputs, color, p0 + r0 * (cos(angleLower) * u + sin(angleLower) * n));
    }

    //起点端两个切点
    Emit(outputs, color, p0 + r0 * nPlus);

    Emit(outputs, color, p0 + r0 * nMinus);

    //终点端两个切点
    Emit(outputs, color, p1 + r1 * nPlus);

    Emit(outputs, color, p1 + r1 * nMinus);

    for (uint i = 1; i < CAP_SEGMENTS; ++i)
    {
        const float t = float(i) / float(CAP_SEGMENTS);

        const float angleUpper = (PI * 0.5f + beta) - t * endHalfAngle;

        const float angleLower = (PI * 1.5f - beta) + t * endHalfAngle;

        Emit(outputs, color, p1 + r1 * (cos(angleUpper) * u + sin(angleUpper) * n));

        Emit(outputs, color, p1 + r1 * (cos(angleLower) * u + sin(angleLower) * n));
    }

    //终点端的前缘极值点
    Emit(outputs, color, p1 + r1 * u);
}