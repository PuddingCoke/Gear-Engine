# =============================================================================
# FFTOcean —— 示例项目（对应 FFTOcean.vcxproj）
#
# Predefine.hlsli 与各着色器同目录，由 dxc 自动解析，也会被依赖收集覆盖。
# =============================================================================
gear_add_demo(FFTOcean
    SHADERS
        "Conjugate.cs.hlsl"
        "DisplacementSpectrum.cs.hlsl"
        "GridDebug.vs.hlsl"
        "GridDebug.ps.hlsl"
        "IFFT.cs.hlsl"
        "Ocean.hs.hlsl"
        "Ocean.ds.hlsl"
        "Ocean.vs.hlsl"
        "Ocean.ps.hlsl"
        "Permutation.cs.hlsl"
        "Spectrum.cs.hlsl"
        "TextureCube.ps.hlsl"
        "WaveMerge.cs.hlsl"
)
