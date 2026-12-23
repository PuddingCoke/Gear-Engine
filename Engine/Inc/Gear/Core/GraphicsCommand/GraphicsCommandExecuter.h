#ifndef _GEAR_CORE_GRAPHICSCOMMANDEXECUTER_H_
#define _GEAR_CORE_GRAPHICSCOMMANDEXECUTER_H_

#include <Gear/Core/D3D12Core/GraphicsCommandList.h>

#include <Gear/Core/D3D12Core/RootSignature.h>

#include <Gear/Core/D3D12Core/GraphicsState.h>

#include <Gear/Core/D3D12Core/ComputeState.h>

#include <Gear/Resource/PipelineResourceDesc.h>

#include <Gear/Utils/StaticVector.h>

#include <Gear/Utils/Math.h>

#include <Gear/Core/FMT.h>

#include <type_traits>

namespace Gear::Core
{
	CREATESAFETYPE(GraphicsCommandExecuter);

	class GraphicsCommandExecuter
	{
	public:

		GraphicsCommandExecuter(const GraphicsCommandExecuter&) = delete;

		void operator=(const GraphicsCommandExecuter&) = delete;

		GraphicsCommandExecuter();

		//将上传堆中的数据拷贝到缓冲
		void updateResource(const Resource::BufferUpdateDesc& updateDesc) const;

		//将上传堆中的数据拷贝到纹理
		void updateResource(const Resource::TextureUpdateDesc& updateDesc) const;

		void setPipelineState(D3D12Core::GraphicsState& graphicsPipelineState);

		void setPipelineState(D3D12Core::ComputeState& computePipelineState);

		void setBlendState(const uint32_t blendStateId);

		void setRasterizerState(const uint32_t rasterizerStateId);

		void setDepthStencilState(const uint32_t depthStencilStateId);

		//以下的方法用于设置渲染目标

		void setRenderTargets(const uint64_t renderTargetDescsPtrOffset,
		                      const uint64_t renderTargetHandlesPtrOffset,
		                      const uint64_t renderTargetFormatsPtrOffset,
		                      const uint32_t numRenderTargets,
		                      const Resource::DepthStencilDesc& depthStencil);

		void setDefRenderTarget(const uint64_t renderTargetFormatsPtrOffset);

		//清理后备缓冲
		void clearDefRenderTarget(const float clearValue[4]) const;

		//推迟到draw call清理渲染目标视图
		void clearRenderTarget(const Resource::RenderTargetDesc& desc, const float clearValue[4]);

		//立刻清理渲染目标视图
		void clearRenderTargetInstant(const Resource::RenderTargetDesc& desc, const float clearValue[4]);

		//清理下一个draw call即将绑定或已经绑定的深度模板视图
		void clearDepthStencil(const D3D12_CLEAR_FLAGS flags, const float depth, const uint8_t stencil);

		//立刻清理深度模板视图
		void clearDepthStencilInstant(const Resource::DepthStencilDesc& desc,
		                              const D3D12_CLEAR_FLAGS flags,
		                              const float depth,
		                              const uint8_t stencil);

		//设置顶点缓冲
		void setVertexBuffers(const uint64_t vertexBufferDescsPtrOffset,
		                      const uint64_t vertexBufferViewsPtrOffset,
		                      const uint32_t numVertexBuffers,
		                      const uint32_t startSlot);

		//设置索引缓冲
		void setIndexBuffer(const Resource::IndexBufferDesc& indexBuffer);

		//设置图元拓扑
		void setPrimitiveTopology(const D3D12_PRIMITIVE_TOPOLOGY topology);

		//设置视口
		void setViewport(const float width, const float height);

		//设置剪刀矩形
		void setScissorRect(const int32_t left, const int32_t top, const int32_t right, const int32_t bottom);

		//以下的方法用于设置每个着色器独享的根常量

		template<D3D12Core::ShaderType ShaderType>
		void setShaderConstants(const uint64_t dataPtrOffset,
		                        const uint32_t numConstantValues,
		                        const uint32_t constantWriteOffset,
		                        const uint32_t resetFlags);

		template<D3D12Core::ShaderType ShaderType>
		void setShaderResources(const uint64_t descPtrOffset,
		                        const uint32_t descCount,
		                        const uint32_t descWriteOffset);

		template<D3D12Core::ShaderType ShaderType>
		void setConstantBuffer(const Resource::ConstantBufferDesc::TransitionDesc& constantBuffer,
		                       const D3D12_GPU_VIRTUAL_ADDRESS gpuAddress);

		template<D3D12Core::ShaderType ShaderType>
		void setConstantBuffer(const Resource::IndexTableDesc::TransitionDesc& indexTable,
		                       const D3D12_GPU_VIRTUAL_ADDRESS gpuAddress);

		void draw(const uint32_t vertexCountPerInstance,
		          const uint32_t instanceCount,
		          const uint32_t startVertexLocation,
		          const uint32_t startInstanceLocation);

		void drawIndexed(const uint32_t indexCountPerInstance,
		                 const uint32_t instanceCount,
		                 const uint32_t startIndexLocation,
		                 const int32_t baseVertexLocation,
		                 const uint32_t startInstanceLocation);

		void dispatchGrp(const uint32_t threadGroupCountX,
		                 const uint32_t threadGroupCountY,
		                 const uint32_t threadGroupCountZ);

		void dispatchDim(const uint32_t dispatchThreadCountX,
		                 const uint32_t dispatchThreadCountY,
		                 const uint32_t dispatchThreadCountZ);

		//清理UAV
		void clearUnorderedAccess(const Resource::UnorderedAccessDesc& desc, const float values[4]);

		//清理UAV
		void clearUnorderedAccess(const Resource::UnorderedAccessDesc& desc, const uint32_t values[4]);

		void begin();

		void end();

		//用于第三方API直接操作命令列表后的状态重置
		//用户调用后应认为当前绑定的资源全部失效，因此之前仍留在 D3D12 上的窗口绑定会在下次 draw 前被解绑
		void resetThirdPartyStates();

		D3D12Core::GraphicsCommandList* getCommandList() const;

		uint64_t getRenderTargetHandlesWriteLocation() const;

		uint64_t getRenderTargetFormatsWriteLocation() const;

		uint64_t getVertexBufferViewsWriteLocation() const;

		uint64_t getShaderConstantsWriteLocation(const D3D12Core::ShaderType shaderType) const;

		uint64_t getShaderResourceDescsWriteLocation(const D3D12Core::ShaderType shaderType) const;

		uint64_t getRenderTargetDescsWriteLocation() const;

		uint64_t getVertexBufferDescsWriteLocation() const;

		void pushRenderTargetHandle(const D3D12_CPU_DESCRIPTOR_HANDLE handle);

		void pushRenderTargetFormat(const DXGI_FORMAT format);

		void pushVertexBufferView(const D3D12_VERTEX_BUFFER_VIEW& view);

		void pushShaderConstants(const D3D12Core::ShaderType shaderType,
		                         const uint32_t* const srcBegin,
		                         const uint32_t count);

		void pushShaderResourceDescs(const D3D12Core::ShaderType shaderType,
		                             const Resource::ShaderResourceDesc::TransitionDesc* const srcBegin,
		                             const uint32_t count);

		void pushRenderTargetDesc(const Resource::RenderTargetDesc& desc);

		void pushVertexBufferDesc(const Resource::VertexBufferDesc& desc);

	private:

		struct RootConstantBufferDesc
		{
			uint32_t rootParameterIndex;

			D3D12_GPU_VIRTUAL_ADDRESS gpuAddress;
		};

		//记录每个根参数最近一次设置的值，用于避免重复调用图形API
		//因为根签名的最大推荐双字为 64 DWORD，所以根参数索引范围是[0, 63]
		struct RootParameterCache
		{
			D3D12_GPU_VIRTUAL_ADDRESS values[64] = {};

			uint64_t validMask = 0ull;
		};

		struct RenderTargetClearDesc
		{
			D3D12_CPU_DESCRIPTOR_HANDLE handle;

			float clearValue[4];
		};

		class DepthStencilClearDesc
		{
		public:

			DepthStencilClearDesc() = default;

			~DepthStencilClearDesc() = default;

			void setHandle(const D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle) noexcept;

			void setClearData(const D3D12_CLEAR_FLAGS clearFlags,
			                  const float clearDepth,
			                  const uint8_t clearStencil) noexcept;

			void reset() noexcept;

			D3D12_CPU_DESCRIPTOR_HANDLE getHandle() const noexcept;

			D3D12_CLEAR_FLAGS getFlags() const noexcept;

			float getDepth() const noexcept;

			uint8_t getStencil() const noexcept;

		private:

			D3D12_CPU_DESCRIPTOR_HANDLE handle = {};

			uint32_t flags = 0;

			float depth = 0.f;

			uint8_t stencil = 0;
		};

		void resetPipelineState();

		void resetTrackedGraphicsStates();

		void resetTrackedComputeStates();

		//仅用于每帧开始和 resetThirdPartyStates 内部的追踪状态重置
		void resetTrackedStates();

		void setPipelineState(ID3D12PipelineState* const pipelineState);

		template<bool IsGraphicsRootSignature>
		void setRootConstantBuffer(const uint32_t rootParameterIndex,
		                           const D3D12_GPU_VIRTUAL_ADDRESS gpuAddress);

		template<bool IsGraphicsRootSignature>
		void resetRootParameterCache();

		template<bool IsGraphicsRootSignature>
		void pushRootConstantBufferDesc(const uint32_t rootParameterIndex,
		                                const D3D12_GPU_VIRTUAL_ADDRESS gpuAddress);

		template<bool IsGraphicsRootSignature>
		void flushRootConstantBufferDescs();

		//清空所有着色器阶段登记的根资源
		void resetRootResources();

		//解绑 IA 与 OM 窗口状态的登记，不调用 D3D12 的解绑 API
		//flushStates 为真时排空登记容器，否则保留登记供切回图形管线时恢复
		void resetWindowStates(const bool flushStates);

		//按窗口状态登记容器重新登记 IBV、VBV、RTV、DSV，仅更新登记不调用 D3D12 API
		void restoreWindowStates();

		//着色器资源的绑定目标：根常量槽位 或 索引表
		enum class ShaderBindingSource
		{
			RootConstantSlot,
			IndexTable
		};

		//解绑单个着色器绑定信息，返回是否需要加入待检查列表
		template<ShaderBindingSource Source>
		bool unbindBindingInfo(const D3D12Core::ShaderType shaderType,
		                       const uint32_t slot,
		                       D3D12Resource::ShaderBindingInfo& bindingInfo);

		//解绑资源描述涉及的所有资源，调用者要检查是否未登记
		template<ShaderBindingSource Source>
		void unbindResourceBindingInfo(const D3D12Core::ShaderType shaderType,
		                               const uint32_t slot,
		                               const Resource::ShaderResourceDesc::TransitionDesc& desc);

		//重置单个 buffer 的绑定信息，含同伴关系解除
		void resetBufferBindingInfo(D3D12Resource::Buffer* const buffer);

		//重置 texture 的绑定信息，mipSlice 为 D3D12_TRANSITION_ALL_MIPLEVELS 时重置所有层级
		void resetTextureBindingInfo(D3D12Resource::Texture* const texture, const uint32_t mipSlice);

		//重置单个资源描述涉及的所有资源的绑定信息
		void resetResourceBindingInfo(const Resource::ShaderResourceDesc::TransitionDesc& desc);

		void flushRenderTargetClearDescs();

		void resetDepthStencilClearDesc();

		//返回是否真的切换了根签名
		bool setGraphicsRootSignature(const D3D12Core::RootSignature* const rootSignature);

		//返回是否真的切换了根签名
		bool setComputeRootSignature(const D3D12Core::RootSignature* const rootSignature);

		const D3D12Core::RootSignature* getGraphicsRootSignature() const;

		const D3D12Core::RootSignature* getComputeRootSignature() const;

		void setResourceState(const Resource::RenderTargetDesc::TransitionDesc& desc);

		void setResourceState(const Resource::DepthStencilDesc::TransitionDesc& desc);

		void setResourceState(const Resource::UnorderedAccessDesc::TransitionDesc& desc);

		void prepareDrawCallResources();

		void prepareDispatchCallResources();

		void resetGraphicsRootSignature();

		void resetPrimitiveTopology();

		void resetComputeRootSignature();

		void constantsWriteCheck(const D3D12Core::ShaderType shaderType,
		                         const uint32_t numWrite,
		                         const uint32_t offset) const;

		//绑定一个由描述符索引访问的资源
		template<ShaderBindingSource Source>
		void bindIndexedResource(const D3D12Core::ShaderType shaderType,
		                         const uint32_t slot,
		                         const Resource::ShaderResourceDesc::TransitionDesc& desc);

		//窗口状态的绑定登记
		void bindWindowState(const Resource::IndexBufferDesc::TransitionDesc& desc);

		void bindWindowState(const Resource::VertexBufferDesc::TransitionDesc& desc, const uint32_t slot);

		void bindWindowState(const Resource::RenderTargetDesc::TransitionDesc& desc, const uint32_t slot);

		void bindWindowState(const Resource::DepthStencilDesc::TransitionDesc& desc);

		void bindRootConstantSlot(const D3D12Core::ShaderType shaderType,
		                          const uint32_t slot,
		                          const Resource::ShaderResourceDesc::TransitionDesc& desc);

		void unbindFromRootConstantSlot(const D3D12Core::ShaderType shaderType, const uint32_t slot);

		void bindRootConstantBuffer(const D3D12Core::ShaderType shaderType,
		                            const Resource::ConstantBufferDesc::TransitionDesc& desc);

		void bindRootConstantBuffer(const D3D12Core::ShaderType shaderType,
		                            const Resource::IndexTableDesc::TransitionDesc& desc);

		void unbindRootConstantBuffer(const D3D12Core::ShaderType shaderType);

		//解除 texture 的全 mip 绑定，用于将某个 mip 改作 SRV 以外的用途
		void unbindAllMipBindingInfo(D3D12Resource::Texture* const texture);

		//解除 buffer 的同伴关系，并将同伴从 UAV 用途上解绑
		void unbindPeerBuffer(D3D12Resource::Buffer* const buffer);

		//把需要恢复状态的绑定信息放入对应的 dirty 列表
		template<typename T>
		void pushToDirtyList(const T& t);

		void unbindResourceFromCurrentUsage(D3D12Resource::ShaderBindingInfo* const bindingInfo);

		void insertUAVBarriers();

		void flushBindingInfos();

		D3D12_VIEWPORT vp;

		D3D12_RECT rt;

		D3D12Core::GraphicsCommandListPtr commandList;

		//以下是内部追踪的状态，用于减少图形API的调用

		ID3D12PipelineState* currentPipelineState;

		D3D_PRIMITIVE_TOPOLOGY primitiveTopology;

		const D3D12Core::RootSignature* graphicsRootSignature;

		const D3D12Core::RootSignature* computeRootSignature;

		RootParameterCache graphicsRootParameterCache;

		RootParameterCache computeRootParameterCache;

		//根签名没变但切换了管线状态时，上一条 pass 设置过的根常量缓冲不应被新 pass 继承
		//这里记录这些根参数，如果用户在 draw / dispatch 前确实没重新设置，才真正置 0
		uint64_t pendingResetGraphicsRootCBVMask = 0ull;

		uint64_t pendingResetComputeRootCBVMask = 0ull;

		//同一批次内不允许重复设置同一个根常量缓冲槽位，这里记录本批次已设置过的根参数
		//根签名最多 64 个 DWORD，且每个根参数至少占用 1 个 DWORD，因此索引一定小于 64
		uint64_t pendingBindGraphicsRootCBVMask = 0ull;

		uint64_t pendingBindComputeRootCBVMask = 0ull;

		//记录是否真的要在 draw 之前重置索引缓冲
		bool pendingResetIndexBuffer = false;

		//一个批次内不允许重复设置索引缓冲
		bool pendingBindIndexBuffer = false;

		//记录是否真的要在 draw 之前重置顶点缓冲，一个 bit 对应一个槽位
		uint32_t pendingResetVertexBufferMask = 0u;

		//一个批次内不允许重复设置同一个槽位的顶点缓冲
		uint32_t pendingBindVertexBufferMask = 0u;

		//一个批次内只允许设置一次渲染目标
		bool pendingBindRenderTarget = false;

		//以下是用于每次draw call或dispatch call的临时资源

		//这里有个假设，微软的官方文档说每个根签名最多有 64 个 DWORD
		using RootConstantBufferDescs = Utils::StaticVector<RootConstantBufferDesc,
		                                                    D3D12Core::RootSignature::maxDWORD /
		                                                        D3D12Core::RootSignature::perDescriptorDWORD>;

		//图形与计算的根常量缓冲设置分开记录，避免用错误的API下发
		RootConstantBufferDescs graphicsRootConstantBufferDescs{ TOSTRING(graphicsRootConstantBufferDescs) };

		RootConstantBufferDescs computeRootConstantBufferDescs{ TOSTRING(computeRootConstantBufferDescs) };

		Utils::StaticVector<RenderTargetClearDesc, D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT>
			renderTargetClearDescs{ TOSTRING(renderTargetClearDescs) };

		DepthStencilClearDesc depthStencilClearDesc;

		uint64_t cachedRenderTargetFormatsPtrOffset;

		uint32_t cachedNumRenderTargets;

		DXGI_FORMAT cachedDepthStencilFormat;

		D3D12_PRIMITIVE_TOPOLOGY_TYPE cachedPrimitiveTopologyType;

		bool switchGraphicsPipelineState;

		D3D12Core::GraphicsState* graphicsState;

		D3D12Core::ComputeState* computeState;

		uint32_t blendStateOverride;

		uint32_t rasterizerStateOverride;

		uint32_t depthStencilStateOverride;

		//按 SetRenderTargets 调用顺序缓存一帧需要设置的渲染目标
		std::vector<D3D12_CPU_DESCRIPTOR_HANDLE> renderTargetHandles;

		//按 SetRenderTargets 调用顺序缓存一帧需要设置的渲染目标格式
		std::vector<DXGI_FORMAT> renderTargetFormats;

		//按 SetVertexBuffers 调用顺序缓存一帧需要设置的顶点缓冲视图
		std::vector<D3D12_VERTEX_BUFFER_VIEW> vertexBufferViews;

		//缓存一帧需要的所有着色器常量
		std::vector<uint32_t> shaderConstants[static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT)];

		//按 Draw/Dispatch Call 顺序缓存每 set*SConstants Call 需要改变的着色器资源
		std::vector<Resource::ShaderResourceDesc::TransitionDesc>
			shaderResourceDescs[static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT)];

		//按 SetRenderTargets 调用顺序缓存一帧需要设置的渲染目标
		std::vector<Resource::RenderTargetDesc::TransitionDesc> renderTargetDescs;

		//按 SetVertexBuffers 调用顺序缓存一帧需要设置的顶点缓冲
		std::vector<Resource::VertexBufferDesc::TransitionDesc> vertexBufferDescs;

		struct TextureBindingInfo
		{
			D3D12Resource::Texture* texture;

			uint32_t mipslice;

			D3D12Resource::ShaderBindingInfo* bindingInfo;
		};

		struct BufferBindingInfo
		{
			D3D12Resource::Buffer* buffer;

			D3D12Resource::ShaderBindingInfo* bindingInfo;
		};

		//需要检查是否还有绑定的 D3D12Resource::ShaderBindingInfo
		std::vector<D3D12Resource::ShaderBindingInfo*> checkBindingInfos;

		std::vector<TextureBindingInfo> dirtyTextureBindingInfos;

		std::vector<BufferBindingInfo> dirtyBufferBindingInfos;

		std::vector<TextureBindingInfo> dirtyWindowTextureBindingInfos;

		std::vector<BufferBindingInfo> dirtyWindowBufferBindingInfos;

		std::vector<TextureBindingInfo> textureBindingInfos;

		std::vector<BufferBindingInfo> bufferBindingInfos;

		//以下成员用于描述当前的着色器资源布局

		//根常量可以被用来提供资源
		Resource::ShaderResourceDesc::TransitionDesc rootConstantResources[static_cast<uint32_t>(
			D3D12Core::ShaderType::TYPECOUNT)][D3D12Core::RootSignature::maxPerShaderConstants] = {};

		//记录每个着色器阶段的根常量数组中当前提供资源的槽位
		uint32_t rootConstantResourceValid[static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT)] = {};

		//记录每个着色器阶段的根常量数组中当前为UAV资源的槽位
		uint32_t rootConstantUAVValid[static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT)] = {};

		//根常量缓冲可以被用来提供资源
		Resource::IndexTableDesc::TransitionDesc
			rootConstantBufferResources[static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT)] = {};

		//记录每个着色器阶段的根常量缓冲是否被使用
		uint8_t rootConstantBufferResourceValid = 0u;

		Resource::IndexBufferDesc::TransitionDesc indexBufferResource = {};

		Resource::VertexBufferDesc::TransitionDesc
			vertexBufferResources[D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT] = {};

		uint32_t vertexBufferResourceValid = 0u;

		Utils::StaticVector<Resource::RenderTargetDesc::TransitionDesc,
		                    D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT>
			renderTargetResources{ TOSTRING(renderTargetResources) };

		Resource::DepthStencilDesc::TransitionDesc depthStencilResource = {};
	};

	template<D3D12Core::ShaderType ShaderType>
	void GraphicsCommandExecuter::setShaderConstants(const uint64_t dataPtrOffset,
	                                                 const uint32_t numConstantValues,
	                                                 const uint32_t constantWriteOffset,
	                                                 const uint32_t resetFlags)
	{
		constantsWriteCheck(ShaderType, numConstantValues, constantWriteOffset);

		const uint32_t shaderIndex = static_cast<uint32_t>(ShaderType);

		const uint32_t rootParameterIndex =
			ShaderType == D3D12Core::ShaderType::COMPUTE ?
				getComputeRootSignature()->getLocalConstantsParameterIndex(ShaderType) :
				getGraphicsRootSignature()->getLocalConstantsParameterIndex(ShaderType);

		if constexpr (ShaderType == D3D12Core::ShaderType::COMPUTE)
		{
			commandList->setComputeRootConstants(rootParameterIndex,
			                                     numConstantValues,
			                                     shaderConstants[shaderIndex].data() + dataPtrOffset,
			                                     constantWriteOffset);
		}
		else
		{
			commandList->setGraphicsRootConstants(rootParameterIndex,
			                                      numConstantValues,
			                                      shaderConstants[shaderIndex].data() + dataPtrOffset,
			                                      constantWriteOffset);
		}

		uint32_t resetMask = resetFlags;

		while (resetMask)
		{
			const uint32_t slot = Utils::Math::bitScanForward(resetMask);

			unbindFromRootConstantSlot(ShaderType, slot);

			resetMask &= resetMask - 1u;
		}
	}

	template<D3D12Core::ShaderType ShaderType>
	void GraphicsCommandExecuter::setShaderResources(const uint64_t descPtrOffset,
	                                                 const uint32_t descCount,
	                                                 const uint32_t descWriteOffset)
	{
		constexpr uint32_t shaderIndex = static_cast<uint32_t>(ShaderType);

		for (uint32_t i = 0; i < descCount; i++)
		{
			bindRootConstantSlot(ShaderType,
			                     descWriteOffset + i,
			                     shaderResourceDescs[shaderIndex][descPtrOffset + i]);
		}
	}

	template<D3D12Core::ShaderType ShaderType>
	void GraphicsCommandExecuter::setConstantBuffer(
		const Resource::ConstantBufferDesc::TransitionDesc& constantBuffer,
		const D3D12_GPU_VIRTUAL_ADDRESS gpuAddress)
	{
		//同一着色器阶段的根常量缓冲槽位可能已经被别的缓冲占用，先解绑
		//但如果这次要绑的仍是同一个缓冲，就跳过解绑与重新登记，避免每帧抖动
		constexpr uint32_t shaderIndex = static_cast<uint32_t>(ShaderType);

		bool needRebind = true;

		if ((rootConstantBufferResourceValid & (1u << shaderIndex)) != 0u)
		{
			const Resource::ConstantBufferDesc::TransitionDesc& current =
				rootConstantBufferResources[shaderIndex].cbufferTransitionDesc;

			needRebind = current.resource != constantBuffer.resource;
		}

		if (needRebind)
		{
			unbindRootConstantBuffer(ShaderType);

			bindRootConstantBuffer(ShaderType, constantBuffer);
		}

		const uint32_t rootParameterIndex =
			ShaderType == D3D12Core::ShaderType::COMPUTE ?
				getComputeRootSignature()->getLocalConstantBufferParameterIndex(ShaderType) :
				getGraphicsRootSignature()->getLocalConstantBufferParameterIndex(ShaderType);

		if constexpr (ShaderType == D3D12Core::ShaderType::COMPUTE)
		{
			pushRootConstantBufferDesc<false>(rootParameterIndex, gpuAddress);
		}
		else
		{
			pushRootConstantBufferDesc<true>(rootParameterIndex, gpuAddress);
		}
	}

	template<D3D12Core::ShaderType ShaderType>
	void GraphicsCommandExecuter::setConstantBuffer(
		const Resource::IndexTableDesc::TransitionDesc& indexTable,
		const D3D12_GPU_VIRTUAL_ADDRESS gpuAddress)
	{
		//同一着色器阶段的根常量缓冲槽位可能已经被别的缓冲占用，先解绑
		//但如果这次要绑的仍是同一张索引表，就跳过解绑与重新登记，避免每帧抖动
		constexpr uint32_t shaderIndex = static_cast<uint32_t>(ShaderType);

		bool needRebind = true;

		if ((rootConstantBufferResourceValid & (1u << shaderIndex)) != 0u)
		{
			needRebind = rootConstantBufferResources[shaderIndex].cbufferTransitionDesc.resource !=
			             indexTable.cbufferTransitionDesc.resource;
		}

		if (needRebind)
		{
			unbindRootConstantBuffer(ShaderType);

			bindRootConstantBuffer(ShaderType, indexTable);
		}

		const uint32_t rootParameterIndex =
			ShaderType == D3D12Core::ShaderType::COMPUTE ?
				getComputeRootSignature()->getLocalConstantBufferParameterIndex(ShaderType) :
				getGraphicsRootSignature()->getLocalConstantBufferParameterIndex(ShaderType);

		if constexpr (ShaderType == D3D12Core::ShaderType::COMPUTE)
		{
			pushRootConstantBufferDesc<false>(rootParameterIndex, gpuAddress);
		}
		else
		{
			pushRootConstantBufferDesc<true>(rootParameterIndex, gpuAddress);
		}
	}

	template<bool IsGraphicsRootSignature>
	void GraphicsCommandExecuter::setRootConstantBuffer(const uint32_t rootParameterIndex,
	                                                    const D3D12_GPU_VIRTUAL_ADDRESS gpuAddress)
	{
		RootParameterCache& cache =
			IsGraphicsRootSignature ? graphicsRootParameterCache : computeRootParameterCache;

		const uint64_t bit = 1ull << rootParameterIndex;

		//用户重新设置了该根参数，不需要在 draw / dispatch 前置 0
		//注意放在幂等检查之前：即使地址没变、API 调用被跳过，也算用户重设过
		if constexpr (IsGraphicsRootSignature)
		{
			pendingResetGraphicsRootCBVMask &= ~bit;
		}
		else
		{
			pendingResetComputeRootCBVMask &= ~bit;
		}

		if ((cache.validMask & bit) != 0ull && cache.values[rootParameterIndex] == gpuAddress)
		{
			return;
		}

		if constexpr (IsGraphicsRootSignature)
		{
			commandList->setGraphicsRootConstantBuffer(rootParameterIndex, gpuAddress);
		}
		else
		{
			commandList->setComputeRootConstantBuffer(rootParameterIndex, gpuAddress);
		}

		cache.values[rootParameterIndex] = gpuAddress;

		cache.validMask |= bit;
	}

	template<bool IsGraphicsRootSignature>
	void GraphicsCommandExecuter::resetRootParameterCache()
	{
		if constexpr (IsGraphicsRootSignature)
		{
			graphicsRootParameterCache.validMask = 0ull;

			//重置根参数缓存时，记录的待重置的根常量缓冲也需要重置
			pendingResetGraphicsRootCBVMask = 0ull;
		}
		else
		{
			computeRootParameterCache.validMask = 0ull;

			//重置根参数缓存时，记录的待重置的根常量缓冲也需要重置
			pendingResetComputeRootCBVMask = 0ull;
		}
	}

	template<bool IsGraphicsRootSignature>
	void GraphicsCommandExecuter::pushRootConstantBufferDesc(const uint32_t rootParameterIndex,
	                                                         const D3D12_GPU_VIRTUAL_ADDRESS gpuAddress)
	{
		if constexpr (IsGraphicsRootSignature)
		{
			//同一个draw call内不允许重复绑定同一个根参数
			const uint64_t bit = 1ull << rootParameterIndex;

			if ((pendingBindGraphicsRootCBVMask & bit) != 0ull)
			{
				THROWLOG(LOGERROR() << "同一个 draw call 内重复绑定了根参数索引为" << rootParameterIndex
				                    << "的常量缓冲！");
			}

			pendingBindGraphicsRootCBVMask |= bit;

			graphicsRootConstantBufferDescs.push({ rootParameterIndex, gpuAddress });
		}
		else
		{
			//同一个draw call内不允许重复绑定同一个根参数
			const uint64_t bit = 1ull << rootParameterIndex;

			if ((pendingBindComputeRootCBVMask & bit) != 0ull)
			{
				THROWLOG(LOGERROR() << "同一个 dispatch call 内重复绑定了根参数索引为" << rootParameterIndex
				                    << "的常量缓冲！");
			}

			pendingBindComputeRootCBVMask |= bit;

			computeRootConstantBufferDescs.push({ rootParameterIndex, gpuAddress });
		}
	}

	template<bool IsGraphicsRootSignature>
	void GraphicsCommandExecuter::flushRootConstantBufferDescs()
	{
		if constexpr (IsGraphicsRootSignature)
		{
			//同一帧内混用图形与计算的根常量缓冲没有任何使用场景
			if (computeRootConstantBufferDescs.size())
			{
				THROWLOG(LOGERROR() << "侦测到计算根签名的根常量缓冲设置表非空！");
			}

			for (const RootConstantBufferDesc& desc : graphicsRootConstantBufferDescs)
			{
				setRootConstantBuffer<true>(desc.rootParameterIndex, desc.gpuAddress);
			}

			graphicsRootConstantBufferDescs.clear();

			pendingBindGraphicsRootCBVMask = 0ull;

			//剩下的位说明用户在 draw 前没有重新设置这些根常量缓冲，此时才真正置 0
			while (pendingResetGraphicsRootCBVMask)
			{
				const uint32_t rootParameterIndex =
					Utils::Math::bitScanForward(pendingResetGraphicsRootCBVMask);

				pendingResetGraphicsRootCBVMask &= pendingResetGraphicsRootCBVMask - 1ull;

				commandList->setGraphicsRootConstantBuffer(rootParameterIndex, 0ull);

				//置 0 后缓存必须同步失效，否则下次设置相同地址时会被误判为重复调用而跳过
				graphicsRootParameterCache.validMask &= ~(1ull << rootParameterIndex);
			}
		}
		else
		{
			if (graphicsRootConstantBufferDescs.size())
			{
				THROWLOG(LOGERROR() << "侦测到图形根签名的根常量缓冲设置表非空！");
			}

			for (const RootConstantBufferDesc& desc : computeRootConstantBufferDescs)
			{
				setRootConstantBuffer<false>(desc.rootParameterIndex, desc.gpuAddress);
			}

			computeRootConstantBufferDescs.clear();

			pendingBindComputeRootCBVMask = 0ull;

			//剩下的位说明用户在 dispatch 前没有重新设置这些根常量缓冲，此时才真正置 0
			while (pendingResetComputeRootCBVMask)
			{
				const uint32_t rootParameterIndex =
					Utils::Math::bitScanForward(pendingResetComputeRootCBVMask);

				pendingResetComputeRootCBVMask &= pendingResetComputeRootCBVMask - 1ull;

				commandList->setComputeRootConstantBuffer(rootParameterIndex, 0ull);

				//置 0 后缓存必须同步失效，否则下次设置相同地址时会被误判为重复调用而跳过
				computeRootParameterCache.validMask &= ~(1ull << rootParameterIndex);
			}
		}
	}

	template<GraphicsCommandExecuter::ShaderBindingSource Source>
	inline void GraphicsCommandExecuter::bindIndexedResource(
		const D3D12Core::ShaderType shaderType,
		const uint32_t slot,
		const Resource::ShaderResourceDesc::TransitionDesc& desc)
	{
		if (desc.type == Resource::ShaderResourceDesc::TransitionDesc::BUFFER)
		{
			if (desc.state == Resource::ShaderResourceDesc::TransitionDesc::CBV ||
			    desc.state == Resource::ShaderResourceDesc::TransitionDesc::SRV)
			{
				const D3D12Resource::ShaderBindingInfo::Usage targetUsage =
					desc.state == Resource::ShaderResourceDesc::TransitionDesc::CBV ?
						D3D12Resource::ShaderBindingInfo::Usage::CBV :
						D3D12Resource::ShaderBindingInfo::Usage::SRV;

				D3D12Resource::Buffer* const buffer = desc.bufferDesc.buffer;

				//作为 CBV 使用的话，buffer 有可能为 nullptr
				if (buffer)
				{
					//如果 buffer 有同伴，就意味着它要不是 buffer 要不就是 counter buffer，且两个 buffer 的当前用途都为 UAV
					unbindPeerBuffer(buffer);

					D3D12Resource::ShaderBindingInfo& bindingInfo = buffer->getBindingInfo();

					if (bindingInfo.getCurrentUsage() != D3D12Resource::ShaderBindingInfo::Usage::NONE &&
					    bindingInfo.getCurrentUsage() != targetUsage)
					{
						unbindResourceFromCurrentUsage(&bindingInfo);
					}

					bool enqueue = false;

					if constexpr (Source == ShaderBindingSource::RootConstantSlot)
					{
						enqueue = bindingInfo.bindAsRootConstantResource(shaderType, slot, targetUsage);
					}
					else
					{
						enqueue = bindingInfo.bindAsIndexTableResource(shaderType, targetUsage);
					}

					if (enqueue)
					{
						bufferBindingInfos.push_back({ buffer, &bindingInfo });
					}
				}
			}
			else if (desc.state == Resource::ShaderResourceDesc::TransitionDesc::UAV)
			{
				const D3D12Resource::ShaderBindingInfo::Usage targetUsage =
					D3D12Resource::ShaderBindingInfo::Usage::UAV;

				D3D12Resource::Buffer* const buffer = desc.bufferDesc.buffer;

				D3D12Resource::Buffer* const counterBuffer = desc.bufferDesc.counterBuffer;

				if (buffer)
				{
					D3D12Resource::ShaderBindingInfo& bindingInfo = buffer->getBindingInfo();

					if (bindingInfo.getCurrentUsage() != D3D12Resource::ShaderBindingInfo::Usage::NONE &&
					    bindingInfo.getCurrentUsage() != targetUsage)
					{
						unbindResourceFromCurrentUsage(&bindingInfo);
					}

					bool enqueue = false;

					if constexpr (Source == ShaderBindingSource::RootConstantSlot)
					{
						enqueue = bindingInfo.bindAsRootConstantResource(shaderType, slot, targetUsage);
					}
					else
					{
						enqueue = bindingInfo.bindAsIndexTableResource(shaderType, targetUsage);
					}

					if (enqueue)
					{
						bufferBindingInfos.push_back({ buffer, &bindingInfo });
					}

					if (counterBuffer)
					{
						buffer->setPeer(counterBuffer);

						counterBuffer->setPeer(buffer);
					}
				}

				if (counterBuffer)
				{
					D3D12Resource::ShaderBindingInfo& bindingInfo = counterBuffer->getBindingInfo();

					if (bindingInfo.getCurrentUsage() != D3D12Resource::ShaderBindingInfo::Usage::NONE &&
					    bindingInfo.getCurrentUsage() != targetUsage)
					{
						unbindResourceFromCurrentUsage(&bindingInfo);
					}

					bool enqueue = false;

					if constexpr (Source == ShaderBindingSource::RootConstantSlot)
					{
						enqueue = bindingInfo.bindAsRootConstantResource(shaderType, slot, targetUsage);
					}
					else
					{
						enqueue = bindingInfo.bindAsIndexTableResource(shaderType, targetUsage);
					}

					if (enqueue)
					{
						bufferBindingInfos.push_back({ counterBuffer, &bindingInfo });
					}
				}
			}
		}
		else if (desc.type == Resource::ShaderResourceDesc::TransitionDesc::TEXTURE)
		{
			if (desc.state == Resource::ShaderResourceDesc::TransitionDesc::SRV)
			{
				const D3D12Resource::ShaderBindingInfo::Usage targetUsage =
					D3D12Resource::ShaderBindingInfo::Usage::SRV;

				D3D12Resource::Texture* const texture = desc.textureDesc.texture;

				const uint32_t targetMipslice = desc.textureDesc.mipSlice;

				if (targetMipslice == D3D12Resource::D3D12_TRANSITION_ALL_MIPLEVELS)
				{
					if (texture->getMipLevels() > 1)
					{
						for (uint32_t mipSlice = 0; mipSlice < texture->getMipLevels(); mipSlice++)
						{
							D3D12Resource::ShaderBindingInfo& bindingInfo =
								texture->getMipBindingInfo(mipSlice);

							if (bindingInfo.getCurrentUsage() !=
							        D3D12Resource::ShaderBindingInfo::Usage::NONE &&
							    bindingInfo.getCurrentUsage() != targetUsage)
							{
								unbindResourceFromCurrentUsage(&bindingInfo);
							}

							bool enqueue = false;

							if constexpr (Source == ShaderBindingSource::RootConstantSlot)
							{
								enqueue =
									bindingInfo.bindAsRootConstantResource(shaderType, slot, targetUsage);
							}
							else
							{
								enqueue = bindingInfo.bindAsIndexTableResource(shaderType, targetUsage);
							}

							if (enqueue)
							{
								textureBindingInfos.push_back({ texture, mipSlice, &bindingInfo });
							}
						}
					}

					D3D12Resource::ShaderBindingInfo& bindingInfo = texture->getAllBindingInfo();

					// miplevel 为 1 时，texture 会退化为只持有一个 allBindingInfo，因此这里需要有个分支处理这种情况
					// miplelve 大于 1 时，分支内的逻辑不可达，因为全绑定信息在这种情况下的当前用法只能是 NONE 或者 SRV（targetUsage）
					if (bindingInfo.getCurrentUsage() != D3D12Resource::ShaderBindingInfo::Usage::NONE &&
					    bindingInfo.getCurrentUsage() != targetUsage)
					{
						unbindResourceFromCurrentUsage(&bindingInfo);
					}

					bool enqueue = false;

					if constexpr (Source == ShaderBindingSource::RootConstantSlot)
					{
						enqueue = bindingInfo.bindAsRootConstantResource(shaderType, slot, targetUsage);
					}
					else
					{
						enqueue = bindingInfo.bindAsIndexTableResource(shaderType, targetUsage);
					}

					if (enqueue)
					{
						textureBindingInfos.push_back({ texture, targetMipslice, &bindingInfo });
					}
				}
				else
				{
					D3D12Resource::ShaderBindingInfo& bindingInfo =
						texture->getMipBindingInfo(targetMipslice);

					if (bindingInfo.getCurrentUsage() != D3D12Resource::ShaderBindingInfo::Usage::NONE &&
					    bindingInfo.getCurrentUsage() != D3D12Resource::ShaderBindingInfo::Usage::SRV)
					{
						unbindResourceFromCurrentUsage(&bindingInfo);
					}

					bool enqueue = false;

					if constexpr (Source == ShaderBindingSource::RootConstantSlot)
					{
						enqueue = bindingInfo.bindAsRootConstantResource(shaderType, slot, targetUsage);
					}
					else
					{
						enqueue = bindingInfo.bindAsIndexTableResource(shaderType, targetUsage);
					}

					if (enqueue)
					{
						textureBindingInfos.push_back({ texture, targetMipslice, &bindingInfo });
					}
				}
			}
			else if (desc.state == Resource::ShaderResourceDesc::TransitionDesc::UAV)
			{
				const D3D12Resource::ShaderBindingInfo::Usage targetUsage =
					D3D12Resource::ShaderBindingInfo::Usage::UAV;

				D3D12Resource::Texture* const texture = desc.textureDesc.texture;

				unbindAllMipBindingInfo(texture);

				const uint32_t targetMipslice = desc.textureDesc.mipSlice;

				D3D12Resource::ShaderBindingInfo& bindingInfo = texture->getMipBindingInfo(targetMipslice);

				if (bindingInfo.getCurrentUsage() != D3D12Resource::ShaderBindingInfo::Usage::NONE &&
				    bindingInfo.getCurrentUsage() != targetUsage)
				{
					unbindResourceFromCurrentUsage(&bindingInfo);
				}

				bool enqueue = false;

				if constexpr (Source == ShaderBindingSource::RootConstantSlot)
				{
					enqueue = bindingInfo.bindAsRootConstantResource(shaderType, slot, targetUsage);
				}
				else
				{
					enqueue = bindingInfo.bindAsIndexTableResource(shaderType, targetUsage);
				}

				if (enqueue)
				{
					textureBindingInfos.push_back({ texture, targetMipslice, &bindingInfo });
				}
			}
		}
	}

	template<GraphicsCommandExecuter::ShaderBindingSource Source>
	inline bool GraphicsCommandExecuter::unbindBindingInfo(const D3D12Core::ShaderType shaderType,
	                                                       const uint32_t slot,
	                                                       D3D12Resource::ShaderBindingInfo& bindingInfo)
	{
		if constexpr (Source == ShaderBindingSource::RootConstantSlot)
		{
			return bindingInfo.unbindFromRootConstantSlot(shaderType, slot);
		}
		else
		{
			return bindingInfo.unbindFromIndexTable(shaderType);
		}
	}

	template<GraphicsCommandExecuter::ShaderBindingSource Source>
	inline void GraphicsCommandExecuter::unbindResourceBindingInfo(
		const D3D12Core::ShaderType shaderType,
		const uint32_t slot,
		const Resource::ShaderResourceDesc::TransitionDesc& desc)
	{
		if (desc.type == Resource::ShaderResourceDesc::TransitionDesc::TEXTURE)
		{
			D3D12Resource::Texture* const texture = desc.textureDesc.texture;

			const uint32_t mipSlice = desc.textureDesc.mipSlice;

			if (mipSlice == D3D12Resource::D3D12_TRANSITION_ALL_MIPLEVELS)
			{
				if (texture->getMipLevels() > 1)
				{
					for (uint32_t mip = 0; mip < texture->getMipLevels(); mip++)
					{
						D3D12Resource::ShaderBindingInfo& bindingInfo = texture->getMipBindingInfo(mip);

						if (unbindBindingInfo<Source>(shaderType, slot, bindingInfo))
						{
							checkBindingInfos.push_back(&bindingInfo);
						}
					}
				}

				D3D12Resource::ShaderBindingInfo& allBindingInfo = texture->getAllBindingInfo();

				if (unbindBindingInfo<Source>(shaderType, slot, allBindingInfo))
				{
					checkBindingInfos.push_back(&allBindingInfo);
				}
			}
			else
			{
				D3D12Resource::ShaderBindingInfo& bindingInfo = texture->getMipBindingInfo(mipSlice);

				if (unbindBindingInfo<Source>(shaderType, slot, bindingInfo))
				{
					checkBindingInfos.push_back(&bindingInfo);
				}
			}
		}
		else
		{
			D3D12Resource::Buffer* const buffer = desc.bufferDesc.buffer;

			D3D12Resource::Buffer* const counterBuffer = desc.bufferDesc.counterBuffer;

			if (buffer)
			{
				D3D12Resource::ShaderBindingInfo& bindingInfo = buffer->getBindingInfo();

				if (unbindBindingInfo<Source>(shaderType, slot, bindingInfo))
				{
					checkBindingInfos.push_back(&bindingInfo);
				}
			}

			if (counterBuffer)
			{
				D3D12Resource::ShaderBindingInfo& bindingInfo = counterBuffer->getBindingInfo();

				if (unbindBindingInfo<Source>(shaderType, slot, bindingInfo))
				{
					checkBindingInfos.push_back(&bindingInfo);
				}
			}

			//Peer 残留没关系，下次用作 UAV 时无影响，用于其它用途时有 unbindPeerBuffer 逻辑，会直接解绑同伴关系
		}
	}

	template<typename T>
	inline void GraphicsCommandExecuter::pushToDirtyList(const T& t)
	{
		if (t.bindingInfo->isRootResource())
		{
			if constexpr (std::is_same_v<T, GraphicsCommandExecuter::TextureBindingInfo>)
			{
				dirtyTextureBindingInfos.push_back(t);
			}
			else
			{
				dirtyBufferBindingInfos.push_back(t);
			}
		}
		else
		{
			if constexpr (std::is_same_v<T, GraphicsCommandExecuter::TextureBindingInfo>)
			{
				dirtyWindowTextureBindingInfos.push_back(t);
			}
			else
			{
				dirtyWindowBufferBindingInfos.push_back(t);
			}
		}
	}
}

#endif // _GEAR_CORE_GRAPHICSCOMMANDEXECUTER_H_
