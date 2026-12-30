#pragma once

#ifndef _GEAR_CORE_D3D12CORE_GRAPHICSSTATE_H_
#define _GEAR_CORE_D3D12CORE_GRAPHICSSTATE_H_

#include "PipelineState.h"

#include <unordered_map>

namespace Gear::Core::D3D12Core
{
	CREATESAFETYPE(GraphicsState);

	class GraphicsState : public PipelineState
	{
	public:

		GraphicsState(const GraphicsState&) = delete;

		void operator=(const GraphicsState&) = delete;

		GraphicsState(std::vector<D3D12_INPUT_ELEMENT_DESC> inputElements,
		              std::vector<std::string> semanticNames,
		              const D3D12_GRAPHICS_PIPELINE_STATE_DESC& graphicsDesc,
		              const RootSignature* const rootSignature,
		              const PipelineStateData pipelineStateData);

		void updatePipelineState(const DXGI_FORMAT* const rtvFormats,
		                         const uint32_t numRenderTargets,
		                         const DXGI_FORMAT dsvFormat,
		                         const D3D12_PRIMITIVE_TOPOLOGY_TYPE topologyType,
		                         const uint32_t blendStateId,
		                         const uint32_t rasterizerStateId,
		                         const uint32_t depthStencilStateId,
		                         const uint32_t sampleCount,
		                         const uint32_t sampleQuality);

		static void validateUIDBitCapacity();

	private:

		struct PipelineStateKey
		{
			uint64_t baseUID;

			uint32_t blendStateId;

			uint32_t rasterizerStateId;

			uint32_t depthStencilStateId;

			bool operator==(const PipelineStateKey& other) const noexcept = default;
		};

		struct PipelineStateKeyHash
		{
			std::size_t operator()(const PipelineStateKey& key) const noexcept;
		};

		std::vector<D3D12_INPUT_ELEMENT_DESC> inputElements;

		std::vector<std::string> semanticNames;

		//暂存描述结构体，用于在运行时创建图形管线状态
		D3D12_GRAPHICS_PIPELINE_STATE_DESC graphicsDesc;

		uint64_t getUID() const;

		PipelineStateKey currentKey;

		bool currentKeyValid;

		std::unordered_map<PipelineStateKey, ComPtr<ID3D12PipelineState>, PipelineStateKeyHash> pipelineStates;
	};
}

#endif // !_GEAR_CORE_D3D12CORE_GRAPHICSSTATE_H_
