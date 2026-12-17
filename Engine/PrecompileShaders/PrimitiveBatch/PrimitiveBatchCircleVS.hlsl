struct VertexInput
{
    float2 circlePos : POSITION0;
    float circleRadius : POSITION1;
    float circleWidth : POSITION2;
    float4 circleColor : COLOR;
};

struct VertexOutput
{
    float4 position : SV_Position;
    float radius : TEXCOORD0;
    float width : TEXCOORD1;
    float4 color : COLOR;
};

VertexOutput main(VertexInput input)
{
    VertexOutput output;

    output.position = float4(input.circlePos, 0.0, 1.0);

    output.radius = input.circleRadius;

    output.width = input.circleWidth;

    output.color = input.circleColor;

    return output;
}