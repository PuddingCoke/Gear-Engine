#pragma once

#ifndef _GEAR_CORE_D3D12CORE_GRAPHICSCOMMANDLIST_H_
#define _GEAR_CORE_D3D12CORE_GRAPHICSCOMMANDLIST_H_

#include "CommandList.h"

#include <Gear/Core/D3D12Resource/UploadHeap.h>

#include <cstddef>

namespace Gear::Core::D3D12Core
{
	CREATESAFETYPE(GraphicsCommandList);

	class GraphicsCommandList : public CommandList
	{
	public:

		GraphicsCommandList(const D3D12_COMMAND_LIST_TYPE commandListType = D3D12_COMMAND_LIST_TYPE_DIRECT);

		~GraphicsCommandList() = default;

		void resourceBarrier(const uint32_t numBarriers,
		                     const D3D12_RESOURCE_BARRIER* const pBarriers) const override;

		void open() override;

		void close() override;

		ID3D12GraphicsCommandList6* get() const;

		void setDescriptorHeap(ID3D12DescriptorHeap* const resourceHeap,
		                       ID3D12DescriptorHeap* const samplerHeap);

		// 在命令流当前位置插入 PIX 命名区间开始或单点标记（endEvent结束最近一次beginEvent）
		// 调用要求：命令列表必须处于 open 状态；Begin/End 必须在同一命令列表内严格配对（可嵌套）
		// color：PIX_COLOR(r, g, b) 生成的颜色值；传 0 时根据 name 哈希自动生成
		// name只接受字符串字面量：通过字符数组引用模板在编译期约束，不接受const char*、std::string::c_str()等动态字符串
		// PROFILE 下同一帧内同名事件仅第一次记录GPU耗时，后续重复事件会被跳过并输出警告
		template<size_t N>
		void beginEvent(const char (&name)[N], const uint32_t color = 0u) const
		{
			beginEventInternal(name, color);
		}

		void endEvent() const;

		// 与beginEvent相同，name只接受字符串字面量
		template<size_t N>
		void setMarker(const char (&name)[N], const uint32_t color = 0u) const
		{
			setMarkerInternal(name, color);
		}

		// 在命令流当前位置插入一个时间戳查询（D3D12_QUERY_TYPE_TIMESTAMP）
		// 调用要求：命令列表必须处于 open 状态；queryIndex 必须在该查询堆范围内
		void writeTimestamp(ID3D12QueryHeap* const queryHeap, const uint32_t queryIndex) const;

		// 将 [startIndex, startIndex + count) 的查询结果解析到目标缓冲
		// 调用要求：命令列表必须处于 open 状态；目标缓冲应处于 COPY_DEST 状态；dstOffset 必须 8 字节对齐
		void resolveQueryData(ID3D12QueryHeap* const queryHeap,
		                      const D3D12_QUERY_TYPE queryType,
		                      const uint32_t startIndex,
		                      const uint32_t count,
		                      ID3D12Resource* const dstResource,
		                      const uint64_t dstOffset) const;

		void setPipelineState(ID3D12PipelineState* const pipelineState) const;

		void setGraphicsRootSignature(ID3D12RootSignature* const rootSignature) const;

		void setComputeRootSignature(ID3D12RootSignature* const rootSignature) const;

		void setGraphicsRootConstantBuffer(const uint32_t rootParameterIndex,
		                                   const D3D12_GPU_VIRTUAL_ADDRESS bufferLocation) const;

		void setComputeRootConstantBuffer(const uint32_t rootParameterIndex,
		                                  const D3D12_GPU_VIRTUAL_ADDRESS bufferLocation) const;

		void setGraphicsRootConstants(const uint32_t rootParameterIndex,
		                              const uint32_t num32BitValuesToSet,
		                              const void* const pSrcData,
		                              const uint32_t destOffsetIn32BitValues) const;

		void setComputeRootConstants(const uint32_t rootParameterIndex,
		                             const uint32_t num32BitValuesToSet,
		                             const void* const pSrcData,
		                             const uint32_t destOffsetIn32BitValues) const;

		void drawInstanced(const uint32_t vertexCountPerInstance,
		                   const uint32_t instanceCount,
		                   const uint32_t startVertexLocation,
		                   const uint32_t startInstanceLocation) const;

		void drawIndexedInstanced(const uint32_t indexCountPerInstance,
		                          const uint32_t instanceCount,
		                          const uint32_t startIndexLocation,
		                          const int32_t baseVertexLocation,
		                          const uint32_t startInstanceLocation) const;

		void dispatch(const uint32_t threadGroupCountX,
		              const uint32_t threadGroupCountY,
		              const uint32_t threadGroupCountZ) const;

		void setRenderTargets(const uint32_t numRenderTargetDescriptors,
		                      const D3D12_CPU_DESCRIPTOR_HANDLE* const pRenderTargetDescriptors,
		                      bool singleHandleToDescriptorRange,
		                      const D3D12_CPU_DESCRIPTOR_HANDLE* const pDepthStencilDescriptor) const;

		void setDefRenderTarget() const;

		void clearDefRenderTarget(const float clearValue[4]) const;

		void clearRenderTarget(const D3D12_CPU_DESCRIPTOR_HANDLE renderTargetView,
		                       const float colorRGBA[4],
		                       const uint32_t numRects,
		                       const D3D12_RECT* pRects) const;

		void clearDepthStencil(const D3D12_CPU_DESCRIPTOR_HANDLE depthStencilView,
		                       const D3D12_CLEAR_FLAGS clearFlags,
		                       const float depth,
		                       const uint8_t stencil,
		                       const uint32_t numRects,
		                       const D3D12_RECT* const pRects) const;

		void setVertexBuffers(const uint32_t startSlot,
		                      const uint32_t numViews,
		                      const D3D12_VERTEX_BUFFER_VIEW* const pViews) const;

		void setIndexBuffer(const D3D12_INDEX_BUFFER_VIEW* const pView) const;

		void setPrimitiveTopology(const D3D12_PRIMITIVE_TOPOLOGY primitiveTopology) const;

		void setViewports(const uint32_t numViewports, const D3D12_VIEWPORT* const pViewports) const;

		void setScissorRects(const uint32_t numRects, const D3D12_RECT* const pRects) const;

		void clearUnorderedAccessFloat(const D3D12_GPU_DESCRIPTOR_HANDLE viewGPUHandleInCurrentHeap,
		                               const D3D12_CPU_DESCRIPTOR_HANDLE viewCPUHandle,
		                               ID3D12Resource* const pResource,
		                               const float values[4],
		                               const uint32_t numRects,
		                               const D3D12_RECT* const pRects) const;

		void clearUnorderedAccessUint(const D3D12_GPU_DESCRIPTOR_HANDLE viewGPUHandleInCurrentHeap,
		                              const D3D12_CPU_DESCRIPTOR_HANDLE viewCPUHandle,
		                              ID3D12Resource* const pResource,
		                              const uint32_t values[4],
		                              const uint32_t numRects,
		                              const D3D12_RECT* const pRects) const;

		//注意：dstBuffer应处于COPY_DEST状态
		void copyBufferRegion(D3D12Resource::Buffer* const dstBuffer,
		                      const uint64_t dstOffset,
		                      D3D12Resource::UploadHeap* srcBuffer,
		                      const uint64_t srcOffset,
		                      const uint64_t numBytes);

		//注意：dstBuffer应处于COPY_DEST状态，srcBuffer应处于COPY_SOURCE状态
		void copyBufferRegion(D3D12Resource::Buffer* const dstBuffer,
		                      const uint64_t dstOffset,
		                      D3D12Resource::Buffer* srcBuffer,
		                      const uint64_t srcOffset,
		                      const uint64_t numBytes);

		//注意：dstBuffer应处于COPY_DEST状态
		void copyResource(D3D12Resource::Buffer* const dstBuffer, D3D12Resource::UploadHeap* const srcBuffer);

		//注意：dstBuffer应处于COPY_DEST状态，srcBuffer应处于COPY_SOURCE状态
		void copyResource(D3D12Resource::Buffer* const dstBuffer, D3D12Resource::Buffer* const srcBuffer);

		//注意：dstTexture应处于COPY_DEST状态，srcTexture应处于COPY_SOURCE状态
		void copyTextureRegion(D3D12Resource::Texture* const dstTexture,
		                       const uint32_t dstSubresource,
		                       D3D12Resource::Texture* const srcTexture,
		                       const uint32_t srcSubresource);

		//注意：dstTexture应处于RESOLVE_DEST状态，srcTexture应处于RESOLVE_SOURCE状态
		void resolveSubresource(D3D12Resource::Texture* const dstTexture,
		                        const uint32_t dstSubresource,
		                        D3D12Resource::Texture* const srcTexture,
		                        const uint32_t srcSubresource,
		                        const DXGI_FORMAT format) const;

		//注意：pDst使用的资源应处于COPY_DEST状态，pSrc使用的资源应处于COPY_SOURCE状态
		void copyTextureRegion(const D3D12_TEXTURE_COPY_LOCATION* pDst,
		                       const uint32_t dstX,
		                       const uint32_t dstY,
		                       const uint32_t dstZ,
		                       const D3D12_TEXTURE_COPY_LOCATION* pSrc,
		                       const D3D12_BOX* pSrcBox);

	private:

		void beginEventInternal(const char* const name, const uint32_t color) const;

		void setMarkerInternal(const char* const name, const uint32_t color) const;

		//{ resource, sampler }
		ID3D12DescriptorHeap* currentDescriptorHeaps[2];

		ComPtr<ID3D12GraphicsCommandList6> commandList;
	};
}

#endif // !_GEAR_CORE_D3D12CORE_GRAPHICSCOMMANDLIST_H_
