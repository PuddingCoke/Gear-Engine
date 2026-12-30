#pragma once

#ifndef _GEAR_RESOURCE_PIPELINERESOURCEDESC_H_
#define _GEAR_RESOURCE_PIPELINERESOURCEDESC_H_

#include <directx/d3dx12.h>

#include <vector>

#include <cstdint>

namespace Gear::Resource
{
    class ResourceBase;
}

namespace Gear::Core::D3D12Resource
{
	class Buffer;

	class Texture;

	class UploadHeap;
}

namespace Gear::Resource
{
	struct BufferUpdateResources
	{
		Core::D3D12Resource::Buffer* buffer;

		Core::D3D12Resource::UploadHeap* uploadHeap;
	};

	struct BufferUpdateDesc
	{
		BufferUpdateResources resources;

		uint64_t dstOffset;

		uint64_t srcOffset;

		uint64_t numBytes;
	};

	struct TextureUpdateResources
	{
		Core::D3D12Resource::Texture* texture;

		Core::D3D12Resource::UploadHeap* uploadHeap;
	};

	struct TextureUpdateDesc
	{
		TextureUpdateResources resources;

		uint32_t firstSubresource;

		std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> layouts;
	};

	struct ShaderResourceDesc
	{
		struct TransitionDesc
		{
			enum ResourceType
			{
				BUFFER,
				TEXTURE
			} type;

			enum TargetStates
			{
				SRV,
				UAV,
				CBV
			} state;

			struct TextureTransitionDesc
			{
				Core::D3D12Resource::Texture* texture;
				uint32_t mipSlice;
			};

			struct BufferTransitionDesc
			{
				Core::D3D12Resource::Buffer* buffer;
				Core::D3D12Resource::Buffer* counterBuffer;
			};

			union
			{
				TextureTransitionDesc textureDesc;
				BufferTransitionDesc bufferDesc;
			};

		} transitionDesc;

		uint32_t resourceIndex;
	};

	struct RenderTargetDesc
	{
		struct TransitionDesc
		{
			Core::D3D12Resource::Texture* texture;

			uint32_t mipSlice;

		} transitionDesc;
		D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle;
		DXGI_FORMAT rtvFormat;
	};

	struct DepthStencilDesc
	{
		struct TransitionDesc
		{
			Core::D3D12Resource::Texture* texture;

			uint32_t mipSlice;
		} transitionDesc;
		D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle;
		DXGI_FORMAT dsvFormat;
	};

	struct ResolveSubresourceDesc
	{
		struct TransitionDesc
		{
			Core::D3D12Resource::Texture* texture;

			uint32_t mipSlice;
		} transitionDesc;
		DXGI_FORMAT resolveFormat;
	};

	struct VertexBufferDesc
	{
		struct TransitionDesc
		{
			Core::D3D12Resource::Buffer* buffer;
		} transitionDesc;
		D3D12_VERTEX_BUFFER_VIEW vbv;
	};

	struct IndexBufferDesc
	{
		struct TransitionDesc
		{
			Core::D3D12Resource::Buffer* buffer;
		} transitionDesc;
		D3D12_INDEX_BUFFER_VIEW ibv;
	};

	struct UnorderedAccessDesc
	{
		struct TransitionDesc
		{
			enum ResourceType
			{
				BUFFER,
				TEXTURE
			} type;

			struct TextureTransitionDesc
			{
				Core::D3D12Resource::Texture* texture;
				uint32_t mipSlice;
			};

			struct BufferTransitionDesc
			{
				Core::D3D12Resource::Buffer* buffer;
			};

			union
			{
				TextureTransitionDesc textureDesc;
				BufferTransitionDesc bufferDesc;
			};
		} transitionDesc;

		D3D12_GPU_DESCRIPTOR_HANDLE viewGPUHandle;

		D3D12_CPU_DESCRIPTOR_HANDLE viewCPUHandle;

		ID3D12Resource* resource;
	};

	struct ConstantBufferDesc
	{
		struct TransitionDesc
		{
			// buffer 有时候会是 nullptr
			// 去重得通过 ResourceBase* 来判断
			const ResourceBase* resource;

			Core::D3D12Resource::Buffer* buffer;
		} transitionDesc;

		D3D12_GPU_VIRTUAL_ADDRESS gpuAddress;
	};

	class IBufferUpdater
	{
	public:

		virtual ~IBufferUpdater() = default;

		virtual bool getNeedUpdate() const = 0;

		virtual bool getInCheckedList() const = 0;

		virtual void setInCheckedList(const bool value) = 0;

		virtual BufferUpdateDesc consumeUpdate() = 0;
	};

	struct IndexTableDesc
	{
		struct TransitionDesc
		{
			ConstantBufferDesc::TransitionDesc cbufferTransitionDesc;

			const ShaderResourceDesc::TransitionDesc* resourceTransitionDescs;

			const size_t* numResourceTransitionDescs;

			const uint64_t* uavDescMask;

		} transitionDesc;

		D3D12_GPU_VIRTUAL_ADDRESS gpuAddress;

		//仅被 GraphicsContext 使用
		IBufferUpdater* updater;
	};
}

#endif // !_GEAR_RESOURCE_PIPELINERESOURCEDESC_H_
