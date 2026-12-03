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
		//GraphicsContext(GraphicsCommandGenerator) 需要保证 setShaderConstants 调用仅在 Draw/Dispatch 之前

		template<D3D12Core::ShaderType ShaderType>
		void setShaderConstants(const uint64_t dataPtrOffset,
		                        const uint32_t numConstantValues,
		                        const uint32_t constantWriteOffset,
		                        const uint64_t descPtrOffset,
		                        const uint32_t descCount,
		                        const uint32_t resetFlags);

		template<D3D12Core::ShaderType ShaderType>
		void setConstantBuffer(const Resource::ConstantBufferDesc& constantBuffer);

		template<D3D12Core::ShaderType ShaderType>
		void setConstantBuffer(const Resource::IndexTableDesc& indexTable);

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
		void clearUnorderedAccess(const Resource::UAVClearDesc& desc, const float values[4]);

		//清理UAV
		void clearUnorderedAccess(const Resource::UAVClearDesc& desc, const uint32_t values[4]);

		void begin();

		void end();

		//仅用于第三方API和每帧开始的追踪状态重置
		void resetTrackedStates();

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

		void pushShaderResourceDesc(const D3D12Core::ShaderType shaderType,
		                            const Resource::ShaderResourceDesc& desc,
		                            const uint32_t constantWriteOffset);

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

		void setPipelineState(ID3D12PipelineState* const pipelineState);

		template<bool IsGraphicsRootSignature>
		void setRootConstantBuffer(const uint32_t rootParameterIndex,
		                           const D3D12_GPU_VIRTUAL_ADDRESS gpuAddress);

		void resetRootParameterCache(RootParameterCache& cache);

		template<bool IsGraphicsRootSignature>
		void pushRootConstantBufferDesc(const uint32_t rootParameterIndex,
		                                const D3D12_GPU_VIRTUAL_ADDRESS gpuAddress);

		template<bool IsGraphicsRootSignature>
		void flushRootConstantBufferDescs();

		//在每次draw/dispatch前把根常量数组当前提供的资源重新转换到正确的状态
		template<bool IsGraphicsRootSignature>
		void rebindShaderResources();

		template<D3D12Core::ShaderType ShaderType>
		void rebindConstantResources();

		//清空所有着色器阶段登记的根常量资源
		void resetConstantResources();

		void flushRenderTargetClearDescs();

		void resetDepthStencilClearDesc();

		//返回是否真的切换了根签名
		bool setGraphicsRootSignature(const D3D12Core::RootSignature* const rootSignature);

		//返回是否真的切换了根签名
		bool setComputeRootSignature(const D3D12Core::RootSignature* const rootSignature);

		const D3D12Core::RootSignature* getGraphicsRootSignature() const;

		const D3D12Core::RootSignature* getComputeRootSignature() const;

		void setResourceState(const Resource::ShaderResourceDesc::TransitionDesc& desc,
		                      const uint32_t targetSRVState);

		void setResourceState(const Resource::RenderTargetDesc::TransitionDesc& desc);

		void setResourceState(const Resource::DepthStencilDesc::TransitionDesc& desc);

		void setResourceState(const Resource::VertexBufferDesc::TransitionDesc& desc);

		void setResourceState(const Resource::IndexBufferDesc::TransitionDesc& desc);

		void setResourceState(const Resource::UAVClearDesc::TransitionDesc& desc);

		void setResourceState(const Resource::ConstantBufferDesc::TransitionDesc& desc);

		void flushIndexTableBindingList();

		void prepareDrawCallResources();

		void prepareDispatchCallResources();

		void resetGraphicsRootSignature();

		void resetPrimitiveTopology();

		void resetComputeRootSignature();

		void constantsWriteCheck(const D3D12Core::ShaderType shaderType,
		                         const uint32_t numWrite,
		                         const uint32_t offset) const;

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

		//按 SetRenderTargets 调用顺序缓存一帧需要设置的渲染目标
		std::vector<D3D12_CPU_DESCRIPTOR_HANDLE> renderTargetHandles;

		//按 SetRenderTargets 调用顺序缓存一帧需要设置的渲染目标格式
		std::vector<DXGI_FORMAT> renderTargetFormats;

		//按 SetVertexBuffers 调用顺序缓存一帧需要设置的顶点缓冲视图
		std::vector<D3D12_VERTEX_BUFFER_VIEW> vertexBufferViews;

		//缓存一帧需要的所有着色器常量
		std::vector<uint32_t> shaderConstants[static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT)];

		//按 Draw/Dispatch Call 顺序缓存每 set*SConstants Call 需要改变的着色器资源
		std::vector<std::pair<Resource::ShaderResourceDesc::TransitionDesc, uint32_t>>
			shaderResourceDescs[static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT)];

		//记录每个着色器阶段的根常量数组中当前提供资源的位置
		//根签名切换时整张表会被清空，因此不需要随每帧清空
		Resource::ShaderResourceDesc::TransitionDesc constantResources[static_cast<uint32_t>(
			D3D12Core::ShaderType::TYPECOUNT)][D3D12Core::RootSignature::maxPerShaderConstants] = {};

		//记录每个着色器阶段的根常量数组中当前提供资源的槽位，每一位对应一个槽位
		uint32_t constantResourceValid[static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT)] = {};

		//按 SetRenderTargets 调用顺序缓存一帧需要设置的渲染目标
		std::vector<Resource::RenderTargetDesc::TransitionDesc> renderTargetDescs;

		//按 SetVertexBuffers 调用顺序缓存一帧需要设置的顶点缓冲
		std::vector<Resource::VertexBufferDesc::TransitionDesc> vertexBufferDescs;

		//存储每 draw / dispatch call 需要绑定的索引表
		std::vector<Resource::IndexTableDesc> indexTableBindingList;
	};

	template<D3D12Core::ShaderType ShaderType>
	void GraphicsCommandExecuter::setShaderConstants(const uint64_t dataPtrOffset,
	                                                 const uint32_t numConstantValues,
	                                                 const uint32_t constantWriteOffset,
	                                                 const uint64_t descPtrOffset,
	                                                 const uint32_t descCount,
	                                                 const uint32_t resetFlags)
	{
		constantsWriteCheck(ShaderType, numConstantValues, constantWriteOffset);

		const uint32_t shaderIndex = static_cast<uint32_t>(ShaderType);

		uint32_t rootParameterIndex = 0;

		if constexpr (ShaderType == D3D12Core::ShaderType::VERTEX)
		{
			rootParameterIndex = getGraphicsRootSignature()->getVSConstantsParameterIndex();
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::HULL)
		{
			rootParameterIndex = getGraphicsRootSignature()->getHSConstantsParameterIndex();
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::DOMAIN)
		{
			rootParameterIndex = getGraphicsRootSignature()->getDSConstantsParameterIndex();
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::GEOMETRY)
		{
			rootParameterIndex = getGraphicsRootSignature()->getGSConstantsParameterIndex();
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::PIXEL)
		{
			rootParameterIndex = getGraphicsRootSignature()->getPSConstantsParameterIndex();
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::COMPUTE)
		{
			rootParameterIndex = getComputeRootSignature()->getCSConstantsParameterIndex();
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::AMPLIFICATION)
		{
			rootParameterIndex = getGraphicsRootSignature()->getASConstantsParameterIndex();
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::MESH)
		{
			rootParameterIndex = getGraphicsRootSignature()->getMSConstantsParameterIndex();
		}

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

		//valid 00001111
		//reset 10101100 ~reset 01010011
		//00000011
		//重置标志先取反再与
		constantResourceValid[shaderIndex] &= ~resetFlags;

		//再根据设置的Descs来登记有效位置
		for (uint32_t i = 0; i < descCount; i++)
		{
			const std::pair<Resource::ShaderResourceDesc::TransitionDesc, uint32_t>& desc =
				shaderResourceDescs[shaderIndex][descPtrOffset + i];

			constantResources[shaderIndex][desc.second] = desc.first;

			constantResourceValid[shaderIndex] |= (1u << desc.second);
		}
	}

	template<D3D12Core::ShaderType ShaderType>
	void GraphicsCommandExecuter::setConstantBuffer(const Resource::ConstantBufferDesc& constantBuffer)
	{
		setResourceState(constantBuffer.transitionDesc);

		uint32_t rootParameterIndex = 0;

		if constexpr (ShaderType == D3D12Core::ShaderType::VERTEX)
		{
			rootParameterIndex = getGraphicsRootSignature()->getVSConstantBufferParameterIndex();
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::HULL)
		{
			rootParameterIndex = getGraphicsRootSignature()->getHSConstantBufferParameterIndex();
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::DOMAIN)
		{
			rootParameterIndex = getGraphicsRootSignature()->getDSConstantBufferParameterIndex();
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::GEOMETRY)
		{
			rootParameterIndex = getGraphicsRootSignature()->getGSConstantBufferParameterIndex();
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::PIXEL)
		{
			rootParameterIndex = getGraphicsRootSignature()->getPSConstantBufferParameterIndex();
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::COMPUTE)
		{
			rootParameterIndex = getComputeRootSignature()->getCSConstantBufferParameterIndex();
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::AMPLIFICATION)
		{
			rootParameterIndex = getGraphicsRootSignature()->getASConstantBufferParameterIndex();
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::MESH)
		{
			rootParameterIndex = getGraphicsRootSignature()->getMSConstantBufferParameterIndex();
		}

		if constexpr (ShaderType == D3D12Core::ShaderType::COMPUTE)
		{
			pushRootConstantBufferDesc<false>(rootParameterIndex, constantBuffer.gpuAddress);
		}
		else
		{
			pushRootConstantBufferDesc<true>(rootParameterIndex, constantBuffer.gpuAddress);
		}
	}

	template<D3D12Core::ShaderType ShaderType>
	void GraphicsCommandExecuter::setConstantBuffer(const Resource::IndexTableDesc& indexTable)
	{
		const Resource::IndexTableBindingState::Binding bindingState = indexTable.bindingState->binding;

		//转换 IndexTable 索引的资源的资源状态
		if (bindingState != Resource::IndexTableBindingState::Binding::ALL)
		{
			if constexpr (ShaderType == D3D12Core::ShaderType::PIXEL)
			{
				if (bindingState != Resource::IndexTableBindingState::Binding::PIXEL)
				{
					if (bindingState == Resource::IndexTableBindingState::Binding::NONE)
					{
						indexTable.bindingState->binding = Resource::IndexTableBindingState::Binding::PIXEL;
					}
					else if (bindingState == Resource::IndexTableBindingState::Binding::NONPIXEL)
					{
						indexTable.bindingState->binding = Resource::IndexTableBindingState::Binding::ALL;
					}

					const Resource::ShaderResourceDesc::TransitionDesc* const transitionDescs =
						indexTable.transitionDescs;

					const uint64_t numTransitionDescs = *indexTable.numTransitionDescs;

					for (uint64_t i = 0; i < numTransitionDescs; i++)
					{
						setResourceState(transitionDescs[i], D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
					}
				}
			}
			else
			{
				if (bindingState != Resource::IndexTableBindingState::Binding::NONPIXEL)
				{
					if (bindingState == Resource::IndexTableBindingState::Binding::NONE)
					{
						indexTable.bindingState->binding =
							Resource::IndexTableBindingState::Binding::NONPIXEL;
					}
					else if (bindingState == Resource::IndexTableBindingState::Binding::PIXEL)
					{
						indexTable.bindingState->binding = Resource::IndexTableBindingState::Binding::ALL;
					}

					const Resource::ShaderResourceDesc::TransitionDesc* const transitionDescs =
						indexTable.transitionDescs;

					const uint64_t numTransitionDescs = *indexTable.numTransitionDescs;

					for (uint64_t i = 0; i < numTransitionDescs; i++)
					{
						setResourceState(transitionDescs[i], D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
					}
				}
			}

			if (!indexTable.bindingState->inBindingList)
			{
				indexTable.bindingState->inBindingList = true;

				indexTableBindingList.push_back(indexTable);
			}
		}

		setConstantBuffer<ShaderType>(indexTable.constantBufferDesc);
	}

	template<bool IsGraphicsRootSignature>
	void GraphicsCommandExecuter::setRootConstantBuffer(const uint32_t rootParameterIndex,
	                                                    const D3D12_GPU_VIRTUAL_ADDRESS gpuAddress)
	{
		RootParameterCache& cache =
			IsGraphicsRootSignature ? graphicsRootParameterCache : computeRootParameterCache;

		const uint64_t bit = 1ull << rootParameterIndex;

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
	void GraphicsCommandExecuter::pushRootConstantBufferDesc(const uint32_t rootParameterIndex,
	                                                         const D3D12_GPU_VIRTUAL_ADDRESS gpuAddress)
	{
		if constexpr (IsGraphicsRootSignature)
		{
			//同一个draw call内不允许重复绑定同一个根参数
			for (const RootConstantBufferDesc& existing : graphicsRootConstantBufferDescs)
			{
				if (existing.rootParameterIndex == rootParameterIndex)
				{
					THROWLOG(LOGERROR() << "同一个 draw call 内重复绑定了根参数索引为" << rootParameterIndex
					                    << "的常量缓冲！");
				}
			}

			graphicsRootConstantBufferDescs.push({ rootParameterIndex, gpuAddress });
		}
		else
		{
			//同一个draw call内不允许重复绑定同一个根参数
			for (const RootConstantBufferDesc& existing : computeRootConstantBufferDescs)
			{
				if (existing.rootParameterIndex == rootParameterIndex)
				{
					THROWLOG(LOGERROR() << "同一个 dispatch call 内重复绑定了根参数索引为"
					                    << rootParameterIndex << "的常量缓冲！");
				}
			}

			computeRootConstantBufferDescs.push({ rootParameterIndex, gpuAddress });
		}
	}

	template<D3D12Core::ShaderType ShaderType>
	void GraphicsCommandExecuter::rebindConstantResources()
	{
		constexpr uint32_t shaderIndex = static_cast<uint32_t>(ShaderType);

		constexpr D3D12_RESOURCE_STATES targetSRVState = (ShaderType == D3D12Core::ShaderType::PIXEL) ?
		                                                     D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE :
		                                                     D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;

		//00110011
		uint32_t mask = constantResourceValid[shaderIndex];

		while (mask)
		{
			const uint32_t i = Utils::Math::bitScanForward(mask);

			setResourceState(constantResources[shaderIndex][i], targetSRVState);

			//0011 0011 & 0011 0010 = 0011 0010
			//0011 0010 & 0011 0001 = 0011 0000 
			//0011 0000 & 0010 1111 = 0010 0000
			//0010 0000 & 0001 1111 = 0000 0000 循环4次
			mask &= mask - 1u;
		}
	}

	template<bool IsGraphicsRootSignature>
	void GraphicsCommandExecuter::rebindShaderResources()
	{
		if constexpr (IsGraphicsRootSignature)
		{
			rebindConstantResources<D3D12Core::ShaderType::VERTEX>();

			rebindConstantResources<D3D12Core::ShaderType::HULL>();

			rebindConstantResources<D3D12Core::ShaderType::DOMAIN>();

			rebindConstantResources<D3D12Core::ShaderType::GEOMETRY>();

			rebindConstantResources<D3D12Core::ShaderType::PIXEL>();

			rebindConstantResources<D3D12Core::ShaderType::AMPLIFICATION>();

			rebindConstantResources<D3D12Core::ShaderType::MESH>();
		}
		else
		{
			rebindConstantResources<D3D12Core::ShaderType::COMPUTE>();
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
		}
	}

}

#endif // _GEAR_CORE_GRAPHICSCOMMANDEXECUTER_H_
