#include <Gear/Core/GraphicsCommand/GraphicsCommandExecuter.h>

#include <Gear/Core/D3D12Core/RenderStatePool.h>

#include <Gear/Core/GlobalDescriptorHeap.h>

#include <Gear/Core/RenderEngine.h>

#include <Gear/Core/Graphics.h>

#include <Gear/Core/TOPOLOGY.h>

#include <Gear/Utils/Math.h>

namespace Gear::Core
{
	using ShaderBindingInfo = D3D12Resource::ShaderBindingInfo;

	static constexpr D3D12_PRIMITIVE_TOPOLOGY_TYPE getPrimitiveTopologyType(
		const D3D_PRIMITIVE_TOPOLOGY topology)
	{
		switch (topology)
		{
		case TOPOLOGY::POINTLIST:
			return TOPOLOGY::TYPE::POINT;
		case TOPOLOGY::LINELIST:
		case TOPOLOGY::LINESTRIP:
		case TOPOLOGY::LINELISTADJ:
		case TOPOLOGY::LINESTRIPADJ:
			return TOPOLOGY::TYPE::LINE;
		case TOPOLOGY::TRIANGLELIST:
		case TOPOLOGY::TRIANGLESTRIP:
		case TOPOLOGY::TRIANGLEFAN:
		case TOPOLOGY::TRIANGLELISTADJ:
		case TOPOLOGY::TRIANGLESTRIPADJ:
			return TOPOLOGY::TYPE::TRIANGLE;
		case TOPOLOGY::PATCH1CONTROL:
		case TOPOLOGY::PATCH2CONTROL:
		case TOPOLOGY::PATCH3CONTROL:
		case TOPOLOGY::PATCH4CONTROL:
		case TOPOLOGY::PATCH5CONTROL:
		case TOPOLOGY::PATCH6CONTROL:
		case TOPOLOGY::PATCH7CONTROL:
		case TOPOLOGY::PATCH8CONTROL:
		case TOPOLOGY::PATCH9CONTROL:
		case TOPOLOGY::PATCH10CONTROL:
		case TOPOLOGY::PATCH11CONTROL:
		case TOPOLOGY::PATCH12CONTROL:
		case TOPOLOGY::PATCH13CONTROL:
		case TOPOLOGY::PATCH14CONTROL:
		case TOPOLOGY::PATCH15CONTROL:
		case TOPOLOGY::PATCH16CONTROL:
		case TOPOLOGY::PATCH17CONTROL:
		case TOPOLOGY::PATCH18CONTROL:
		case TOPOLOGY::PATCH19CONTROL:
		case TOPOLOGY::PATCH20CONTROL:
		case TOPOLOGY::PATCH21CONTROL:
		case TOPOLOGY::PATCH22CONTROL:
		case TOPOLOGY::PATCH23CONTROL:
		case TOPOLOGY::PATCH24CONTROL:
		case TOPOLOGY::PATCH25CONTROL:
		case TOPOLOGY::PATCH26CONTROL:
		case TOPOLOGY::PATCH27CONTROL:
		case TOPOLOGY::PATCH28CONTROL:
		case TOPOLOGY::PATCH29CONTROL:
		case TOPOLOGY::PATCH30CONTROL:
		case TOPOLOGY::PATCH31CONTROL:
		case TOPOLOGY::PATCH32CONTROL:
			return TOPOLOGY::TYPE::PATCH;
		default:
			return TOPOLOGY::TYPE::UNDEFINED;
		}
	}

	static constexpr uint64_t primitiveTopologyTypeTableLength = 128;

	static constexpr std::array<D3D12_PRIMITIVE_TOPOLOGY_TYPE, primitiveTopologyTypeTableLength>
		primitiveTopologyTypeTable = []() constexpr
	{
		std::array<D3D12_PRIMITIVE_TOPOLOGY_TYPE, primitiveTopologyTypeTableLength> table;

		for (uint32_t i = 0; i < primitiveTopologyTypeTableLength; i++)
		{
			table[i] = getPrimitiveTopologyType(static_cast<D3D12_PRIMITIVE_TOPOLOGY>(i));
		}

		return table;
	}();

	static constexpr bool isSameViewport(const D3D12_VIEWPORT& lhs, const D3D12_VIEWPORT& rhs)
	{
		return lhs.TopLeftX == rhs.TopLeftX && lhs.TopLeftY == rhs.TopLeftY && lhs.Width == rhs.Width &&
		       lhs.Height == rhs.Height && lhs.MinDepth == rhs.MinDepth && lhs.MaxDepth == rhs.MaxDepth;
	}

	static constexpr bool isSameScissorRect(const D3D12_RECT& lhs, const D3D12_RECT& rhs)
	{
		return lhs.left == rhs.left && lhs.top == rhs.top && lhs.right == rhs.right &&
		       lhs.bottom == rhs.bottom;
	}

	GraphicsCommandExecuter::GraphicsCommandExecuter() :
		commandList(makeUnique<D3D12Core::GraphicsCommandList>()),
		switchGraphicsPipelineState(false),
		cachedRenderTargetFormatsPtrOffset(0ull),
		cachedRenderTargetResourcesPtrOffset(UINT64_MAX),
		cachedNumRenderTargets(0u),
		cachedDepthStencilFormat(FMT::UNKNOWN),
		cachedSampleCount(1u),
		cachedSampleQuality(0u),
		cachedPrimitiveTopologyType(D3D12_PRIMITIVE_TOPOLOGY_TYPE_UNDEFINED),
		blendStateOverride(D3D12Core::INVALID_STATE_ID),
		rasterizerStateOverride(D3D12Core::INVALID_STATE_ID),
		depthStencilStateOverride(D3D12Core::INVALID_STATE_ID)
	{
		for (uint32_t i = 0; i < static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT); i++)
		{
			rootConstantResources[i].setSubsetPredicate(
				rootConstantUAVSubsetIndex,
				[](const Resource::ShaderResourceDesc::TransitionDesc& desc)
			{
				return desc.state == Resource::ShaderResourceDesc::TransitionDesc::UAV;
			});
		}

		resetTrackedStates();
	}

	void GraphicsCommandExecuter::updateResource(const Resource::BufferUpdateDesc& updateDesc) const
	{
		commandList->trackAndSetResourceState(updateDesc.resources.buffer, D3D12_RESOURCE_STATE_COPY_DEST);

		commandList->flushResourceBarriers();

		commandList->copyBufferRegion(updateDesc.resources.buffer,
		                              updateDesc.dstOffset,
		                              updateDesc.resources.uploadHeap,
		                              updateDesc.srcOffset,
		                              updateDesc.numBytes);
	}

	void GraphicsCommandExecuter::updateResource(const Resource::TextureUpdateDesc& updateDesc) const
	{
		commandList->trackAndSetResourceState(updateDesc.resources.texture,
		                                      D3D12Resource::D3D12_TRANSITION_ALL_MIPLEVELS,
		                                      D3D12_RESOURCE_STATE_COPY_DEST);

		commandList->flushResourceBarriers();

		for (uint32_t i = 0; i < static_cast<uint32_t>(updateDesc.layouts.size()); i++)
		{
			const CD3DX12_TEXTURE_COPY_LOCATION dst(updateDesc.resources.texture->getResource(),
			                                        i + updateDesc.firstSubresource);

			const CD3DX12_TEXTURE_COPY_LOCATION src(updateDesc.resources.uploadHeap->getResource(),
			                                        updateDesc.layouts[i]);

			commandList->copyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
		}
	}

	void GraphicsCommandExecuter::setPipelineState(D3D12Core::GraphicsState& graphicsPipelineState)
	{
		const bool hadStateOverrides = blendStateOverride != D3D12Core::INVALID_STATE_ID ||
		                               rasterizerStateOverride != D3D12Core::INVALID_STATE_ID ||
		                               depthStencilStateOverride != D3D12Core::INVALID_STATE_ID;

		blendStateOverride = D3D12Core::INVALID_STATE_ID;

		rasterizerStateOverride = D3D12Core::INVALID_STATE_ID;

		depthStencilStateOverride = D3D12Core::INVALID_STATE_ID;

		//从计算管线切回图形管线时，之前保留的窗口状态登记要重新生效
		const bool fromCompute = computeState != nullptr;

		computeState = nullptr;

		if (graphicsState != &graphicsPipelineState)
		{
			switchGraphicsPipelineState = true;

			//因为一般同一时间只会使用一种管线状态且不论使用哪种新的管线状态都意味着新的开始
			//因此图形与计算两侧登记的着色器资源都要失效
			resetRootResources();

			if (fromCompute)
			{
				//必须在 resetRootResources 之后恢复，此时计算管线绑定的根资源已全部失效
				restoreWindowStates();
			}

			graphicsState = &graphicsPipelineState;

			if (!setGraphicsRootSignature(graphicsState->getRootSignature()))
			{
				//根签名没变，但新 pass 不应该继承上一条 pass 绑定的根常量缓冲
				//先记录这些根参数，draw 前用户确实没重设才置 0
				pendingResetGraphicsRootCBVMask |= graphicsRootParameterCache.getMask();
			}
		}
		else if (hadStateOverrides)
		{
			//重新绑定同一个管线状态时也要恢复它自己的默认三态
			switchGraphicsPipelineState = true;
		}
	}

	void GraphicsCommandExecuter::setPipelineState(D3D12Core::ComputeState& computePipelineState)
	{
		blendStateOverride = D3D12Core::INVALID_STATE_ID;

		rasterizerStateOverride = D3D12Core::INVALID_STATE_ID;

		depthStencilStateOverride = D3D12Core::INVALID_STATE_ID;

		graphicsState = nullptr;

		if (computeState != &computePipelineState)
		{
			//因为一般同一时间只会使用一种管线状态且不论使用哪种新的管线状态都意味着新的开始
			//因此图形与计算两侧登记的着色器资源都要失效
			resetRootResources();

			//只有切换到计算管线时才重置窗口状态
			if (!computeState)
			{
				//计算管线不经过 IA 与 OM 阶段，之前图形 pass 绑定的窗口状态登记全部失效
				//窗口状态要保留，切回图形管线时按这些登记恢复
				resetWindowStates(false);
			}

			computeState = &computePipelineState;

			if (!setComputeRootSignature(computeState->getRootSignature()))
			{
				//根签名没变，但新 pass 不应该继承上一条 pass 绑定的根常量缓冲
				//先记录这些根参数，dispatch 前用户确实没重设才置 0
				pendingResetComputeRootCBVMask |= computeRootParameterCache.getMask();
			}

			setPipelineState(computeState->getPipelineState());
		}
	}

	void GraphicsCommandExecuter::setBlendState(const uint32_t blendStateId)
	{
		if (blendStateOverride == blendStateId)
		{
			return;
		}

		blendStateOverride = blendStateId;

		if (graphicsState)
		{
			switchGraphicsPipelineState = true;
		}
	}

	void GraphicsCommandExecuter::setRasterizerState(const uint32_t rasterizerStateId)
	{
		if (rasterizerStateOverride == rasterizerStateId)
		{
			return;
		}

		rasterizerStateOverride = rasterizerStateId;

		if (graphicsState)
		{
			switchGraphicsPipelineState = true;
		}
	}

	void GraphicsCommandExecuter::setDepthStencilState(const uint32_t depthStencilStateId)
	{
		if (depthStencilStateOverride == depthStencilStateId)
		{
			return;
		}

		depthStencilStateOverride = depthStencilStateId;

		if (graphicsState)
		{
			switchGraphicsPipelineState = true;
		}
	}

	void GraphicsCommandExecuter::setRenderTargets(const uint64_t renderTargetDescsPtrOffset,
	                                               const uint64_t renderTargetHandlesPtrOffset,
	                                               const uint64_t renderTargetFormatsPtrOffset,
	                                               const uint32_t numRenderTargets,
	                                               const Resource::DepthStencilDesc& depthStencil)
	{
		switchGraphicsPipelineState = true;

		//解绑旧集合中的全部渲染目标并排空
		if (cachedRenderTargetResourcesPtrOffset != UINT64_MAX)
		{
			const uint64_t oldDescsPtrOffset = cachedRenderTargetResourcesPtrOffset;

			for (uint32_t i = 0; i < cachedNumRenderTargets; i++)
			{
				const Resource::RenderTargetDesc::TransitionDesc& oldDesc =
					renderTargetDescs[oldDescsPtrOffset + i];

				if (oldDesc.texture)
				{
					oldDesc.texture->getMipBindingInfo(oldDesc.mipSlice).unbindFromRenderTarget();
				}
			}
		}

		cachedRenderTargetFormatsPtrOffset = renderTargetFormatsPtrOffset;

		cachedNumRenderTargets = numRenderTargets;

		cachedRenderTargetResourcesPtrOffset = renderTargetDescsPtrOffset;

		uint32_t sampleCount = 1u;

		uint32_t sampleQuality = 0u;

		bool hasSampleDesc = false;

		//绑定新集合中的渲染目标
		for (uint32_t i = 0; i < numRenderTargets; i++)
		{
			const Resource::RenderTargetDesc::TransitionDesc& desc =
				renderTargetDescs[renderTargetDescsPtrOffset + i];

			if (desc.texture == nullptr)
			{
				continue;
			}

			if (!hasSampleDesc)
			{
				sampleCount = desc.texture->getSampleCount();
				sampleQuality = desc.texture->getSampleQuality();
				hasSampleDesc = true;
			}
			else if (desc.texture->getSampleCount() != sampleCount ||
			         desc.texture->getSampleQuality() != sampleQuality)
			{
				THROWLOG(LOGERROR() << "同一个PASS的多个渲染目标采样数和采样质量必须一致！");
			}

			bindWindowState(desc, i);
		}

		//解绑当前绑定的深度模板缓冲
		if (!depthStencilResource.empty())
		{
			const Resource::DepthStencilDesc::TransitionDesc& oldDesc = depthStencilResource[0];

			if (oldDesc.texture)
			{
				oldDesc.texture->getMipBindingInfo(oldDesc.mipSlice).unbindFromDepthStencil();
			}
		}

		depthStencilResource.clear();

		//绑定新的深度模板缓冲
		if (depthStencil.transitionDesc.texture)
		{
			const uint32_t depthSampleCount = depthStencil.transitionDesc.texture->getSampleCount();

			const uint32_t depthSampleQuality = depthStencil.transitionDesc.texture->getSampleQuality();

			if (hasSampleDesc)
			{
				if (depthSampleCount != sampleCount || depthSampleQuality != sampleQuality)
				{
					THROWLOG(LOGERROR() << "深度模板缓冲的采样数和采样质量必须与渲染目标一致！");
				}
			}
			else
			{
				sampleCount = depthSampleCount;
				sampleQuality = depthSampleQuality;
				hasSampleDesc = true;
			}

			bindWindowState(depthStencil.transitionDesc);

			depthStencilResource.set(0, depthStencil.transitionDesc);
		}

		cachedSampleCount = sampleCount;

		cachedSampleQuality = sampleQuality;

		if (numRenderTargets)
		{
			if (depthStencil.transitionDesc.texture)
			{
				cachedDepthStencilFormat = depthStencil.dsvFormat;

				commandList->setRenderTargets(static_cast<uint32_t>(cachedNumRenderTargets),
				                              renderTargetHandles.data() + renderTargetHandlesPtrOffset,
				                              FALSE,
				                              &(depthStencil.dsvHandle));
			}
			else
			{
				cachedDepthStencilFormat = FMT::UNKNOWN;

				commandList->setRenderTargets(static_cast<uint32_t>(cachedNumRenderTargets),
				                              renderTargetHandles.data() + renderTargetHandlesPtrOffset,
				                              FALSE,
				                              nullptr);
			}
		}
		else
		{
			if (depthStencil.transitionDesc.texture == nullptr)
			{
				THROWLOG(LOGERROR() << "无法绑定空的深度模板缓冲");
			}

			switchGraphicsPipelineState = true;

			cachedDepthStencilFormat = depthStencil.dsvFormat;

			commandList->setRenderTargets(0, nullptr, FALSE, &depthStencil.dsvHandle);
		}
	}

	void GraphicsCommandExecuter::setDefRenderTarget(const uint64_t renderTargetFormatsPtrOffset)
	{
		//默认渲染目标不经过 RTV 描述，解绑旧的渲染目标即可
		if (cachedRenderTargetResourcesPtrOffset != UINT64_MAX)
		{
			const uint64_t oldDescsPtrOffset = cachedRenderTargetResourcesPtrOffset;

			for (uint32_t i = 0; i < cachedNumRenderTargets; i++)
			{
				const Resource::RenderTargetDesc::TransitionDesc& oldDesc =
					renderTargetDescs[oldDescsPtrOffset + i];

				if (oldDesc.texture)
				{
					oldDesc.texture->getMipBindingInfo(oldDesc.mipSlice).unbindFromRenderTarget();
				}
			}

			cachedRenderTargetResourcesPtrOffset = UINT64_MAX;
		}

		//默认渲染目标不携带深度模板缓冲，解绑当前绑定的深度模板缓冲
		if (!depthStencilResource.empty())
		{
			const Resource::DepthStencilDesc::TransitionDesc& oldDesc = depthStencilResource[0];

			if (oldDesc.texture)
			{
				oldDesc.texture->getMipBindingInfo(oldDesc.mipSlice).unbindFromDepthStencil();
			}

			depthStencilResource.clear();
		}

		commandList->setDefRenderTarget();

		switchGraphicsPipelineState = true;

		cachedRenderTargetFormatsPtrOffset = renderTargetFormatsPtrOffset;

		cachedNumRenderTargets = 1;

		cachedDepthStencilFormat = FMT::UNKNOWN;

		cachedSampleCount = 1u;

		cachedSampleQuality = 0u;
	}

	void GraphicsCommandExecuter::clearDefRenderTarget(const float clearValue[4]) const
	{
		commandList->clearDefRenderTarget(clearValue);
	}

	void GraphicsCommandExecuter::clearRenderTarget(const ClearRenderTargetDesc& desc)
	{
		pendingRenderTargetClears.push_back(desc);
	}

	void GraphicsCommandExecuter::clearDepthStencil(const ClearDepthStencilDesc& desc)
	{
		pendingDepthClears.push_back(desc);
	}

	void GraphicsCommandExecuter::setVertexBuffers(const uint64_t vertexBufferDescsPtrOffset,
	                                               const uint64_t vertexBufferViewsPtrOffset,
	                                               const uint32_t numVertexBuffers,
	                                               const uint32_t startSlot)
	{
		for (uint32_t i = 0; i < numVertexBuffers; i++)
		{
			const uint32_t slot = startSlot + i;

			const uint32_t bit = 1u << slot;

			//用户重设了该槽位，不需要在 draw 前解绑
			pendingResetVertexBufferMask &= ~bit;

			const Resource::VertexBufferDesc::TransitionDesc& desc =
				vertexBufferDescs[vertexBufferDescsPtrOffset + i];

			D3D12Resource::Buffer* const buffer = desc.buffer;

			D3D12Resource::Buffer* const oldBuffer =
				vertexBufferResources.contains(slot) ? vertexBufferResources[slot].buffer : nullptr;

			if (buffer != oldBuffer)
			{
				//旧顶点缓冲在该槽位上的登记作废
				if (oldBuffer)
				{
					oldBuffer->getBindingInfo().unbindFromVertexBuffer(slot);
				}

				vertexBufferResources.erase(slot);

				if (buffer)
				{
					bindWindowState(desc, slot);

					vertexBufferResources.set(slot, desc);
				}
			}
		}

		commandList->setVertexBuffers(
			startSlot, numVertexBuffers, vertexBufferViews.data() + vertexBufferViewsPtrOffset);
	}

	void GraphicsCommandExecuter::setIndexBuffer(const Resource::IndexBufferDesc& indexBuffer)
	{
		//用户重设了索引缓冲，不需要在 draw 前解绑
		pendingResetIndexBuffer = false;

		D3D12Resource::Buffer* const buffer = indexBuffer.transitionDesc.buffer;

		D3D12Resource::Buffer* const oldBuffer =
			indexBufferResource.empty() ? nullptr : indexBufferResource[0].buffer;

		if (buffer != oldBuffer)
		{
			if (oldBuffer)
			{
				oldBuffer->getBindingInfo().resetCurrentUsage();
			}

			indexBufferResource.clear();

			if (buffer)
			{
				bindWindowState(indexBuffer.transitionDesc);

				indexBufferResource.set(0, indexBuffer.transitionDesc);
			}
		}

		commandList->setIndexBuffer(&indexBuffer.ibv);
	}

	void GraphicsCommandExecuter::setPrimitiveTopology(const D3D12_PRIMITIVE_TOPOLOGY topology)
	{
		if (primitiveTopology != topology)
		{
			primitiveTopology = topology;

			cachedPrimitiveTopologyType = primitiveTopologyTypeTable[topology];

			switchGraphicsPipelineState = true;

			commandList->setPrimitiveTopology(primitiveTopology);
		}
	}

	void GraphicsCommandExecuter::setViewports(const uint64_t viewportsPtrOffset, const uint32_t numViewports)
	{
		if (viewportsPtrOffset > viewports.size() || numViewports > viewports.size() - viewportsPtrOffset)
		{
#ifdef _DEBUG
			LOGWARNING() << "侦测到视口缓存的偏移或数量越界，已跳过本次视口设置";
#endif

			return;
		}

		const D3D12_VIEWPORT* const pViewports = viewports.data() + viewportsPtrOffset;

		bool same = cachedViewportsPtrOffset != UINT64_MAX && cachedNumViewports == numViewports &&
		            cachedViewportsPtrOffset <= viewports.size() &&
		            cachedNumViewports <= viewports.size() - cachedViewportsPtrOffset;

		if (same)
		{
			const D3D12_VIEWPORT* const pCachedViewports = viewports.data() + cachedViewportsPtrOffset;

			for (uint32_t i = 0; i < numViewports; i++)
			{
				if (!isSameViewport(pCachedViewports[i], pViewports[i]))
				{
					same = false;

					break;
				}
			}
		}

		if (!same)
		{
			commandList->setViewports(numViewports, pViewports);

			cachedViewportsPtrOffset = viewportsPtrOffset;

			cachedNumViewports = numViewports;
		}
	}

	void GraphicsCommandExecuter::setScissorRects(const uint64_t scissorRectsPtrOffset,
	                                              const uint32_t numScissorRects)
	{
		if (scissorRectsPtrOffset > scissorRects.size() ||
		    numScissorRects > scissorRects.size() - scissorRectsPtrOffset)
		{
#ifdef _DEBUG
			LOGWARNING() << "侦测到剪刀矩形缓存的偏移或数量越界，已跳过本次剪刀矩形设置";
#endif

			return;
		}

		const D3D12_RECT* const pScissorRects = scissorRects.data() + scissorRectsPtrOffset;

		bool same = cachedScissorRectsPtrOffset != UINT64_MAX && cachedNumScissorRects == numScissorRects &&
		            cachedScissorRectsPtrOffset <= scissorRects.size() &&
		            cachedNumScissorRects <= scissorRects.size() - cachedScissorRectsPtrOffset;

		if (same)
		{
			const D3D12_RECT* const pCachedScissorRects = scissorRects.data() + cachedScissorRectsPtrOffset;

			for (uint32_t i = 0; i < numScissorRects; i++)
			{
				if (!isSameScissorRect(pCachedScissorRects[i], pScissorRects[i]))
				{
					same = false;

					break;
				}
			}
		}

		if (!same)
		{
			commandList->setScissorRects(numScissorRects, pScissorRects);

			cachedScissorRectsPtrOffset = scissorRectsPtrOffset;

			cachedNumScissorRects = numScissorRects;
		}
	}

	void GraphicsCommandExecuter::draw(const uint32_t vertexCountPerInstance,
	                                   const uint32_t instanceCount,
	                                   const uint32_t startVertexLocation,
	                                   const uint32_t startInstanceLocation)
	{
		prepareDrawCallResources();

		commandList->drawInstanced(
			vertexCountPerInstance, instanceCount, startVertexLocation, startInstanceLocation);
	}

	void GraphicsCommandExecuter::drawIndexed(const uint32_t indexCountPerInstance,
	                                          const uint32_t instanceCount,
	                                          const uint32_t startIndexLocation,
	                                          const int32_t baseVertexLocation,
	                                          const uint32_t startInstanceLocation)
	{
		prepareDrawCallResources();

		commandList->drawIndexedInstanced(indexCountPerInstance,
		                                  instanceCount,
		                                  startIndexLocation,
		                                  baseVertexLocation,
		                                  startInstanceLocation);
	}

	void GraphicsCommandExecuter::dispatchGrp(const uint32_t threadGroupCountX,
	                                          const uint32_t threadGroupCountY,
	                                          const uint32_t threadGroupCountZ)
	{
		prepareDispatchCallResources();

		commandList->dispatch(threadGroupCountX, threadGroupCountY, threadGroupCountZ);
	}

	void GraphicsCommandExecuter::dispatchDim(const uint32_t dispatchThreadCountX,
	                                          const uint32_t dispatchThreadCountY,
	                                          const uint32_t dispatchThreadCountZ)
	{
		prepareDispatchCallResources();

		const DirectX::XMUINT3 groupDimension =
			computeState->getPipelineStateData().computeData.groupDimension;

		commandList->dispatch(Utils::Math::divCeil(dispatchThreadCountX, groupDimension.x),
		                      Utils::Math::divCeil(dispatchThreadCountY, groupDimension.y),
		                      Utils::Math::divCeil(dispatchThreadCountZ, groupDimension.z));
	}

	void GraphicsCommandExecuter::clearUnorderedAccess(const ClearUnorderedAccessDesc& desc)
	{
		pendingUnorderedAccessClears.push_back(desc);
	}

	void GraphicsCommandExecuter::executeUnorderedAccessClear(const ClearUnorderedAccessDesc& clear)
	{
		if (clear.isFloat)
		{
			commandList->clearUnorderedAccessFloat(clear.desc.viewGPUHandle,
			                                       clear.desc.viewCPUHandle,
			                                       clear.desc.resource,
			                                       clear.floatValues,
			                                       0,
			                                       nullptr);
		}
		else
		{
			commandList->clearUnorderedAccessUint(clear.desc.viewGPUHandle,
			                                      clear.desc.viewCPUHandle,
			                                      clear.desc.resource,
			                                      clear.uintValues,
			                                      0,
			                                      nullptr);
		}
	}

	void GraphicsCommandExecuter::begin()
	{
		commandList->open();

		commandList->setDescriptorHeap(GlobalDescriptorHeap::getResourceHeap()->get(),
		                               GlobalDescriptorHeap::getSamplerHeap()->get());

		//计算管线期间设置窗口状态也会置位，但计算管线不经过 draw，只在非计算管线时报错
		if (switchGraphicsPipelineState && computeState == nullptr)
		{
			THROWLOG(LOGERROR() << COLORIZEVAR(switchGraphicsPipelineState)
			                    << "为真，是否未调用 draw/drawIndexed ？");
		}

		if (bufferBindingInfos.size())
		{
			THROWLOG(LOGERROR() << COLORIZEVAR(bufferBindingInfos)
			                    << "非空，是否未调用 draw/drawIndexed/dispatch ？");
		}

		if (textureBindingInfos.size())
		{
			THROWLOG(LOGERROR() << COLORIZEVAR(textureBindingInfos)
			                    << "非空，是否未调用 draw/drawIndexed/dispatch ？");
		}

		switchGraphicsPipelineState = false;

		cachedRenderTargetFormatsPtrOffset = 0ull;

		cachedRenderTargetResourcesPtrOffset = UINT64_MAX;

		cachedNumRenderTargets = 0u;

		cachedDepthStencilFormat = FMT::UNKNOWN;

		cachedSampleCount = 1u;

		cachedSampleQuality = 0u;

		cachedPrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_UNDEFINED;

		pendingRenderTargetClears.clear();

		pendingDepthClears.clear();

		pendingUnorderedAccessClears.clear();

		renderTargetClearsAfterBarrier.clear();

		depthStencilClearsAfterBarrier.clear();

		unorderedAccessClearsAfterBarrier.clear();

		renderTargetClearsNeedTempState.clear();

		depthStencilClearsNeedTempState.clear();

		unorderedAccessClearsNeedTempState.clear();

		renderTargetHandles.clear();

		renderTargetFormats.clear();

		vertexBufferViews.clear();

		viewports.clear();

		scissorRects.clear();

		for (uint32_t i = 0; i < static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT); i++)
		{
			shaderConstants[i].clear();

			shaderResourceDescs[i].clear();
		}

		renderTargetDescs.clear();

		vertexBufferDescs.clear();
	}

	void GraphicsCommandExecuter::end()
	{
		//帧结束时先重置所有追踪状态，使帧尾残留的清理请求都以
		//currentUsage == NONE 且 targetUsage == NONE 进入清理路径
		resetTrackedStates();

		if (!pendingRenderTargetClears.empty() || !pendingDepthClears.empty() ||
		    !pendingUnorderedAccessClears.empty())
		{
			//帧尾没有后续 draw/dispatch，走独立的 clear-only 路径：
			//所有资源 usage 均为 NONE，filterPendingClears 会为各清理设置好目标资源状态
			//并放入 afterBarrier 列表，随后统一插入屏障并执行清理。
			filterPendingClears();

#ifdef _DEBUG
			if (!renderTargetClearsNeedTempState.empty() || !depthStencilClearsNeedTempState.empty() ||
			    !unorderedAccessClearsNeedTempState.empty())
			{
				LOGWARNING() << "侦测到帧尾清理请求需要临时状态清理，可能资源绑定状态未被正确重置，"
								"这些清理请求将被跳过";
			}
#endif

			commandList->flushResourceBarriers();

			executePendingClears();
		}
	}

	void GraphicsCommandExecuter::resetTrackedStates()
	{
		resetPipelineState();

		resetTrackedGraphicsStates();

		resetTrackedComputeStates();

		resetWindowStates(true);

		resetRootResources();
	}

	void GraphicsCommandExecuter::resetThirdPartyStates()
	{
		//第三方 API 可能已经直接改动了 D3D12 的窗口绑定，而 resetTrackedStates 会清空容器与 pending 标志
		//因此先记录之前仍可能留在 D3D12 上的绑定，重置后再登记为待解绑任务，避免用户未重新绑定时误用残留绑定
		const bool hasIndexBuffer = !indexBufferResource.empty() || pendingResetIndexBuffer;

		const uint32_t oldVertexBufferMask = vertexBufferResources.getMask() | pendingResetVertexBufferMask;

		//第三方 API 直接改动了 D3D12 状态，这里只清理状态机的 pending 登记，不需要提交资源状态转变
		for (D3D12Resource::ShaderBindingInfo* const bindingInfo : checkBindingInfos)
		{
			bindingInfo->checkAnyBinding();
		}

		checkBindingInfos.clear();

		for (const BufferBindingInfo& binding : bufferBindingInfos)
		{
			binding.bindingInfo->update();
		}

		bufferBindingInfos.clear();

		for (const TextureBindingInfo& binding : textureBindingInfos)
		{
			binding.bindingInfo->update();
		}

		textureBindingInfos.clear();

		//不需要清 dirtyBufferBindingInfos/dirtyTextureBindingInfos
		//第三方 API 后用户一定会调用 setPipelineState，届时 resetRootResources 会清掉它们

		resetTrackedStates();

		pendingResetIndexBuffer = hasIndexBuffer;

		pendingResetVertexBufferMask = oldVertexBufferMask;
	}

	D3D12Core::GraphicsCommandList* GraphicsCommandExecuter::getCommandList() const
	{
		return commandList.get();
	}

	uint64_t GraphicsCommandExecuter::getRenderTargetHandlesWriteLocation() const
	{
		return renderTargetHandles.size();
	}

	uint64_t GraphicsCommandExecuter::getRenderTargetFormatsWriteLocation() const
	{
		return renderTargetFormats.size();
	}

	uint64_t GraphicsCommandExecuter::getVertexBufferViewsWriteLocation() const
	{
		return vertexBufferViews.size();
	}

	uint64_t GraphicsCommandExecuter::getViewportsWriteLocation() const
	{
		return viewports.size();
	}

	uint64_t GraphicsCommandExecuter::getScissorRectsWriteLocation() const
	{
		return scissorRects.size();
	}

	uint64_t GraphicsCommandExecuter::getShaderConstantsWriteLocation(
		const D3D12Core::ShaderType shaderType) const
	{
		return shaderConstants[static_cast<uint32_t>(shaderType)].size();
	}

	uint64_t GraphicsCommandExecuter::getShaderResourceDescsWriteLocation(
		const D3D12Core::ShaderType shaderType) const
	{
		return shaderResourceDescs[static_cast<uint32_t>(shaderType)].size();
	}

	uint64_t GraphicsCommandExecuter::getRenderTargetDescsWriteLocation() const
	{
		return renderTargetDescs.size();
	}

	uint64_t GraphicsCommandExecuter::getVertexBufferDescsWriteLocation() const
	{
		return vertexBufferDescs.size();
	}

	void GraphicsCommandExecuter::pushRenderTargetHandle(const D3D12_CPU_DESCRIPTOR_HANDLE handle)
	{
		renderTargetHandles.push_back(handle);
	}

	void GraphicsCommandExecuter::pushRenderTargetFormat(const DXGI_FORMAT format)
	{
		renderTargetFormats.push_back(format);
	}

	void GraphicsCommandExecuter::pushVertexBufferView(const D3D12_VERTEX_BUFFER_VIEW& view)
	{
		vertexBufferViews.push_back(view);
	}

	void GraphicsCommandExecuter::pushViewports(const D3D12_VIEWPORT* const srcBegin, const uint32_t count)
	{
		viewports.insert(viewports.end(), srcBegin, srcBegin + count);
	}

	void GraphicsCommandExecuter::pushScissorRects(const D3D12_RECT* const srcBegin, const uint32_t count)
	{
		scissorRects.insert(scissorRects.end(), srcBegin, srcBegin + count);
	}

	void GraphicsCommandExecuter::pushShaderConstants(const D3D12Core::ShaderType shaderType,
	                                                  const uint32_t* const srcBegin,
	                                                  const uint32_t count)
	{
		shaderConstants[static_cast<uint32_t>(shaderType)].insert(
			shaderConstants[static_cast<uint32_t>(shaderType)].end(), srcBegin, srcBegin + count);
	}

	void GraphicsCommandExecuter::pushShaderResourceDescs(
		const D3D12Core::ShaderType shaderType,
		const Resource::ShaderResourceDesc::TransitionDesc* const srcBegin,
		const uint32_t count)
	{
		shaderResourceDescs[static_cast<uint32_t>(shaderType)].insert(
			shaderResourceDescs[static_cast<uint32_t>(shaderType)].end(), srcBegin, srcBegin + count);
	}

	void GraphicsCommandExecuter::pushRenderTargetDesc(const Resource::RenderTargetDesc& desc)
	{
		renderTargetDescs.push_back(desc.transitionDesc);
	}

	void GraphicsCommandExecuter::pushVertexBufferDesc(const Resource::VertexBufferDesc& desc)
	{
		vertexBufferDescs.push_back(desc.transitionDesc);
	}

	void GraphicsCommandExecuter::resetPipelineState()
	{
		currentPipelineState = nullptr;
	}

	void GraphicsCommandExecuter::resetTrackedGraphicsStates()
	{
		graphicsState = nullptr;

		blendStateOverride = D3D12Core::INVALID_STATE_ID;

		rasterizerStateOverride = D3D12Core::INVALID_STATE_ID;

		depthStencilStateOverride = D3D12Core::INVALID_STATE_ID;

		resetGraphicsRootSignature();

		resetPrimitiveTopology();

		resetViewports();

		resetScissorRects();
	}

	void GraphicsCommandExecuter::resetTrackedComputeStates()
	{
		computeState = nullptr;

		resetComputeRootSignature();
	}

	void GraphicsCommandExecuter::setPipelineState(ID3D12PipelineState* const pipelineState)
	{
		if (currentPipelineState != pipelineState)
		{
			currentPipelineState = pipelineState;

			commandList->setPipelineState(currentPipelineState);
		}
	}

	void GraphicsCommandExecuter::resetBufferBindingInfo(D3D12Resource::Buffer* const buffer)
	{
		if (buffer == nullptr)
		{
			return;
		}

		D3D12Resource::Buffer* const peerBuffer = buffer->getPeer();

		//所有登记都要作废了，同伴关系也得解除，否则会残留到下一次绑定
		if (peerBuffer)
		{
			peerBuffer->setPeer(nullptr);

			buffer->setPeer(nullptr);
		}

		buffer->getBindingInfo().reset();
	}

	void GraphicsCommandExecuter::resetTextureBindingInfo(D3D12Resource::Texture* const texture,
	                                                      const uint32_t mipSlice)
	{
		if (texture == nullptr)
		{
			return;
		}

		if (mipSlice == D3D12Resource::D3D12_TRANSITION_ALL_MIPLEVELS)
		{
			//miplevel 为 1 时，texture 退化为只持有一个 allBindingInfo
			if (texture->getMipLevels() > 1)
			{
				for (uint32_t mip = 0; mip < texture->getMipLevels(); mip++)
				{
					texture->getMipBindingInfo(mip).reset();
				}
			}

			texture->getAllBindingInfo().reset();
		}
		else
		{
			texture->getMipBindingInfo(mipSlice).reset();
		}
	}

	void GraphicsCommandExecuter::resetResourceBindingInfo(
		const Resource::ShaderResourceDesc::TransitionDesc& desc)
	{
		if (desc.type == Resource::ShaderResourceDesc::TransitionDesc::TEXTURE)
		{
			resetTextureBindingInfo(desc.textureDesc.texture, desc.textureDesc.mipSlice);
		}
		else
		{
			resetBufferBindingInfo(desc.bufferDesc.buffer);

			resetBufferBindingInfo(desc.bufferDesc.counterBuffer);
		}
	}

	void GraphicsCommandExecuter::resetRootResources()
	{
		for (uint32_t shaderIndex = 0; shaderIndex < static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT);
		     shaderIndex++)
		{
			rootConstantResources[shaderIndex].forEach(
				[this](const uint32_t, const Resource::ShaderResourceDesc::TransitionDesc& desc)
			{
				resetResourceBindingInfo(desc);
			});

			rootConstantResources[shaderIndex].clear();
		}

		rootConstantBufferResources.forEach(
			[this](const uint32_t, const Resource::IndexTableDesc::TransitionDesc& indexTableDesc)
		{
			//根常量缓冲槽位上的 buffer：普通 CBV 或索引表的 CBuffer
			resetBufferBindingInfo(indexTableDesc.cbufferTransitionDesc.buffer);

			//索引表索引的资源
			if (indexTableDesc.resourceTransitionDescs && indexTableDesc.numResourceTransitionDescs)
			{
				const uint64_t numResourceDescs = *indexTableDesc.numResourceTransitionDescs;

				for (uint64_t descIndex = 0; descIndex < numResourceDescs; descIndex++)
				{
					resetResourceBindingInfo(indexTableDesc.resourceTransitionDescs[descIndex]);
				}
			}
		});

		rootConstantBufferResources.clear();

		//这些条目可能已经不在登记表里了，因此需要逐个检查是否还有绑定
		for (D3D12Resource::ShaderBindingInfo* const bindingInfo : checkBindingInfos)
		{
			bindingInfo->checkAnyBinding();
		}

		checkBindingInfos.clear();

		//这些资源当前仍绑定着，已被上面的遍历复位，清掉 dirty 标记后直接排空即可
		for (const BufferBindingInfo& binding : dirtyBufferBindingInfos)
		{
			binding.bindingInfo->clearDirtyMark();
		}

		dirtyBufferBindingInfos.clear();

		for (const TextureBindingInfo& binding : dirtyTextureBindingInfos)
		{
			binding.bindingInfo->clearDirtyMark();
		}

		dirtyTextureBindingInfos.clear();
	}

	void GraphicsCommandExecuter::restoreWindowStates()
	{
		//恢复索引缓冲
		if (!indexBufferResource.empty())
		{
			bindWindowState(indexBufferResource[0]);
		}

		//恢复顶点缓冲
		vertexBufferResources.forEach(
			[this](const uint32_t slot, const Resource::VertexBufferDesc::TransitionDesc& desc)
		{
			bindWindowState(desc, slot);
		});

		//恢复渲染目标
		if (cachedRenderTargetResourcesPtrOffset != UINT64_MAX)
		{
			const uint64_t descsPtrOffset = cachedRenderTargetResourcesPtrOffset;

			for (uint32_t i = 0; i < cachedNumRenderTargets; i++)
			{
				const Resource::RenderTargetDesc::TransitionDesc& desc =
					renderTargetDescs[descsPtrOffset + i];

				if (desc.texture)
				{
					bindWindowState(desc, i);
				}
			}
		}

		//恢复深度模板缓冲
		if (!depthStencilResource.empty())
		{
			bindWindowState(depthStencilResource[0]);
		}

		//恢复的窗口绑定要立即转正并恢复资源的状态
		//否则后续同批次解绑旧窗口状态时残留的 pending 登记会在 flush 时变成幽灵用法
		for (D3D12Resource::ShaderBindingInfo* const bindingInfo : checkBindingInfos)
		{
			bindingInfo->checkAnyBinding();
		}

		checkBindingInfos.clear();

		for (const BufferBindingInfo& binding : bufferBindingInfos)
		{
			binding.bindingInfo->update();

			//恢复的窗口用途不一定最终会被使用，先标记为待恢复状态
			//之后如果被改作它用会通过绑定列表转换，否则在 draw 前的窗口 dirty 队列中派发屏障
			//如果被解绑，checkAnyBinding 会把用途重置为 NONE，getRebindState 返回 UNKNOWN 不会派发屏障
			if (binding.bindingInfo->markDirty())
			{
				pushToDirtyList(binding);
			}
		}

		bufferBindingInfos.clear();

		for (const TextureBindingInfo& binding : textureBindingInfos)
		{
			binding.bindingInfo->update();

			if (binding.bindingInfo->markDirty())
			{
				pushToDirtyList(binding);
			}
		}

		textureBindingInfos.clear();
	}

	void GraphicsCommandExecuter::resetWindowStates(const bool flushStates)
	{
		if (!flushStates)
		{
			//这些绑定还没 flush 过，先把 pending 的目标用途转成当前用途
			//否则解绑后 targetUsage/inBindList 残留，恢复登记时不会再入列
			for (const BufferBindingInfo& binding : bufferBindingInfos)
			{
				binding.bindingInfo->update();
			}

			bufferBindingInfos.clear();

			for (const TextureBindingInfo& binding : textureBindingInfos)
			{
				binding.bindingInfo->update();
			}

			textureBindingInfos.clear();
		}

		//解除索引缓冲
		if (!indexBufferResource.empty())
		{
			indexBufferResource[0].buffer->getBindingInfo().resetCurrentUsage();
		}

		if (flushStates)
		{
			indexBufferResource.clear();

			pendingResetIndexBuffer = false;
		}

		//解除顶点缓冲
		vertexBufferResources.forEach(
			[this](const uint32_t slot, const Resource::VertexBufferDesc::TransitionDesc& desc)
		{
			if (D3D12Resource::Buffer* const buffer = desc.buffer)
			{
				buffer->getBindingInfo().unbindFromVertexBuffer(slot);
			}
		});

		if (flushStates)
		{
			vertexBufferResources.clear();

			pendingResetVertexBufferMask = 0u;
		}

		//解除渲染目标
		if (cachedRenderTargetResourcesPtrOffset != UINT64_MAX)
		{
			const uint64_t descsPtrOffset = cachedRenderTargetResourcesPtrOffset;

			for (uint32_t i = 0; i < cachedNumRenderTargets; i++)
			{
				const Resource::RenderTargetDesc::TransitionDesc& desc =
					renderTargetDescs[descsPtrOffset + i];

				if (desc.texture)
				{
					desc.texture->getMipBindingInfo(desc.mipSlice).unbindFromRenderTarget();
				}
			}

			if (flushStates)
			{
				cachedRenderTargetResourcesPtrOffset = UINT64_MAX;
			}
		}

		//解除深度模板缓冲
		if (!depthStencilResource.empty())
		{
			const Resource::DepthStencilDesc::TransitionDesc& oldDesc = depthStencilResource[0];

			if (oldDesc.texture)
			{
				oldDesc.texture->getMipBindingInfo(oldDesc.mipSlice).unbindFromDepthStencil();
			}
		}

		if (flushStates)
		{
			depthStencilResource.clear();
		}

		//窗口状态已全部解绑，清掉 dirty 标记后排空窗口 dirty 列表
		//恢复窗口状态时会重新登记资源，届时资源会再次进入绑定列表
		for (const BufferBindingInfo& binding : dirtyWindowBufferBindingInfos)
		{
			binding.bindingInfo->clearDirtyMark();
		}

		dirtyWindowBufferBindingInfos.clear();

		for (const TextureBindingInfo& binding : dirtyWindowTextureBindingInfos)
		{
			binding.bindingInfo->clearDirtyMark();
		}

		dirtyWindowTextureBindingInfos.clear();
	}

	void GraphicsCommandExecuter::filterPendingClears()
	{
		for (const ClearRenderTargetDesc& clear : pendingRenderTargetClears)
		{
			const Resource::RenderTargetDesc::TransitionDesc& transitionDesc = clear.desc.transitionDesc;

			if (transitionDesc.texture == nullptr)
			{
				continue;
			}

			ShaderBindingInfo& bindingInfo =
				transitionDesc.texture->getMipBindingInfo(transitionDesc.mipSlice);

			const ShaderBindingInfo::Usage currentUsage = bindingInfo.getCurrentUsage();

			const ShaderBindingInfo::Usage targetUsage = bindingInfo.getTargetUsage();

			if (currentUsage == ShaderBindingInfo::Usage::DSV ||
			    currentUsage == ShaderBindingInfo::Usage::UAV)
			{
#ifdef _DEBUG
				LOGWARNING() << "侦测到渲染目标当前正被用作深度模板缓冲或无序访问视图，已丢弃该清理请求";
#endif
				continue;
			}

			if (targetUsage == ShaderBindingInfo::Usage::RTV)
			{
				renderTargetClearsAfterBarrier.push_back(clear);
			}
			else if (targetUsage == ShaderBindingInfo::Usage::NONE)
			{
				if (currentUsage == ShaderBindingInfo::Usage::RTV)
				{
					renderTargetClearsAfterBarrier.push_back(clear);
				}
				else if (currentUsage == ShaderBindingInfo::Usage::NONE)
				{
					setResourceState(transitionDesc);

					renderTargetClearsAfterBarrier.push_back(clear);
				}
				else
				{
					renderTargetClearsNeedTempState.push_back(clear);
				}
			}
			else
			{
				renderTargetClearsNeedTempState.push_back(clear);
			}
		}

		pendingRenderTargetClears.clear();

		for (const ClearDepthStencilDesc& clear : pendingDepthClears)
		{
			const Resource::DepthStencilDesc::TransitionDesc& transitionDesc = clear.desc.transitionDesc;

			if (transitionDesc.texture == nullptr)
			{
				continue;
			}

			ShaderBindingInfo& bindingInfo =
				transitionDesc.texture->getMipBindingInfo(transitionDesc.mipSlice);

			const ShaderBindingInfo::Usage currentUsage = bindingInfo.getCurrentUsage();

			const ShaderBindingInfo::Usage targetUsage = bindingInfo.getTargetUsage();

			if (currentUsage == ShaderBindingInfo::Usage::RTV ||
			    currentUsage == ShaderBindingInfo::Usage::UAV)
			{
#ifdef _DEBUG
				LOGWARNING() << "侦测到深度模板缓冲当前正被用作渲染目标或无序访问视图，已丢弃该清理请求";
#endif
				continue;
			}

			if (targetUsage == ShaderBindingInfo::Usage::DSV)
			{
				depthStencilClearsAfterBarrier.push_back(clear);
			}
			else if (targetUsage == ShaderBindingInfo::Usage::NONE)
			{
				if (currentUsage == ShaderBindingInfo::Usage::DSV)
				{
					depthStencilClearsAfterBarrier.push_back(clear);
				}
				else if (currentUsage == ShaderBindingInfo::Usage::NONE)
				{
					setResourceState(transitionDesc);

					depthStencilClearsAfterBarrier.push_back(clear);
				}
				else
				{
					depthStencilClearsNeedTempState.push_back(clear);
				}
			}
			else
			{
				depthStencilClearsNeedTempState.push_back(clear);
			}
		}

		pendingDepthClears.clear();

		for (const ClearUnorderedAccessDesc& clear : pendingUnorderedAccessClears)
		{
			const Resource::UnorderedAccessDesc::TransitionDesc& transitionDesc = clear.desc.transitionDesc;

			ShaderBindingInfo* bindingInfo = nullptr;

			if (transitionDesc.type == Resource::UnorderedAccessDesc::TransitionDesc::BUFFER)
			{
				D3D12Resource::Buffer* const buffer = transitionDesc.bufferDesc.buffer;

				if (buffer == nullptr)
				{
					continue;
				}

				bindingInfo = &buffer->getBindingInfo();
			}
			else if (transitionDesc.type == Resource::UnorderedAccessDesc::TransitionDesc::TEXTURE)
			{
				D3D12Resource::Texture* const texture = transitionDesc.textureDesc.texture;

				if (texture == nullptr)
				{
					continue;
				}

				bindingInfo = &texture->getMipBindingInfo(transitionDesc.textureDesc.mipSlice);
			}
			else
			{
				continue;
			}

			const ShaderBindingInfo::Usage currentUsage = bindingInfo->getCurrentUsage();

			const ShaderBindingInfo::Usage targetUsage = bindingInfo->getTargetUsage();

			if (currentUsage == ShaderBindingInfo::Usage::RTV ||
			    currentUsage == ShaderBindingInfo::Usage::DSV)
			{
#ifdef _DEBUG
				LOGWARNING() << "侦测到无序访问视图正被用作渲染目标或深度模板缓冲，已丢弃该清理请求";
#endif
				continue;
			}

			//ClearUnorderedAccessViewXxx 类似 compute 操作，不保证与后续 Dispatch/Draw 有序：
			// This behaves like a compute operation in that it isn't ordered with respect to
			// surrounding work such as Dispatch calls. To ensure ordering, barrier calls must
			// be issued before and/or after the ClearUnorderedAccessViewXxx call as needed. It
			// might appear on some drivers that such barriers aren't necessary. But implicit
			// barriers are not a spec guarantee; so they can't be relied upon. This is in
			// contrast to ClearDepthStencilView and ClearRenderTargetView which (like DrawXxx
			// commands), respect command list ordering.
			//因此只有 currentUsage 和 targetUsage 都为 NONE 才能走 afterBarrier：
			//此时本批次不会把该资源用于 Dispatch/Draw，先 setResourceState(UAV)，再由
			//prepare*CallResources 中的 flushResourceBarriers 在 clear 之前插入屏障，
			//后续使用该资源时还会再生成状态转换屏障。
			//其他情况必须走 tempState：targetUsage 不为 NONE 时 binding update /
			//insertUAVBarriers 会在 flushResourceBarriers 之前把资源切换到目标用途，
			//若 clear 放到 afterBarrier，要么执行时资源已不是 UAV 状态，要么（targetUsage 为
			//UAV 时）clear 之后、Dispatch/Draw 之前没有屏障。tempState 中 clear 发生在
			//binding update 和 insertUAVBarriers 之前，随后 prepare*CallResources 中的
			//flushResourceBarriers 会生成 clear 之后的 UAV barrier。
			//targetUsage 为 RTV/DSV 时也走 tempState，clear 后由 binding update 切换到目标
			//用途并生成 clear 之后的屏障。
			if (currentUsage == ShaderBindingInfo::Usage::NONE &&
			    targetUsage == ShaderBindingInfo::Usage::NONE)
			{
				setResourceState(transitionDesc);

				unorderedAccessClearsAfterBarrier.push_back(clear);
			}
			else
			{
				unorderedAccessClearsNeedTempState.push_back(clear);
			}
		}

		pendingUnorderedAccessClears.clear();
	}

	void GraphicsCommandExecuter::executeTempStateClears()
	{
		if (renderTargetClearsNeedTempState.empty() && depthStencilClearsNeedTempState.empty() &&
		    unorderedAccessClearsNeedTempState.empty())
		{
			return;
		}

		for (const ClearRenderTargetDesc& clear : renderTargetClearsNeedTempState)
		{
			const Resource::RenderTargetDesc::TransitionDesc& transitionDesc = clear.desc.transitionDesc;

			ShaderBindingInfo& bindingInfo =
				transitionDesc.texture->getMipBindingInfo(transitionDesc.mipSlice);

			//targetUsage不为NONE时，后续的绑定更新/insertUAVBarriers会负责恢复状态，不需要再通过dirty列表恢复
			if (bindingInfo.getTargetUsage() == ShaderBindingInfo::Usage::NONE && bindingInfo.markDirty())
			{
				pushToDirtyList(
					TextureBindingInfo{ transitionDesc.texture, transitionDesc.mipSlice, &bindingInfo });
			}

			setResourceState(transitionDesc);
		}

		for (const ClearDepthStencilDesc& clear : depthStencilClearsNeedTempState)
		{
			const Resource::DepthStencilDesc::TransitionDesc& transitionDesc = clear.desc.transitionDesc;

			ShaderBindingInfo& bindingInfo =
				transitionDesc.texture->getMipBindingInfo(transitionDesc.mipSlice);

			//targetUsage不为NONE时，后续的绑定更新/insertUAVBarriers会负责恢复状态，不需要再通过dirty列表恢复
			if (bindingInfo.getTargetUsage() == ShaderBindingInfo::Usage::NONE && bindingInfo.markDirty())
			{
				pushToDirtyList(
					TextureBindingInfo{ transitionDesc.texture, transitionDesc.mipSlice, &bindingInfo });
			}

			setResourceState(transitionDesc);
		}

		//这里只处理 tempState 清理：先切到 UAV 并 flushResourceBarriers，保证 clear 之前的屏障。
		//ClearUnorderedAccessViewXxx 不保证与后续 Dispatch/Draw 有序，clear 之后的屏障由
		//以下机制生成：
		// - targetUsage 不为 NONE：后续 binding update / insertUAVBarriers 会把资源切到目标用途，
		//   并在 prepare*CallResources 的 flushResourceBarriers 中生成屏障；
		// - targetUsage 为 NONE 且 currentUsage 为 UAV：资源本来就在 UAV 状态，不需要恢复；
		// - targetUsage 为 NONE 且 currentUsage 为其他用途：由 dirty 恢复原用途，同时生成屏障。
		//因此只有 targetUsage 为 NONE 且 currentUsage 为其他用途时才需要 markDirty。
		for (const ClearUnorderedAccessDesc& clear : unorderedAccessClearsNeedTempState)
		{
			const Resource::UnorderedAccessDesc::TransitionDesc& transitionDesc = clear.desc.transitionDesc;

			if (transitionDesc.type == Resource::UnorderedAccessDesc::TransitionDesc::BUFFER)
			{
				D3D12Resource::Buffer* const buffer = transitionDesc.bufferDesc.buffer;

				if (buffer)
				{
					ShaderBindingInfo& bindingInfo = buffer->getBindingInfo();

					if (bindingInfo.getTargetUsage() == ShaderBindingInfo::Usage::NONE &&
					    bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
					    bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::UAV &&
					    bindingInfo.markDirty())
					{
						pushToDirtyList(BufferBindingInfo{ buffer, &bindingInfo });
					}
				}
			}
			else if (transitionDesc.type == Resource::UnorderedAccessDesc::TransitionDesc::TEXTURE)
			{
				D3D12Resource::Texture* const texture = transitionDesc.textureDesc.texture;

				if (texture)
				{
					const uint32_t mipSlice = transitionDesc.textureDesc.mipSlice;

					ShaderBindingInfo& bindingInfo = texture->getMipBindingInfo(mipSlice);

					if (bindingInfo.getTargetUsage() == ShaderBindingInfo::Usage::NONE &&
					    bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
					    bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::UAV &&
					    bindingInfo.markDirty())
					{
						pushToDirtyList(TextureBindingInfo{ texture, mipSlice, &bindingInfo });
					}
				}
			}

			setResourceState(transitionDesc);
		}

		commandList->flushResourceBarriers();

		for (const ClearRenderTargetDesc& clear : renderTargetClearsNeedTempState)
		{
			commandList->clearRenderTarget(clear.desc.rtvHandle, clear.clearValue, 0, nullptr);
		}

		for (const ClearDepthStencilDesc& clear : depthStencilClearsNeedTempState)
		{
			if (clear.flags)
			{
				commandList->clearDepthStencil(
					clear.desc.dsvHandle, clear.flags, clear.depth, clear.stencil, 0, nullptr);
			}
		}

		for (const ClearUnorderedAccessDesc& clear : unorderedAccessClearsNeedTempState)
		{
			executeUnorderedAccessClear(clear);
		}

		renderTargetClearsNeedTempState.clear();

		depthStencilClearsNeedTempState.clear();

		unorderedAccessClearsNeedTempState.clear();
	}

	void GraphicsCommandExecuter::executePendingClears()
	{
		for (const ClearRenderTargetDesc& clear : renderTargetClearsAfterBarrier)
		{
			commandList->clearRenderTarget(clear.desc.rtvHandle, clear.clearValue, 0, nullptr);
		}

		renderTargetClearsAfterBarrier.clear();

		for (const ClearDepthStencilDesc& clear : depthStencilClearsAfterBarrier)
		{
			if (clear.flags)
			{
				commandList->clearDepthStencil(
					clear.desc.dsvHandle, clear.flags, clear.depth, clear.stencil, 0, nullptr);
			}
		}

		depthStencilClearsAfterBarrier.clear();

		//这里的 UAV 清理只可能是 filterPendingClears 中 currentUsage 与 targetUsage 都为 NONE
		//的情况；filterPendingClears 已预先 setResourceState(UAV)，prepare*CallResources 中的
		//flushResourceBarriers 会在 clear 之前插入屏障，而本批次不会再把资源用于 Dispatch/Draw。
		//ClearUnorderedAccessViewXxx 不保证与后续工作有序，后续使用该资源时会再生成屏障。
		for (const ClearUnorderedAccessDesc& clear : unorderedAccessClearsAfterBarrier)
		{
			executeUnorderedAccessClear(clear);
		}

		unorderedAccessClearsAfterBarrier.clear();
	}

	bool GraphicsCommandExecuter::setGraphicsRootSignature(
		const D3D12Core::RootSignature* const rootSignature)
	{
		if (graphicsRootSignature == rootSignature)
		{
			return false;
		}

		graphicsRootSignature = rootSignature;

		commandList->setGraphicsRootSignature(rootSignature->get());

		//根签名改变了，之前设置的所有根参数全部失效
		resetRootParameterCache<true>();

		commandList->setGraphicsRootConstantBuffer(
			D3D12Core::RootSignature::getEngineGlobalConstantBufferParameterIndex(),
			RenderEngine::getEngineGlobalCBufferAddress());

		return true;
	}

	bool GraphicsCommandExecuter::setComputeRootSignature(const D3D12Core::RootSignature* const rootSignature)
	{
		if (computeRootSignature == rootSignature)
		{
			return false;
		}

		computeRootSignature = rootSignature;

		commandList->setComputeRootSignature(rootSignature->get());

		//根签名改变了，之前设置的所有根参数全部失效
		resetRootParameterCache<false>();

		commandList->setComputeRootConstantBuffer(
			D3D12Core::RootSignature::getEngineGlobalConstantBufferParameterIndex(),
			RenderEngine::getEngineGlobalCBufferAddress());

		return true;
	}

	const D3D12Core::RootSignature* GraphicsCommandExecuter::getGraphicsRootSignature() const
	{
		return graphicsRootSignature;
	}

	const D3D12Core::RootSignature* GraphicsCommandExecuter::getComputeRootSignature() const
	{
		return computeRootSignature;
	}

	void GraphicsCommandExecuter::setResourceState(const Resource::RenderTargetDesc::TransitionDesc& desc)
	{
		commandList->trackAndSetResourceState(
			desc.texture, desc.mipSlice, D3D12_RESOURCE_STATE_RENDER_TARGET);
	}

	void GraphicsCommandExecuter::setResourceState(const Resource::DepthStencilDesc::TransitionDesc& desc)
	{
		commandList->trackAndSetResourceState(desc.texture, desc.mipSlice, D3D12_RESOURCE_STATE_DEPTH_WRITE);
	}

	void GraphicsCommandExecuter::setResourceState(const Resource::UnorderedAccessDesc::TransitionDesc& desc)
	{
		if (desc.type == Resource::UnorderedAccessDesc::TransitionDesc::BUFFER)
		{
			commandList->trackAndSetResourceState(desc.bufferDesc.buffer,
			                                      D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
		}
		else if (desc.type == Resource::UnorderedAccessDesc::TransitionDesc::TEXTURE)
		{
			commandList->trackAndSetResourceState(
				desc.textureDesc.texture, desc.textureDesc.mipSlice, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
		}
	}

	void GraphicsCommandExecuter::prepareDrawCallResources()
	{
		if (graphicsState == nullptr)
		{
			THROWLOG(LOGERROR() << "draw 前必须设置图形管线状态");
		}

		if (switchGraphicsPipelineState)
		{
			graphicsState->updatePipelineState(renderTargetFormats.data() +
			                                       cachedRenderTargetFormatsPtrOffset,
			                                   cachedNumRenderTargets,
			                                   cachedDepthStencilFormat,
			                                   cachedPrimitiveTopologyType,
			                                   blendStateOverride,
			                                   rasterizerStateOverride,
			                                   depthStencilStateOverride,
			                                   cachedSampleCount,
			                                   cachedSampleQuality);

			setPipelineState(graphicsState->getPipelineState());

			switchGraphicsPipelineState = false;
		}

		flushBindingInfos();

		commandList->flushResourceBarriers();

		executePendingClears();

		flushRootConstantBufferDescs<true>();

		//本批次用户没有重新设置索引缓冲，draw 前必须解绑当前绑定的索引缓冲
		if (pendingResetIndexBuffer)
		{
			commandList->setIndexBuffer(nullptr);

			pendingResetIndexBuffer = false;
		}

		//本批次用户没有重新设置这些槽位的顶点缓冲，draw 前必须解绑
		if (pendingResetVertexBufferMask)
		{
			static const D3D12_VERTEX_BUFFER_VIEW
				nullVertexBufferViews[D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT] = {};

			//把连续的槽位合并成一次调用
			uint32_t mask = pendingResetVertexBufferMask;

			while (mask)
			{
				const uint32_t startSlot = Utils::Math::bitScanForward(mask);

				uint32_t numViews = 1u;

				while (startSlot + numViews < D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT &&
				       (mask & (1u << (startSlot + numViews))))
				{
					numViews++;
				}

				commandList->setVertexBuffers(startSlot, numViews, nullVertexBufferViews);

				for (uint32_t slot = startSlot; slot < startSlot + numViews; slot++)
				{
					mask &= ~(1u << slot);
				}
			}

			pendingResetVertexBufferMask = 0u;
		}
	}

	void GraphicsCommandExecuter::prepareDispatchCallResources()
	{
		if (computeState == nullptr)
		{
			THROWLOG(LOGERROR() << "dispatch 前必须设置计算管线状态");
		}

		flushBindingInfos();

		commandList->flushResourceBarriers();

		executePendingClears();

		flushRootConstantBufferDescs<false>();
	}

	void GraphicsCommandExecuter::resetGraphicsRootSignature()
	{
		graphicsRootSignature = nullptr;

		resetRootParameterCache<true>();
	}

	void GraphicsCommandExecuter::resetPrimitiveTopology()
	{
		primitiveTopology = TOPOLOGY::UNDEFINED;

		cachedPrimitiveTopologyType = TOPOLOGY::TYPE::UNDEFINED;
	}

	void GraphicsCommandExecuter::resetViewports()
	{
		cachedViewportsPtrOffset = UINT64_MAX;

		cachedNumViewports = 0u;
	}

	void GraphicsCommandExecuter::resetScissorRects()
	{
		cachedScissorRectsPtrOffset = UINT64_MAX;

		cachedNumScissorRects = 0u;
	}

	void GraphicsCommandExecuter::resetComputeRootSignature()
	{
		computeRootSignature = nullptr;

		resetRootParameterCache<false>();
	}

	void GraphicsCommandExecuter::bindWindowState(const Resource::IndexBufferDesc::TransitionDesc& desc)
	{
		D3D12Resource::Buffer* const buffer = desc.buffer;

		unbindPeerBuffer(buffer);

		ShaderBindingInfo& bindingInfo = buffer->getBindingInfo();

		if (bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
		    bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::IBV)
		{
			unbindResourceFromCurrentUsage(&bindingInfo);
		}

		if (bindingInfo.bindAsIndexBuffer())
		{
			bufferBindingInfos.push_back({ buffer, &bindingInfo });
		}
	}

	void GraphicsCommandExecuter::bindWindowState(const Resource::VertexBufferDesc::TransitionDesc& desc,
	                                              const uint32_t slot)
	{
		D3D12Resource::Buffer* const buffer = desc.buffer;

		unbindPeerBuffer(buffer);

		ShaderBindingInfo& bindingInfo = buffer->getBindingInfo();

		if (bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
		    bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::VBV)
		{
			unbindResourceFromCurrentUsage(&bindingInfo);
		}

		if (bindingInfo.bindAsVertexBuffer(slot))
		{
			bufferBindingInfos.push_back({ buffer, &bindingInfo });
		}
	}

	void GraphicsCommandExecuter::bindWindowState(const Resource::RenderTargetDesc::TransitionDesc& desc,
	                                              const uint32_t slot)
	{
		D3D12Resource::Texture* const texture = desc.texture;

		const uint32_t targetMipSlice = desc.mipSlice;

		unbindAllMipBindingInfo(texture);

		ShaderBindingInfo& bindingInfo = texture->getMipBindingInfo(targetMipSlice);

		if (bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
		    bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::RTV)
		{
			unbindResourceFromCurrentUsage(&bindingInfo);
		}

		if (bindingInfo.bindAsRenderTarget(slot))
		{
			textureBindingInfos.push_back({ texture, targetMipSlice, &bindingInfo });
		}
	}

	void GraphicsCommandExecuter::bindWindowState(const Resource::DepthStencilDesc::TransitionDesc& desc)
	{
		D3D12Resource::Texture* const texture = desc.texture;

		const uint32_t targetMipSlice = desc.mipSlice;

		unbindAllMipBindingInfo(texture);

		ShaderBindingInfo& bindingInfo = texture->getMipBindingInfo(targetMipSlice);

		if (bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
		    bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::DSV)
		{
			unbindResourceFromCurrentUsage(&bindingInfo);
		}

		if (bindingInfo.bindAsDepthStencil())
		{
			textureBindingInfos.push_back({ texture, targetMipSlice, &bindingInfo });
		}
	}

	void GraphicsCommandExecuter::bindRootConstantSlot(
		const D3D12Core::ShaderType shaderType,
		const uint32_t slot,
		const Resource::ShaderResourceDesc::TransitionDesc& desc)
	{
		const uint32_t shaderIndex = static_cast<uint32_t>(shaderType);

		rootConstantResources[shaderIndex].set(slot, desc);

		bindIndexedResource<ShaderBindingSource::RootConstantSlot>(shaderType, slot, desc);
	}

	void GraphicsCommandExecuter::unbindFromRootConstantSlot(const D3D12Core::ShaderType shaderType,
	                                                         const uint32_t slot)
	{
		const uint32_t shaderIndex = static_cast<uint32_t>(shaderType);

		RootConstantResourceArray& resources = rootConstantResources[shaderIndex];

		if (!resources.contains(slot))
		{
			return;
		}

		unbindResourceBindingInfo<ShaderBindingSource::RootConstantSlot>(shaderType, slot, resources[slot]);

		resources.erase(slot);
	}

	void GraphicsCommandExecuter::bindRootConstantBuffer(
		const D3D12Core::ShaderType shaderType,
		const Resource::ConstantBufferDesc::TransitionDesc& desc)
	{
		{
			const uint32_t shaderIndex = static_cast<uint32_t>(shaderType);

			Resource::IndexTableDesc::TransitionDesc indexTableDesc{};

			indexTableDesc.cbufferTransitionDesc = desc;

			rootConstantBufferResources.set(shaderIndex, indexTableDesc);
		}

		D3D12Resource::Buffer* const buffer = desc.buffer;

		if (buffer)
		{
			unbindPeerBuffer(buffer);

			ShaderBindingInfo& bindingInfo = buffer->getBindingInfo();

			if (bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
			    bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::CBV)
			{
				unbindResourceFromCurrentUsage(&bindingInfo);
			}

			const bool enqueue = bindingInfo.bindAsRootConstantBuffer(shaderType);

			if (enqueue)
			{
				bufferBindingInfos.push_back({ buffer, &bindingInfo });
			}
		}
	}

	void GraphicsCommandExecuter::bindRootConstantBuffer(const D3D12Core::ShaderType shaderType,
	                                                     const Resource::IndexTableDesc::TransitionDesc& desc)
	{
		{
			const uint32_t shaderIndex = static_cast<uint32_t>(shaderType);

			rootConstantBufferResources.set(shaderIndex, desc);
		}

		//索引表本身也是绑定在根常量缓冲槽位上的资源
		if (D3D12Resource::Buffer* const cbuffer = desc.cbufferTransitionDesc.buffer)
		{
			unbindPeerBuffer(cbuffer);

			ShaderBindingInfo& bindingInfo = cbuffer->getBindingInfo();

			if (bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
			    bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::CBV)
			{
				unbindResourceFromCurrentUsage(&bindingInfo);
			}

			const bool enqueue = bindingInfo.bindAsRootConstantBuffer(shaderType);

			if (enqueue)
			{
				bufferBindingInfos.push_back({ cbuffer, &bindingInfo });
			}
		}

		const Resource::ShaderResourceDesc::TransitionDesc* const resourceDescs =
			desc.resourceTransitionDescs;

		const uint64_t numResourceDescs = *desc.numResourceTransitionDescs;

		for (uint64_t descIndex = 0; descIndex < numResourceDescs; descIndex++)
		{
			bindIndexedResource<ShaderBindingSource::IndexTable>(shaderType, 0u, resourceDescs[descIndex]);
		}
	}

	void GraphicsCommandExecuter::unbindRootConstantBuffer(const D3D12Core::ShaderType shaderType)
	{
		const uint32_t shaderIndex = static_cast<uint32_t>(shaderType);

		if (!rootConstantBufferResources.contains(shaderIndex))
		{
			return;
		}

		const Resource::IndexTableDesc::TransitionDesc& oldDesc = rootConstantBufferResources[shaderIndex];

		//先解绑根常量缓冲槽位上的 buffer，普通 CBV 与索引表的 CBuffer 都要处理
		if (D3D12Resource::Buffer* const buffer = oldDesc.cbufferTransitionDesc.buffer)
		{
			ShaderBindingInfo& bindingInfo = buffer->getBindingInfo();

			if (bindingInfo.unbindFromRootConstantBuffer(shaderType))
			{
				checkBindingInfos.push_back(&bindingInfo);
			}
		}

		//如果是索引表，再解绑它索引的那些资源
		if (oldDesc.resourceTransitionDescs)
		{
			const Resource::ShaderResourceDesc::TransitionDesc* const resourceDescs =
				oldDesc.resourceTransitionDescs;

			const uint64_t numResourceDescs = *oldDesc.numResourceTransitionDescs;

			for (uint64_t descIndex = 0; descIndex < numResourceDescs; descIndex++)
			{
				unbindResourceBindingInfo<ShaderBindingSource::IndexTable>(
					shaderType, 0u, resourceDescs[descIndex]);
			}
		}

		//必须整体清空，否则下一次绑定普通常量缓冲时残留的 uavDescMask 会让 insertUAVBarriers 做出不合理的状态转变
		rootConstantBufferResources.erase(shaderIndex);

		//该着色器阶段的根常量缓冲已失效，需要让 draw / dispatch 前的收尾逻辑把对应根参数置 0
		const uint32_t rootParameterIndex =
			shaderType == D3D12Core::ShaderType::COMPUTE ?
				getComputeRootSignature()->getLocalConstantBufferParameterIndex(shaderType) :
				getGraphicsRootSignature()->getLocalConstantBufferParameterIndex(shaderType);

		if (shaderType == D3D12Core::ShaderType::COMPUTE)
		{
			pendingResetComputeRootCBVMask |= 1ull << rootParameterIndex;
		}
		else
		{
			pendingResetGraphicsRootCBVMask |= 1ull << rootParameterIndex;
		}
	}

	void GraphicsCommandExecuter::unbindPeerBuffer(D3D12Resource::Buffer* const buffer)
	{
		if (buffer->getPeer() == nullptr)
		{
			return;
		}

		D3D12Resource::Buffer* const peerBuffer = buffer->getPeer();

		ShaderBindingInfo& peerBindingInfo = peerBuffer->getBindingInfo();

		//如果同伴的当前用途为 UAV，那么得将其从已登记的着色器资源中移除
		if (peerBindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
		    peerBindingInfo.getCurrentUsage() == ShaderBindingInfo::Usage::UAV)
		{
			unbindResourceFromCurrentUsage(&peerBindingInfo);
		}

		//清除同伴关系
		buffer->setPeer(nullptr);

		peerBuffer->setPeer(nullptr);
	}

	void GraphicsCommandExecuter::unbindAllMipBindingInfo(D3D12Resource::Texture* const texture)
	{
		if (texture->getMipLevels() <= 1)
		{
			return;
		}

		ShaderBindingInfo& allBindingInfo = texture->getAllBindingInfo();

		//当 texture 的 miplevel 大于 1 时，如果全绑定信息有当前的用法，那么它的用法一定为 SRV，且所有 mipslice 的当前用法也一定为 SRV
		//因此先将所有 mip 从全绑定信息绑定的槽位上解绑，然后再解绑全绑定信息
		if (allBindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE)
		{
			//全绑定信息可能被索引表索引，交给 unbindRootConstantBuffer 统一解绑
			uint8_t indexTableMask = allBindingInfo.getIndexTableMask();

			while (indexTableMask)
			{
				const uint32_t shaderIndex = Utils::Math::bitScanForward(indexTableMask);

				indexTableMask &= indexTableMask - 1u;

				unbindRootConstantBuffer(static_cast<D3D12Core::ShaderType>(shaderIndex));
			}

			for (uint32_t shaderIndex = 0;
			     shaderIndex < static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT);
			     shaderIndex++)
			{
				const uint32_t slotMask =
					allBindingInfo.getSlotMask(static_cast<D3D12Core::ShaderType>(shaderIndex));

				for (uint32_t mip = 0; mip < texture->getMipLevels(); mip++)
				{
					ShaderBindingInfo& mipInfo = texture->getMipBindingInfo(mip);

					const bool enqueue = mipInfo.unbindFromRootConstantSlotMask(
						static_cast<D3D12Core::ShaderType>(shaderIndex), slotMask);

					if (enqueue)
					{
						checkBindingInfos.push_back(&mipInfo);
					}
				}
			}

			unbindResourceFromCurrentUsage(&allBindingInfo);
		}
	}

	void GraphicsCommandExecuter::unbindResourceFromCurrentUsage(ShaderBindingInfo* const bindingInfo)
	{
		const ShaderBindingInfo::Usage currentUsage = bindingInfo->getCurrentUsage();

		//RTV 的解绑只能在 setRenderTargets 中进行
		if (currentUsage == ShaderBindingInfo::Usage::RTV)
		{
			THROWLOG(LOGERROR() << "当前资源正作为渲染目标使用，必须先在 setRenderTargets 中解绑！");
		}

		//DSV 的解绑只能在 setRenderTargets 中进行
		if (currentUsage == ShaderBindingInfo::Usage::DSV)
		{
			THROWLOG(LOGERROR() << "当前资源正作为深度模板缓冲使用，必须先在 setRenderTargets 中解绑！");
		}

		//先解除索引表的绑定
		//再解除根常量资源的绑定
		//如果是 CBV 的话还要查看是否绑定在根常量缓冲槽位上
		//最后将当前用法置 NONE
		if (currentUsage == ShaderBindingInfo::Usage::CBV ||
		    bindingInfo->getCurrentUsage() == ShaderBindingInfo::Usage::SRV ||
		    bindingInfo->getCurrentUsage() == ShaderBindingInfo::Usage::UAV)
		{
			//资源正在被索引表索引时，先交给 unbindRootConstantBuffer 统一解绑
			uint8_t indexTableMask = bindingInfo->getIndexTableMask();

			while (indexTableMask)
			{
				const uint32_t otherShaderIndex = Utils::Math::bitScanForward(indexTableMask);

				indexTableMask &= indexTableMask - 1u;

				unbindRootConstantBuffer(static_cast<D3D12Core::ShaderType>(otherShaderIndex));
			}

			for (uint32_t shaderIndex = 0;
			     shaderIndex < static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT);
			     shaderIndex++)
			{
				const uint32_t eraseMask =
					bindingInfo->unbindFromRootConstant(static_cast<D3D12Core::ShaderType>(shaderIndex));

				rootConstantResources[shaderIndex].eraseMask(eraseMask);
			}

			//用法如果为 CBV，那么也可能绑定在着色器的根常量缓冲槽位上
			if (bindingInfo->getCurrentUsage() == ShaderBindingInfo::Usage::CBV)
			{
				uint8_t constantBufferMask = bindingInfo->unbindFromRootConstantBuffer();

				while (constantBufferMask)
				{
					const uint32_t otherShaderIndex = Utils::Math::bitScanForward(constantBufferMask);

					constantBufferMask &= constantBufferMask - 1u;

					//走完整路径，否则该阶段的索引表资源和登记会残留
					unbindRootConstantBuffer(static_cast<D3D12Core::ShaderType>(otherShaderIndex));
				}
			}
		}

		//IBV 不需要任何 MASK，resetCurrentUsage 就行
		if (currentUsage == ShaderBindingInfo::Usage::IBV)
		{
			//当前绑定的索引缓冲将被用作别的用途，本批次用户没有重新设置索引缓冲的话
			//draw 前必须调用 D3D12 API 解绑
			indexBufferResource.clear();

			pendingResetIndexBuffer = true;
		}

		if (currentUsage == ShaderBindingInfo::Usage::VBV)
		{
			const uint32_t vertexBufferMask = bindingInfo->unbindFromVertexBuffer();

			//当前绑定的顶点缓冲将被用作别的用途，本批次用户没有重新设置这些槽位的话
			//draw 前必须调用 D3D12 API 解绑
			pendingResetVertexBufferMask |= vertexBufferMask;

			vertexBufferResources.eraseMask(vertexBufferMask);
		}

		bindingInfo->resetCurrentUsage();
	}

	void GraphicsCommandExecuter::insertUAVBarriers()
	{
		for (uint32_t shaderIndex = 0; shaderIndex < static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT);
		     shaderIndex++)
		{
			rootConstantResources[shaderIndex].forEachSubset(
				rootConstantUAVSubsetIndex,
				[this](const uint32_t, const Resource::ShaderResourceDesc::TransitionDesc& desc)
			{
				if (desc.type == Resource::ShaderResourceDesc::TransitionDesc::BUFFER)
				{
					commandList->trackAndSetResourceState(desc.bufferDesc.buffer,
					                                      D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

					commandList->trackAndSetResourceState(desc.bufferDesc.counterBuffer,
					                                      D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
				}
				else
				{
					commandList->trackAndSetResourceState(desc.textureDesc.texture,
					                                      desc.textureDesc.mipSlice,
					                                      D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
				}
			});
		}

		//索引表里的 UAV 同样需要插入屏障
		//这里也是暴力扫索引表维护的 UAV Mask
		for (uint32_t shaderIndex = 0; shaderIndex < static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT);
		     shaderIndex++)
		{
			if (!rootConstantBufferResources.contains(shaderIndex))
			{
				continue;
			}

			const Resource::IndexTableDesc::TransitionDesc& indexTable =
				rootConstantBufferResources[shaderIndex];

			if (!indexTable.resourceTransitionDescs || !indexTable.uavDescMask ||
			    !indexTable.numResourceTransitionDescs)
			{
				continue;
			}

			const uint64_t numResourceDescs = *indexTable.numResourceTransitionDescs;

			uint64_t mask = *indexTable.uavDescMask;

			while (mask)
			{
				const uint32_t descIndex = Utils::Math::bitScanForward(mask);

				mask &= mask - 1u;

				if (descIndex >= numResourceDescs)
				{
					continue;
				}

				const Resource::ShaderResourceDesc::TransitionDesc& desc =
					indexTable.resourceTransitionDescs[descIndex];

				if (desc.type == Resource::ShaderResourceDesc::TransitionDesc::BUFFER)
				{
					if (D3D12Resource::Buffer* const buffer = desc.bufferDesc.buffer)
					{
						commandList->trackAndSetResourceState(buffer, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
					}

					if (D3D12Resource::Buffer* const counterBuffer = desc.bufferDesc.counterBuffer)
					{
						commandList->trackAndSetResourceState(counterBuffer,
						                                      D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
					}
				}
				else if (D3D12Resource::Texture* const texture = desc.textureDesc.texture)
				{
					commandList->trackAndSetResourceState(
						texture, desc.textureDesc.mipSlice, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
				}
			}
		}
	}

	void GraphicsCommandExecuter::resolveSubresource(const Resource::ResolveSubresourceDesc& dstDesc,
	                                                 const Resource::ResolveSubresourceDesc& srcDesc)
	{
		D3D12Resource::Texture* const dstTexture = dstDesc.transitionDesc.texture;

		D3D12Resource::Texture* const srcTexture = srcDesc.transitionDesc.texture;

		const uint32_t dstMipSlice = dstDesc.transitionDesc.mipSlice;

		const uint32_t srcMipSlice = srcDesc.transitionDesc.mipSlice;

		const DXGI_FORMAT format = srcDesc.resolveFormat;

		{
			D3D12Resource::ShaderBindingInfo& bindingInfo = srcTexture->getMipBindingInfo(srcMipSlice);

			if (bindingInfo.isInPipeline() && bindingInfo.markDirty())
			{
				pushToDirtyList(TextureBindingInfo{ srcTexture, srcMipSlice, &bindingInfo });
			}
		}

		{
			D3D12Resource::ShaderBindingInfo& bindingInfo = dstTexture->getMipBindingInfo(dstMipSlice);

			if (bindingInfo.isInPipeline() && bindingInfo.markDirty())
			{
				pushToDirtyList(TextureBindingInfo{ dstTexture, dstMipSlice, &bindingInfo });
			}
		}

		commandList->trackAndSetResourceState(srcTexture, srcMipSlice, D3D12_RESOURCE_STATE_RESOLVE_SOURCE);

		commandList->trackAndSetResourceState(dstTexture, dstMipSlice, D3D12_RESOURCE_STATE_RESOLVE_DEST);

		commandList->flushResourceBarriers();

		for (uint32_t i = 0; i < srcTexture->getArraySize(); i++)
		{
			const uint32_t srcSubresource = D3D12CalcSubresource(
				srcMipSlice, i, 0u, srcTexture->getMipLevels(), srcTexture->getArraySize());

			const uint32_t dstSubresource = D3D12CalcSubresource(
				dstMipSlice, i, 0u, dstTexture->getMipLevels(), dstTexture->getArraySize());

			commandList->resolveSubresource(dstTexture, dstSubresource, srcTexture, srcSubresource, format);
		}
	}

	void GraphicsCommandExecuter::flushBindingInfos()
	{
		if (checkBindingInfos.size())
		{
			for (const auto& binding : checkBindingInfos)
			{
				binding->checkAnyBinding();
			}

			checkBindingInfos.clear();
		}

		filterPendingClears();

		executeTempStateClears();

		if (dirtyBufferBindingInfos.size())
		{
			for (const auto& binding : dirtyBufferBindingInfos)
			{
				const uint32_t targetState = binding.bindingInfo->getRebindState();

				if (targetState != D3D12Resource::D3D12_RESOURCE_STATE_UNKNOWN)
				{
					commandList->trackAndSetResourceState(binding.buffer, targetState);
				}
			}

			dirtyBufferBindingInfos.clear();
		}

		if (dirtyTextureBindingInfos.size())
		{
			for (const auto& binding : dirtyTextureBindingInfos)
			{
				const uint32_t targetState = binding.bindingInfo->getRebindState();

				if (targetState != D3D12Resource::D3D12_RESOURCE_STATE_UNKNOWN)
				{
					commandList->trackAndSetResourceState(binding.texture, binding.mipslice, targetState);
				}
			}

			dirtyTextureBindingInfos.clear();
		}

		if (dirtyWindowBufferBindingInfos.size())
		{
			for (const auto& binding : dirtyWindowBufferBindingInfos)
			{
				const uint32_t targetState = binding.bindingInfo->getRebindState();

				if (targetState != D3D12Resource::D3D12_RESOURCE_STATE_UNKNOWN)
				{
					commandList->trackAndSetResourceState(binding.buffer, targetState);
				}
			}

			dirtyWindowBufferBindingInfos.clear();
		}

		if (dirtyWindowTextureBindingInfos.size())
		{
			for (const auto& binding : dirtyWindowTextureBindingInfos)
			{
				const uint32_t targetState = binding.bindingInfo->getRebindState();

				if (targetState != D3D12Resource::D3D12_RESOURCE_STATE_UNKNOWN)
				{
					commandList->trackAndSetResourceState(binding.texture, binding.mipslice, targetState);
				}
			}

			dirtyWindowTextureBindingInfos.clear();
		}

		if (bufferBindingInfos.size())
		{
			for (const auto& binding : bufferBindingInfos)
			{
				const uint32_t targetState = binding.bindingInfo->updateAndGetState();

				if (targetState != D3D12Resource::D3D12_RESOURCE_STATE_UNKNOWN)
				{
					commandList->trackAndSetResourceState(binding.buffer, targetState);
				}
			}

			bufferBindingInfos.clear();
		}

		if (textureBindingInfos.size())
		{
			for (const auto& binding : textureBindingInfos)
			{
				const uint32_t targetState = binding.bindingInfo->updateAndGetState();

				if (targetState != D3D12Resource::D3D12_RESOURCE_STATE_UNKNOWN)
				{
					commandList->trackAndSetResourceState(binding.texture, binding.mipslice, targetState);
				}
			}

			textureBindingInfos.clear();
		}

		insertUAVBarriers();
	}

}
