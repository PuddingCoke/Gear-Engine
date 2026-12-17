#pragma once

#ifndef _GEAR_CORE_D3D12CORE_RENDERSTATEPOOL_H_
#define _GEAR_CORE_D3D12CORE_RENDERSTATEPOOL_H_

#include <directx/d3dx12.h>

#include <cstdint>

#include <unordered_map>

#include <vector>

namespace Gear::Core::D3D12Core
{
	constexpr uint32_t INVALID_STATE_ID = UINT32_MAX;

	class RenderStatePools
	{
	public:

		uint32_t internBlendState(const D3D12_BLEND_DESC& desc);

		const D3D12_BLEND_DESC& getBlendState(const uint32_t id) const;

		uint32_t internRasterizerState(const D3D12_RASTERIZER_DESC& desc);

		const D3D12_RASTERIZER_DESC& getRasterizerState(const uint32_t id) const;

		uint32_t internDepthStencilState(const D3D12_DEPTH_STENCIL_DESC& desc);

		const D3D12_DEPTH_STENCIL_DESC& getDepthStencilState(const uint32_t id) const;

	private:

		std::vector<D3D12_BLEND_DESC> blendStates;

		std::unordered_map<uint64_t, std::vector<uint32_t>> blendBuckets;

		std::vector<D3D12_RASTERIZER_DESC> rasterizerStates;

		std::unordered_map<uint64_t, std::vector<uint32_t>> rasterizerBuckets;

		std::vector<D3D12_DEPTH_STENCIL_DESC> depthStencilStates;

		std::unordered_map<uint64_t, std::vector<uint32_t>> depthStencilBuckets;
	};

	//每个渲染线程独享的状态池
	RenderStatePools& getRenderStatePools();
}

#endif // !_GEAR_CORE_D3D12CORE_RENDERSTATEPOOL_H_
