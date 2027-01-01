#ifndef _GEAR_CORE_GRAPHICSCOMMANDEXECUTER_H_
#define _GEAR_CORE_GRAPHICSCOMMANDEXECUTER_H_

#include <Gear/Core/D3D12Core/GraphicsCommandList.h>

#include <Gear/Core/D3D12Core/RootSignature.h>

#include <Gear/Core/D3D12Core/GraphicsState.h>

#include <Gear/Core/D3D12Core/ComputeState.h>

#include <Gear/Core/GraphicsCommand/ClearCommandDesc.h>

#include <Gear/Resource/PipelineResourceDesc.h>

#include <Gear/Utils/BitmaskArray.h>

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

		//将多重采样源纹理解析到单采样目标纹理
		//调用前应由GraphicsContext完成合法性检查
		//源和目标纹理若当前仍作为管线资源使用，会自动登记dirty以便后续恢复其状态
		void resolveSubresource(const Resource::ResolveSubresourceDesc& dstDesc,
		                        const Resource::ResolveSubresourceDesc& srcDesc);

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

		//推迟到draw call或dispatch call清理渲染目标视图
		void clearRenderTarget(const ClearRenderTargetDesc& desc);

		//清理下一个draw call或dispatch call即将绑定或已经绑定的深度模板视图
		void clearDepthStencil(const ClearDepthStencilDesc& desc);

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
		void setViewports(const uint64_t viewportsPtrOffset, const uint32_t numViewports);

		//设置剪刀矩形
		void setScissorRects(const uint64_t scissorRectsPtrOffset, const uint32_t numScissorRects);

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

		//推迟到draw call或dispatch call清理无序访问视图
		void clearUnorderedAccess(const ClearUnorderedAccessDesc& desc);

		//打开命令列表并准备一帧录制；上一帧 end() 已重置追踪状态
		void begin();

		//重置本帧追踪状态，并完成帧尾残留的延迟清理请求
		void end();

		//用于第三方API直接操作命令列表后的状态重置
		//用户调用后应认为当前绑定的资源全部失效，因此之前仍留在 D3D12 上的窗口绑定会在下次 draw 前被解绑
		void resetThirdPartyStates();

		D3D12Core::GraphicsCommandList* getCommandList() const;

		uint64_t getRenderTargetHandlesWriteLocation() const;

		uint64_t getRenderTargetFormatsWriteLocation() const;

		uint64_t getVertexBufferViewsWriteLocation() const;

		uint64_t getViewportsWriteLocation() const;

		uint64_t getScissorRectsWriteLocation() const;

		uint64_t getShaderConstantsWriteLocation(const D3D12Core::ShaderType shaderType) const;

		uint64_t getShaderResourceDescsWriteLocation(const D3D12Core::ShaderType shaderType) const;

		uint64_t getRenderTargetDescsWriteLocation() const;

		uint64_t getVertexBufferDescsWriteLocation() const;

		void pushRenderTargetHandle(const D3D12_CPU_DESCRIPTOR_HANDLE handle);

		void pushRenderTargetFormat(const DXGI_FORMAT format);

		void pushVertexBufferView(const D3D12_VERTEX_BUFFER_VIEW& view);

		void pushViewports(const D3D12_VIEWPORT* const srcBegin, const uint32_t count);

		void pushScissorRects(const D3D12_RECT* const srcBegin, const uint32_t count);

		void pushShaderConstants(const D3D12Core::ShaderType shaderType,
		                         const uint32_t* const srcBegin,
		                         const uint32_t count);

		void pushShaderResourceDescs(const D3D12Core::ShaderType shaderType,
		                             const Resource::ShaderResourceDesc::TransitionDesc* const srcBegin,
		                             const uint32_t count);

		void pushRenderTargetDesc(const Resource::RenderTargetDesc& desc);

		void pushVertexBufferDesc(const Resource::VertexBufferDesc& desc);

		// 在命令流当前位置插入 PIX 命名区间开始或单点标记（endEvent结束最近一次beginEvent）
		// 调用要求：需在 begin()/end() 之间调用；name只接受字符串字面量（或字符数组）
		// PROFILE 下同一帧内同名事件的GPU耗时会累加为该帧的一个样本
		template<size_t N>
		void beginEvent(const char (&name)[N], const uint32_t color = 0u) const
		{
			commandList->beginEvent(name, color);
		}

		void endEvent() const
		{
			commandList->endEvent();
		}

		template<size_t N>
		void setMarker(const char (&name)[N], const uint32_t color = 0u) const
		{
			commandList->setMarker(name, color);
		}

	private:

		struct RootConstantBufferDesc
		{
			uint32_t rootParameterIndex;

			D3D12_GPU_VIRTUAL_ADDRESS gpuAddress;
		};

		//记录每个根参数最近一次设置的值，用于避免重复调用图形API
		using RootParameterCache =
			Utils::BitmaskArray<D3D12_GPU_VIRTUAL_ADDRESS, D3D12Core::RootSignature::maxDWORD>;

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

		void filterPendingClears();

		void executeTempStateClears();

		void executePendingClears();

		void executeUnorderedAccessClear(const ClearUnorderedAccessDesc& clear);

		//返回是否真的切换了根签名
		bool setGraphicsRootSignature(const D3D12Core::RootSignature* const rootSignature);

		//返回是否真的切换了根签名
		bool setComputeRootSignature(const D3D12Core::RootSignature* const rootSignature);

		//返回值有可能为 nullptr
		const D3D12Core::RootSignature* getGraphicsRootSignature() const;

		//返回值有可能为 nullptr
		const D3D12Core::RootSignature* getComputeRootSignature() const;

		void setResourceState(const Resource::RenderTargetDesc::TransitionDesc& desc);

		void setResourceState(const Resource::DepthStencilDesc::TransitionDesc& desc);

		void setResourceState(const Resource::UnorderedAccessDesc::TransitionDesc& desc);

		void prepareDrawCallResources();

		void prepareDispatchCallResources();

		void resetGraphicsRootSignature();

		void resetPrimitiveTopology();

		void resetViewports();

		void resetScissorRects();

		void resetComputeRootSignature();

		//检查当前正在使用的管线状态是否允许为该着色器设置根参数
		template<bool IsConstantBuffer>
		bool checkShaderRootParameterState(const D3D12Core::ShaderType shaderType) const;

		//返回是否可以提交本次根常量写入，根参数缺失或写入越界时返回 false
		template<bool IsDescriptorWrite>
		bool constantsWriteCheck(const D3D12Core::ShaderType shaderType,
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

		D3D12Core::GraphicsCommandListPtr commandList;

		//以下是内部追踪的状态，用于减少图形API的调用

		ID3D12PipelineState* currentPipelineState;

		D3D_PRIMITIVE_TOPOLOGY primitiveTopology;

		const D3D12Core::RootSignature* graphicsRootSignature;

		const D3D12Core::RootSignature* computeRootSignature;

		RootParameterCache graphicsRootParameterCache{ TOSTRING(graphicsRootParameterCache) };

		RootParameterCache computeRootParameterCache{ TOSTRING(computeRootParameterCache) };

		//根签名没变但切换了管线状态时，上一条 pass 设置过的根常量缓冲不应被新 pass 继承
		//这里记录这些根参数，如果用户在 draw / dispatch 前确实没重新设置，才真正置 0
		uint64_t pendingResetGraphicsRootCBVMask = 0ull;

		uint64_t pendingResetComputeRootCBVMask = 0ull;

		//记录是否真的要在 draw 之前重置索引缓冲
		bool pendingResetIndexBuffer = false;

		//记录是否真的要在 draw 之前重置顶点缓冲，一个 bit 对应一个槽位
		uint32_t pendingResetVertexBufferMask = 0u;

		//以下是用于每次draw call或dispatch call的临时资源

		//这里有个假设，微软的官方文档说每个根签名最多有 64 个 DWORD
		using RootConstantBufferDescs = Utils::StaticVector<RootConstantBufferDesc,
		                                                    D3D12Core::RootSignature::maxDWORD /
		                                                        D3D12Core::RootSignature::perDescriptorDWORD>;

		//图形与计算的根常量缓冲设置分开记录，避免用错误的API下发
		RootConstantBufferDescs graphicsRootConstantBufferDescs{ TOSTRING(graphicsRootConstantBufferDescs) };

		RootConstantBufferDescs computeRootConstantBufferDescs{ TOSTRING(computeRootConstantBufferDescs) };

		std::vector<ClearRenderTargetDesc> pendingRenderTargetClears;

		std::vector<ClearDepthStencilDesc> pendingDepthClears;

		std::vector<ClearUnorderedAccessDesc> pendingUnorderedAccessClears;

		std::vector<ClearRenderTargetDesc> renderTargetClearsAfterBarrier;

		std::vector<ClearDepthStencilDesc> depthStencilClearsAfterBarrier;

		std::vector<ClearUnorderedAccessDesc> unorderedAccessClearsAfterBarrier;

		std::vector<ClearRenderTargetDesc> renderTargetClearsNeedTempState;

		std::vector<ClearDepthStencilDesc> depthStencilClearsNeedTempState;

		std::vector<ClearUnorderedAccessDesc> unorderedAccessClearsNeedTempState;

		uint64_t cachedRenderTargetFormatsPtrOffset;

		//记录当前已绑定的渲染目标描述在 renderTargetDescs 中的位置
		//ptrOffset 为 UINT64_MAX 表示当前没有绑定自定义渲染目标
		uint64_t cachedRenderTargetResourcesPtrOffset;

		uint32_t cachedNumRenderTargets;

		DXGI_FORMAT cachedDepthStencilFormat;

		uint32_t cachedSampleCount;

		uint32_t cachedSampleQuality;

		D3D12_PRIMITIVE_TOPOLOGY_TYPE cachedPrimitiveTopologyType;

		//记录最近一次提交的视口和剪刀矩形在缓存中的位置，用于避免重复调用图形API
		//ptrOffset 为 UINT64_MAX 表示当前没有有效的记录
		uint64_t cachedViewportsPtrOffset;

		uint32_t cachedNumViewports;

		uint64_t cachedScissorRectsPtrOffset;

		uint32_t cachedNumScissorRects;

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

		//按 SetViewports 调用顺序缓存一帧需要设置的视口
		std::vector<D3D12_VIEWPORT> viewports;

		//按 SetScissorRects 调用顺序缓存一帧需要设置的剪刀矩形
		std::vector<D3D12_RECT> scissorRects;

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

		using RootConstantResourceArray = Utils::BitmaskArray<Resource::ShaderResourceDesc::TransitionDesc,
		                                                      D3D12Core::RootSignature::maxPerShaderConstants,
		                                                      1>;

		static constexpr size_t rootConstantUAVSubsetIndex = 0u;

		//根常量可以被用来提供资源，子集位图表示UAV资源
		std::array<RootConstantResourceArray, static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT)>
			rootConstantResources{ RootConstantResourceArray{ TOSTRING(rootConstantResources[VERTEX]) },
			                       RootConstantResourceArray{ TOSTRING(rootConstantResources[HULL]) },
			                       RootConstantResourceArray{ TOSTRING(rootConstantResources[DOMAIN]) },
			                       RootConstantResourceArray{ TOSTRING(rootConstantResources[GEOMETRY]) },
			                       RootConstantResourceArray{ TOSTRING(rootConstantResources[PIXEL]) },
			                       RootConstantResourceArray{ TOSTRING(rootConstantResources[COMPUTE]) },
			                       RootConstantResourceArray{
									   TOSTRING(rootConstantResources[AMPLIFICATION]) },
			                       RootConstantResourceArray{ TOSTRING(rootConstantResources[MESH]) } };

		//根常量缓冲可以被用来提供资源
		Utils::BitmaskArray<Resource::IndexTableDesc::TransitionDesc,
		                    static_cast<size_t>(D3D12Core::ShaderType::TYPECOUNT)>
			rootConstantBufferResources{ TOSTRING(rootConstantBufferResources) };

		Utils::BitmaskArray<Resource::IndexBufferDesc::TransitionDesc, 1> indexBufferResource{ TOSTRING(
			indexBufferResource) };

		Utils::BitmaskArray<Resource::VertexBufferDesc::TransitionDesc,
		                    D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT>
			vertexBufferResources{ TOSTRING(vertexBufferResources) };

		Utils::BitmaskArray<Resource::DepthStencilDesc::TransitionDesc, 1> depthStencilResource{ TOSTRING(
			depthStencilResource) };
	};

	template<bool IsConstantBuffer>
	bool GraphicsCommandExecuter::checkShaderRootParameterState(const D3D12Core::ShaderType shaderType) const
	{
		const bool isComputeStage = shaderType == D3D12Core::ShaderType::COMPUTE;

		const bool validPipelineState = isComputeStage ? computeState != nullptr : graphicsState != nullptr;

		const D3D12Core::RootSignature* const rootSignature =
			isComputeStage ? computeRootSignature : graphicsRootSignature;

		if (!validPipelineState)
		{
#ifdef _DEBUG
			const char* const shaderName = D3D12Core::getShaderTypeName(shaderType);
			const char* const parameterName = IsConstantBuffer ? "根常量缓冲" : "根常量";

			if (isComputeStage)
			{
				if (graphicsState != nullptr)
				{
					LOGWARNING() << "侦测到当前使用的是图形管线状态，不能设置" << shaderName
								 << "的" << parameterName << "，已跳过本次设置";
				}
				else
				{
					LOGWARNING() << "侦测到计算根签名未绑定，不能设置" << shaderName << "的" << parameterName
								 << "，已跳过本次设置";
				}
			}
			else
			{
				if (computeState != nullptr)
				{
					LOGWARNING() << "侦测到当前使用的是计算管线状态，不能设置" << shaderName
								 << "的" << parameterName << "，已跳过本次设置";
				}
				else
				{
					LOGWARNING() << "侦测到图形根签名未绑定，不能设置" << shaderName << "的" << parameterName
								 << "，已跳过本次设置";
				}
			}
#endif
			return false;
		}

		if (rootSignature == nullptr)
		{
#ifdef _DEBUG
			if (isComputeStage)
			{
				LOGWARNING() << "侦测到计算根签名未绑定，不能设置" << D3D12Core::getShaderTypeName(shaderType)
							 << "的" << (IsConstantBuffer ? "根常量缓冲" : "根常量") << "，已跳过本次设置";
			}
			else
			{
				LOGWARNING() << "侦测到图形根签名未绑定，不能设置" << D3D12Core::getShaderTypeName(shaderType)
							 << "的" << (IsConstantBuffer ? "根常量缓冲" : "根常量") << "，已跳过本次设置";
			}
#endif
			return false;
		}

		return true;
	}

	template<bool IsDescriptorWrite>
	bool GraphicsCommandExecuter::constantsWriteCheck(const D3D12Core::ShaderType shaderType,
	                                                  const uint32_t numWrite,
	                                                  const uint32_t offset) const
	{
		if (!checkShaderRootParameterState<false>(shaderType))
		{
			return false;
		}

		const D3D12Core::RootSignature* const rootSignature =
			shaderType == D3D12Core::ShaderType::COMPUTE ? getComputeRootSignature() :
			                                               getGraphicsRootSignature();

		if (!rootSignature->hasShaderRootParameters(shaderType))
		{
#ifdef _DEBUG
			if constexpr (IsDescriptorWrite)
			{
				LOGWARNING() << "侦测到当前根签名没有为" << D3D12Core::getShaderTypeName(shaderType)
							 << "分配根常量描述符槽位，已跳过本次描述符登记";
			}
			else
			{
				LOGWARNING() << "侦测到当前根签名没有为" << D3D12Core::getShaderTypeName(shaderType)
							 << "分配根常量参数，已跳过本次根常量设置";
			}
#endif
			return false;
		}

		const uint32_t numShaderConstants = rootSignature->getNumShaderConstants(shaderType);

		if (numWrite > numShaderConstants || offset > numShaderConstants - numWrite)
		{
#ifdef _DEBUG
			const uint64_t end = static_cast<uint64_t>(offset) + numWrite - 1u;

			if constexpr (IsDescriptorWrite)
			{
				LOGWARNING() << "侦测到" << D3D12Core::getShaderTypeName(shaderType) << "的描述符槽位区间["
							 << offset << ", " << end << "]超出当前根签名分配的根常量槽位上限"
							 << numShaderConstants << "，已跳过本次描述符登记";
			}
			else
			{
				LOGWARNING() << "侦测到" << D3D12Core::getShaderTypeName(shaderType) << "的根常量写入区间["
							 << offset << ", " << end << "]超出当前根签名分配的上限" << numShaderConstants
							 << "，已跳过本次根常量设置";
			}
#endif
			return false;
		}

		return true;
	}

	template<D3D12Core::ShaderType ShaderType>
	void GraphicsCommandExecuter::setShaderConstants(const uint64_t dataPtrOffset,
	                                                 const uint32_t numConstantValues,
	                                                 const uint32_t constantWriteOffset,
	                                                 const uint32_t resetFlags)
	{
		if (!constantsWriteCheck<false>(ShaderType, numConstantValues, constantWriteOffset))
		{
			return;
		}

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
		if (!constantsWriteCheck<true>(ShaderType, descCount, descWriteOffset))
		{
			return;
		}

		constexpr uint32_t shaderIndex = static_cast<uint32_t>(ShaderType);

		for (uint32_t i = 0; i < descCount; i++)
		{
			bindRootConstantSlot(
				ShaderType, descWriteOffset + i, shaderResourceDescs[shaderIndex][descPtrOffset + i]);
		}
	}

	template<D3D12Core::ShaderType ShaderType>
	void GraphicsCommandExecuter::setConstantBuffer(
		const Resource::ConstantBufferDesc::TransitionDesc& constantBuffer,
		const D3D12_GPU_VIRTUAL_ADDRESS gpuAddress)
	{
		if (!checkShaderRootParameterState<true>(ShaderType))
		{
			return;
		}

		const D3D12Core::RootSignature* const rootSignature = ShaderType == D3D12Core::ShaderType::COMPUTE ?
		                                                          getComputeRootSignature() :
		                                                          getGraphicsRootSignature();

		if (!rootSignature->hasShaderRootParameters(ShaderType))
		{
#ifdef _DEBUG
			LOGWARNING() << "侦测到当前根签名没有为" << D3D12Core::getShaderTypeName(ShaderType)
						 << "分配根常量缓冲参数，已跳过本次根常量缓冲设置";
#endif
			return;
		}

		//同一着色器阶段的根常量缓冲槽位可能已经被别的缓冲占用，先解绑
		//但如果这次要绑的仍是同一个缓冲，就跳过解绑与重新登记，避免每帧抖动
		constexpr uint32_t shaderIndex = static_cast<uint32_t>(ShaderType);

		bool needRebind = true;

		if (rootConstantBufferResources.contains(shaderIndex))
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

		const uint32_t rootParameterIndex = rootSignature->getLocalConstantBufferParameterIndex(ShaderType);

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
		if (!checkShaderRootParameterState<true>(ShaderType))
		{
			return;
		}

		const D3D12Core::RootSignature* const rootSignature = ShaderType == D3D12Core::ShaderType::COMPUTE ?
		                                                          getComputeRootSignature() :
		                                                          getGraphicsRootSignature();

		if (!rootSignature->hasShaderRootParameters(ShaderType))
		{
#ifdef _DEBUG
			LOGWARNING() << "侦测到当前根签名没有为" << D3D12Core::getShaderTypeName(ShaderType)
						 << "分配根常量缓冲参数，已跳过本次根常量缓冲设置";
#endif
			return;
		}

		//同一着色器阶段的根常量缓冲槽位可能已经被别的缓冲占用，先解绑
		//但如果这次要绑的仍是同一张索引表，就跳过解绑与重新登记，避免每帧抖动
		constexpr uint32_t shaderIndex = static_cast<uint32_t>(ShaderType);

		bool needRebind = true;

		if (rootConstantBufferResources.contains(shaderIndex))
		{
			needRebind = rootConstantBufferResources[shaderIndex].cbufferTransitionDesc.resource !=
			             indexTable.cbufferTransitionDesc.resource;
		}

		if (needRebind)
		{
			unbindRootConstantBuffer(ShaderType);

			bindRootConstantBuffer(ShaderType, indexTable);
		}

		const uint32_t rootParameterIndex = rootSignature->getLocalConstantBufferParameterIndex(ShaderType);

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

		if (cache.contains(rootParameterIndex) && cache[rootParameterIndex] == gpuAddress)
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

		cache.set(rootParameterIndex, gpuAddress);
	}

	template<bool IsGraphicsRootSignature>
	void GraphicsCommandExecuter::resetRootParameterCache()
	{
		if constexpr (IsGraphicsRootSignature)
		{
			graphicsRootParameterCache.clear();

			//重置根参数缓存时，记录的待重置的根常量缓冲也需要重置
			pendingResetGraphicsRootCBVMask = 0ull;
		}
		else
		{
			computeRootParameterCache.clear();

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
			graphicsRootConstantBufferDescs.push({ rootParameterIndex, gpuAddress });
		}
		else
		{
			computeRootConstantBufferDescs.push({ rootParameterIndex, gpuAddress });
		}
	}

	template<bool IsGraphicsRootSignature>
	void GraphicsCommandExecuter::flushRootConstantBufferDescs()
	{
		if constexpr (IsGraphicsRootSignature)
		{
			for (const RootConstantBufferDesc& desc : graphicsRootConstantBufferDescs)
			{
				setRootConstantBuffer<true>(desc.rootParameterIndex, desc.gpuAddress);
			}

			graphicsRootConstantBufferDescs.clear();

			//剩下的位说明用户在 draw 前没有重新设置这些根常量缓冲，此时才真正置 0
			while (pendingResetGraphicsRootCBVMask)
			{
				const uint32_t rootParameterIndex =
					Utils::Math::bitScanForward(pendingResetGraphicsRootCBVMask);

				pendingResetGraphicsRootCBVMask &= pendingResetGraphicsRootCBVMask - 1ull;

				commandList->setGraphicsRootConstantBuffer(rootParameterIndex, 0ull);

				//置 0 后缓存必须同步失效，否则下次设置相同地址时会被误判为重复调用而跳过
				graphicsRootParameterCache.erase(rootParameterIndex);
			}
		}
		else
		{
			for (const RootConstantBufferDesc& desc : computeRootConstantBufferDescs)
			{
				setRootConstantBuffer<false>(desc.rootParameterIndex, desc.gpuAddress);
			}

			computeRootConstantBufferDescs.clear();

			//剩下的位说明用户在 dispatch 前没有重新设置这些根常量缓冲，此时才真正置 0
			while (pendingResetComputeRootCBVMask)
			{
				const uint32_t rootParameterIndex =
					Utils::Math::bitScanForward(pendingResetComputeRootCBVMask);

				pendingResetComputeRootCBVMask &= pendingResetComputeRootCBVMask - 1ull;

				commandList->setComputeRootConstantBuffer(rootParameterIndex, 0ull);

				//置 0 后缓存必须同步失效，否则下次设置相同地址时会被误判为重复调用而跳过
				computeRootParameterCache.erase(rootParameterIndex);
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
