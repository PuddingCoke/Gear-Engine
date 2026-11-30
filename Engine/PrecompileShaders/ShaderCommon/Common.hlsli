#define ENGINE_GLOBAL_CBUFFER b0
#define PER_INVOKE_CONSTANTS b1
#define PER_INVOKE_CBUFFER b2

struct PerframeResource
{
    float deltaTime;
    float timeElapsed;
    uint uintSeed;
    float floatSeed;
    matrix proj;
    matrix view;
    matrix prevViewProj;
    matrix viewProj;
    matrix normalMatrix;
    float4 cameraPos;
    float4 cameraRight;
    float4 cameraUp;
    float4 cameraForward;
    float fovAngleY;
    float zNear;
    float zFar;
    float aspectRatio;
    float2 screenSize;
    float2 screenTexelSize;
};

ConstantBuffer<PerframeResource> perframeResource : register(ENGINE_GLOBAL_CBUFFER);

SamplerState pointClampSampler : register(s0);
SamplerState pointWrapSampler : register(s1);
SamplerState linearClampSampler : register(s2);
SamplerState linearWrapSampler : register(s3);
SamplerState anisotrophicClampSampler : register(s4);
SamplerState anisotrophicWrapSampler : register(s5);
SamplerComparisonState shadowSampler : register(s6);
