# =============================================================================
# FluidSimulation —— 示例项目（对应 FluidSimulation.vcxproj）
#
# Utility.hlsli 与着色器同目录，由 dxc 自动解析，也会被依赖收集覆盖。
# =============================================================================
gear_add_demo(FluidSimulation
    SHADERS
        "ColorAdvection.cs.hlsl"
        "Divergence.cs.hlsl"
        "EdgeHighlight.cs.hlsl"
        "GradientSubtract.cs.hlsl"
        "PhongShade.cs.hlsl"
        "PressureBoundary.cs.hlsl"
        "Pressure.cs.hlsl"
        "PressureReset.cs.hlsl"
        "SplatColor.cs.hlsl"
        "SplatVelocity.cs.hlsl"
        "VelocityAdvection.cs.hlsl"
        "VelocityBoundary.cs.hlsl"
        "VorticityConfinement.cs.hlsl"
        "Vorticity.cs.hlsl"
)
