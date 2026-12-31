# =============================================================================
# PBRRendering —— 示例项目（对应 PBRRendering.vcxproj）
# =============================================================================
gear_add_demo(PBRRendering
    SHADERS
        "PBR.vs.hlsl"
        "PBR.ps.hlsl"
        "Irradiance.ps.hlsl"
        "Prefilter.vs.hlsl"
        "Prefilter.ps.hlsl"
        "Skybox.ps.hlsl"
)
