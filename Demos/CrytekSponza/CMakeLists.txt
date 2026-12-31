# =============================================================================
# CrytekSponza —— 示例项目（对应 CrytekSponza.vcxproj）
#
# Utility.hlsli 与着色器同目录，由 dxc 自动解析，也会被依赖收集覆盖。
# =============================================================================
gear_add_demo(CrytekSponza
    SHADERS
        "CubeRender.vs.hlsl"
        "CubeRender.ps.hlsl"
        "CubeRenderBounce.ps.hlsl"
        "DeferredVShader.vs.hlsl"
        "DeferredPShader.ps.hlsl"
        "DeferredFinal.ps.hlsl"
        "IrradianceOctahedralEncode.cs.hlsl"
        "DepthOctahedralEncode.cs.hlsl"
        "Shadow.vs.hlsl"
        "SkybosPShader.ps.hlsl"
        "SSRCombine.ps.hlsl"
)
