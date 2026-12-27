#pragma once

#ifndef _GEAR_CORE_GEAR2D_PRIMITIVEBATCH_RENDERSTATEOVERRIDES_H_
#define _GEAR_CORE_GEAR2D_PRIMITIVEBATCH_RENDERSTATEOVERRIDES_H_

#include <directx/d3dx12.h>

#include <optional>

namespace Gear::Core::Gear2D
{
	//每次flush时动态覆盖管线状态的默认三态，未设置的部分保持管线状态中的定义
	struct RenderStateOverrides
	{
		std::optional<D3D12_BLEND_DESC> blendState;

		std::optional<D3D12_RASTERIZER_DESC> rasterizerState;

		std::optional<D3D12_DEPTH_STENCIL_DESC> depthStencilState;
	};
}

#endif // !_GEAR_CORE_GEAR2D_PRIMITIVEBATCH_RENDERSTATEOVERRIDES_H_
