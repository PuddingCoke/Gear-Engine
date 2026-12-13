#include <Gear/Core/GraphicsCommand/GraphicsCommandExecuter.h>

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

	GraphicsCommandExecuter::GraphicsCommandExecuter() :
		vp{ 0.f, 0.f, 0.f, 0.f, 0.f, 1.f },
		rt{ 0, 0, 0, 0 },
		commandList(makeUnique<D3D12Core::GraphicsCommandList>()),
		switchGraphicsPipelineState(false)
	{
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
		computeState = nullptr;

		if (graphicsState != &graphicsPipelineState)
		{
			switchGraphicsPipelineState = true;

			graphicsState = &graphicsPipelineState;

			//因为一般同一时间只会使用一种管线状态且不论使用哪种新的管线状态都意味着新的开始
			//因此图形与计算两侧登记的着色器资源都要失效
			resetRootResources();

			if (!setGraphicsRootSignature(graphicsState->getRootSignature()))
			{
				//根签名没变，但新 pass 不应该继承上一条 pass 绑定的根常量缓冲
				//先记录这些根参数，draw 前用户确实没重设才置 0
				pendingResetGraphicsRootCBVMask |= graphicsRootParameterCache.validMask;
			}
		}
	}

	void GraphicsCommandExecuter::setPipelineState(D3D12Core::ComputeState& computePipelineState)
	{
		graphicsState = nullptr;

		if (computeState != &computePipelineState)
		{
			computeState = &computePipelineState;

			//因为一般同一时间只会使用一种管线状态且不论使用哪种新的管线状态都意味着新的开始
			//因此图形与计算两侧登记的着色器资源都要失效
			resetRootResources();

			if (!setComputeRootSignature(computeState->getRootSignature()))
			{
				//根签名没变，但新 pass 不应该继承上一条 pass 绑定的根常量缓冲
				//先记录这些根参数，dispatch 前用户确实没重设才置 0
				pendingResetComputeRootCBVMask |= computeRootParameterCache.validMask;
			}

			setPipelineState(computeState->getPipelineState());
		}
	}

	void GraphicsCommandExecuter::setRenderTargets(const uint64_t renderTargetDescsPtrOffset,
	                                               const uint64_t renderTargetHandlesPtrOffset,
	                                               const uint64_t renderTargetFormatsPtrOffset,
	                                               const uint32_t numRenderTargets,
	                                               const Resource::DepthStencilDesc& depthStencil)
	{
		if (numRenderTargets > D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT)
		{
			THROWLOG(LOGERROR() << "无法绑定 8 个以上的渲染目标");
		}

		switchGraphicsPipelineState = true;

		cachedRenderTargetFormatsPtrOffset = renderTargetFormatsPtrOffset;

		cachedNumRenderTargets = numRenderTargets;

		for (uint32_t i = 0; i < numRenderTargets; i++)
		{
			setResourceState(renderTargetDescs[renderTargetDescsPtrOffset + i]);
		}

		if (numRenderTargets)
		{
			if (depthStencil.transitionDesc.texture)
			{
				setResourceState(depthStencil.transitionDesc);

				depthStencilClearDesc.setHandle(depthStencil.dsvHandle);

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

			setResourceState(depthStencil.transitionDesc);

			depthStencilClearDesc.setHandle(depthStencil.dsvHandle);

			switchGraphicsPipelineState = true;

			cachedDepthStencilFormat = depthStencil.dsvFormat;

			commandList->setRenderTargets(0, nullptr, FALSE, &depthStencil.dsvHandle);
		}
	}

	void GraphicsCommandExecuter::setDefRenderTarget(const uint64_t renderTargetFormatsPtrOffset)
	{
		commandList->setDefRenderTarget();

		switchGraphicsPipelineState = true;

		cachedRenderTargetFormatsPtrOffset = renderTargetFormatsPtrOffset;

		cachedNumRenderTargets = 1;

		cachedDepthStencilFormat = FMT::UNKNOWN;
	}

	void GraphicsCommandExecuter::clearDefRenderTarget(const float clearValue[4]) const
	{
		commandList->clearDefRenderTarget(clearValue);
	}

	void GraphicsCommandExecuter::clearRenderTarget(const Resource::RenderTargetDesc& desc,
	                                                const float clearValue[4])
	{
		renderTargetClearDescs.push(RenderTargetClearDesc{
			desc.rtvHandle, { clearValue[0], clearValue[1], clearValue[2], clearValue[3] } });
	}

	void GraphicsCommandExecuter::clearRenderTargetInstant(const Resource::RenderTargetDesc& desc,
	                                                       const float clearValue[4])
	{
		clearRenderTarget(desc, clearValue);

		setResourceState(desc.transitionDesc);

		commandList->flushResourceBarriers();

		flushRenderTargetClearDescs();
	}

	void GraphicsCommandExecuter::clearDepthStencil(const D3D12_CLEAR_FLAGS flags,
	                                                const float depth,
	                                                const uint8_t stencil)
	{
		depthStencilClearDesc.setClearData(flags, depth, stencil);
	}

	void GraphicsCommandExecuter::clearDepthStencilInstant(const Resource::DepthStencilDesc& desc,
	                                                       const D3D12_CLEAR_FLAGS flags,
	                                                       const float depth,
	                                                       const uint8_t stencil)
	{
		setResourceState(desc.transitionDesc);

		commandList->flushResourceBarriers();

		depthStencilClearDesc.setHandle(desc.dsvHandle);

		depthStencilClearDesc.setClearData(flags, depth, stencil);

		resetDepthStencilClearDesc();
	}

	void GraphicsCommandExecuter::setVertexBuffers(const uint64_t vertexBufferDescsPtrOffset,
	                                               const uint64_t vertexBufferViewsPtrOffset,
	                                               const uint32_t numVertexBuffers,
	                                               const uint32_t startSlot)
	{
		if (startSlot + numVertexBuffers > D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT)
		{
			THROWLOG(LOGERROR() << "无法绑定更多的顶点缓冲");
		}

		for (uint32_t i = 0; i < numVertexBuffers; i++)
		{
			setResourceState(vertexBufferDescs[vertexBufferDescsPtrOffset + i]);
		}

		commandList->setVertexBuffers(
			startSlot, numVertexBuffers, vertexBufferViews.data() + vertexBufferViewsPtrOffset);
	}

	void GraphicsCommandExecuter::setIndexBuffer(const Resource::IndexBufferDesc& indexBuffer)
	{
		setResourceState(indexBuffer.transitionDesc);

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

	void GraphicsCommandExecuter::setViewport(const float width, const float height)
	{
		vp.Width = width;

		vp.Height = height;

		commandList->setViewports(1, &vp);
	}

	void GraphicsCommandExecuter::setScissorRect(const int32_t left,
	                                             const int32_t top,
	                                             const int32_t right,
	                                             const int32_t bottom)
	{
		rt.left = left;

		rt.top = top;

		rt.right = right;

		rt.bottom = bottom;

		commandList->setScissorRects(1, &rt);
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

	void GraphicsCommandExecuter::clearUnorderedAccess(const Resource::UnorderedAccessDesc& desc,
	                                                   const float values[4])
	{
		setResourceState(desc.transitionDesc);

		commandList->flushTransitionResources();

		commandList->pushResourceBarrier(CD3DX12_RESOURCE_BARRIER::UAV(desc.resource));

		commandList->flushResourceBarriers();

		commandList->clearUnorderedAccessFloat(
			desc.viewGPUHandle, desc.viewCPUHandle, desc.resource, values, 0, nullptr);

		commandList->pushResourceBarrier(CD3DX12_RESOURCE_BARRIER::UAV(desc.resource));

		commandList->flushResourceBarriers();
	}

	void GraphicsCommandExecuter::clearUnorderedAccess(const Resource::UnorderedAccessDesc& desc,
	                                                   const uint32_t values[4])
	{
		setResourceState(desc.transitionDesc);

		commandList->flushTransitionResources();

		commandList->pushResourceBarrier(CD3DX12_RESOURCE_BARRIER::UAV(desc.resource));

		commandList->flushResourceBarriers();

		commandList->clearUnorderedAccessUint(
			desc.viewGPUHandle, desc.viewCPUHandle, desc.resource, values, 0, nullptr);

		commandList->pushResourceBarrier(CD3DX12_RESOURCE_BARRIER::UAV(desc.resource));

		commandList->flushResourceBarriers();
	}

	void GraphicsCommandExecuter::begin()
	{
		commandList->open();

		commandList->setDescriptorHeap(GlobalDescriptorHeap::getResourceHeap()->get(),
		                               GlobalDescriptorHeap::getSamplerHeap()->get());

		if (switchGraphicsPipelineState)
		{
			THROWLOG(LOGERROR() << COLORIZEVAR(switchGraphicsPipelineState)
			                    << "为真，是否未调用 draw/drawIndexed ？");
		}

		cachedRenderTargetFormatsPtrOffset = 0ull;

		cachedNumRenderTargets = 0u;

		cachedDepthStencilFormat = FMT::UNKNOWN;

		cachedPrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_UNDEFINED;

		resetTrackedStates();

		resetRootResources();

		renderTargetHandles.clear();

		renderTargetFormats.clear();

		vertexBufferViews.clear();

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
	}

	void GraphicsCommandExecuter::resetTrackedStates()
	{
		resetPipelineState();

		resetTrackedGraphicsStates();

		resetTrackedComputeStates();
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

	void GraphicsCommandExecuter::pushShaderConstants(const D3D12Core::ShaderType shaderType,
	                                                  const uint32_t* const srcBegin,
	                                                  const uint32_t count)
	{
		shaderConstants[static_cast<uint32_t>(shaderType)].insert(
			shaderConstants[static_cast<uint32_t>(shaderType)].end(), srcBegin, srcBegin + count);
	}

	void GraphicsCommandExecuter::pushShaderResourceDesc(const D3D12Core::ShaderType shaderType,
	                                                     const Resource::ShaderResourceDesc& desc,
	                                                     const uint32_t constantWriteOffset)
	{
		shaderResourceDescs[static_cast<uint32_t>(shaderType)].push_back(
			{ desc.transitionDesc, constantWriteOffset });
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

		resetGraphicsRootSignature();

		resetPrimitiveTopology();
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

	void GraphicsCommandExecuter::resetRootResources()
	{
		for (uint32_t shaderIndex = 0; shaderIndex < static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT);
		     shaderIndex++)
		{
			uint32_t mask = rootConstantResourceValid[shaderIndex];

			while (mask)
			{
				const uint32_t slot = Utils::Math::bitScanForward(mask);

				mask &= mask - 1u;

				const Resource::ShaderResourceDesc::TransitionDesc& desc =
					rootConstantResources[shaderIndex][slot];

				if (desc.type == Resource::ShaderResourceDesc::TransitionDesc::TEXTURE)
				{
					D3D12Resource::Texture* const texture = desc.textureDesc.texture;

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
					D3D12Resource::Buffer* const buffer = desc.bufferDesc.buffer;

					if (buffer)
					{
						D3D12Resource::Buffer* const peerBuffer = buffer->getPeer();

						//所有登记都要作废了，同伴关系也得解除，否则会残留到下一次绑定
						if (peerBuffer)
						{
							peerBuffer->setPeer(nullptr);

							buffer->setPeer(nullptr);
						}

						buffer->getBindingInfo().reset();
					}

					D3D12Resource::Buffer* const counterBuffer = desc.bufferDesc.counterBuffer;

					if (counterBuffer)
					{
						D3D12Resource::Buffer* const peerBuffer = counterBuffer->getPeer();

						//如果 buffer 和 counterBuffer 互为同伴，上面已经解除过了，这里的 getPeer() 会返回 nullptr
						if (peerBuffer)
						{
							peerBuffer->setPeer(nullptr);

							counterBuffer->setPeer(nullptr);
						}

						counterBuffer->getBindingInfo().reset();
					}
				}
			}

			rootConstantResourceValid[shaderIndex] = 0u;

			rootConstantUAVValid[shaderIndex] = 0u;
		}

		uint32_t constantBufferMask = rootConstantBufferResourceValid;

		while (constantBufferMask)
		{
			const uint32_t shaderIndex = Utils::Math::bitScanForward(constantBufferMask);

			constantBufferMask &= constantBufferMask - 1u;

			const Resource::IndexTableDesc::TransitionDesc& indexTableDesc =
				rootConstantBufferResources[shaderIndex];

			//根常量缓冲槽位上的 buffer：普通 CBV 或索引表的 CBuffer
			if (D3D12Resource::Buffer* const buffer = indexTableDesc.cbufferTransitionDesc.buffer)
			{
				D3D12Resource::Buffer* const peerBuffer = buffer->getPeer();

				//所有登记都要作废了，同伴关系也得解除，否则会残留到下一次绑定
				if (peerBuffer)
				{
					peerBuffer->setPeer(nullptr);

					buffer->setPeer(nullptr);
				}

				buffer->getBindingInfo().reset();
			}

			//索引表索引的资源
			if (indexTableDesc.resourceTransitionDescs && indexTableDesc.numResourceTransitionDescs)
			{
				const uint64_t numResourceDescs = *indexTableDesc.numResourceTransitionDescs;

				for (uint64_t descIndex = 0; descIndex < numResourceDescs; descIndex++)
				{
					const Resource::ShaderResourceDesc::TransitionDesc& desc =
						indexTableDesc.resourceTransitionDescs[descIndex];

					if (desc.type == Resource::ShaderResourceDesc::TransitionDesc::TEXTURE)
					{
						D3D12Resource::Texture* const texture = desc.textureDesc.texture;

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
						D3D12Resource::Buffer* const buffer = desc.bufferDesc.buffer;

						if (buffer)
						{
							D3D12Resource::Buffer* const peerBuffer = buffer->getPeer();

							//所有登记都要作废了，同伴关系也得解除，否则会残留到下一次绑定
							if (peerBuffer)
							{
								peerBuffer->setPeer(nullptr);

								buffer->setPeer(nullptr);
							}

							buffer->getBindingInfo().reset();
						}

						D3D12Resource::Buffer* const counterBuffer = desc.bufferDesc.counterBuffer;

						if (counterBuffer)
						{
							D3D12Resource::Buffer* const peerBuffer = counterBuffer->getPeer();

							//如果 buffer 和 counterBuffer 互为同伴，上面已经解除过了，这里的 getPeer() 会返回 nullptr
							if (peerBuffer)
							{
								peerBuffer->setPeer(nullptr);

								counterBuffer->setPeer(nullptr);
							}

							counterBuffer->getBindingInfo().reset();
						}
					}
				}
			}

			rootConstantBufferResources[shaderIndex] = {};
		}

		rootConstantBufferResourceValid = 0u;

		checkBindingInfos.clear();

		dirtyBufferBindingInfos.clear();

		dirtyTextureBindingInfos.clear();

		bufferBindingInfos.clear();

		textureBindingInfos.clear();
	}

	void GraphicsCommandExecuter::flushRenderTargetClearDescs()
	{
		if (renderTargetClearDescs.size())
		{
			for (const RenderTargetClearDesc& desc : renderTargetClearDescs)
			{
				const D3D12_CPU_DESCRIPTOR_HANDLE handle = desc.handle;

				const float* const clearValue = desc.clearValue;

				commandList->clearRenderTarget(handle, clearValue, 0, nullptr);
			}

			renderTargetClearDescs.clear();
		}
	}

	void GraphicsCommandExecuter::resetDepthStencilClearDesc()
	{
		if (depthStencilClearDesc.getFlags())
		{
			commandList->clearDepthStencil(depthStencilClearDesc.getHandle(),
			                               depthStencilClearDesc.getFlags(),
			                               depthStencilClearDesc.getDepth(),
			                               depthStencilClearDesc.getStencil(),
			                               0,
			                               nullptr);

			depthStencilClearDesc.reset();
		}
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
		//这些检测只能预防第一次，剩余情况只能靠 D3D12 调试层，Release模式下不检测
#ifdef _DEBUG
		if (graphicsRootSignature == nullptr)
		{
			THROWLOG(LOGERROR() << "没有检测到图形根签名绑定，是否忘记设置管线状态？");
		}
#endif // _DEBUG

		return graphicsRootSignature;
	}

	const D3D12Core::RootSignature* GraphicsCommandExecuter::getComputeRootSignature() const
	{
		//这些检测只能预防第一次，剩余情况只能靠 D3D12 调试层，Release模式下不检测
#ifdef _DEBUG
		if (computeRootSignature == nullptr)
		{
			THROWLOG(LOGERROR() << "没有检测到计算根签名绑定，是否忘记设置管线状态？");
		}
#endif // _DEBUG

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

	void GraphicsCommandExecuter::setResourceState(const Resource::VertexBufferDesc::TransitionDesc& desc)
	{
		commandList->trackAndSetResourceState(desc.buffer, D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);
	}

	void GraphicsCommandExecuter::setResourceState(const Resource::IndexBufferDesc::TransitionDesc& desc)
	{
		commandList->trackAndSetResourceState(desc.buffer, D3D12_RESOURCE_STATE_INDEX_BUFFER);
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
		if (switchGraphicsPipelineState)
		{
			if (!graphicsState)
			{
				THROWLOG(LOGERROR() << "draw 前必须设置图形管线状态");
			}

			//这些检测只能预防第一次，剩余情况只能靠 D3D12 调试层
#ifdef _DEBUG
			if (!cachedNumRenderTargets && cachedDepthStencilFormat == FMT::UNKNOWN)
			{
				THROWLOG(LOGERROR() << "侦测到必要的" << TOSTRING(setRenderTargets) << "指令未调用");
			}

			if (cachedPrimitiveTopologyType == D3D12_PRIMITIVE_TOPOLOGY_TYPE_UNDEFINED)
			{
				THROWLOG(LOGERROR() << "侦测到必要的" << TOSTRING(setPrimitiveTopology) << "指令未调用");
			}
#endif

			graphicsState->updatePipelineState(renderTargetFormats.data() +
			                                       cachedRenderTargetFormatsPtrOffset,
			                                   cachedNumRenderTargets,
			                                   cachedDepthStencilFormat,
			                                   cachedPrimitiveTopologyType);

			setPipelineState(graphicsState->getPipelineState());

			switchGraphicsPipelineState = false;
		}

		flushBindingInfos();

		commandList->flushResourceBarriers();

		flushRootConstantBufferDescs<true>();

		flushRenderTargetClearDescs();

		resetDepthStencilClearDesc();
	}

	void GraphicsCommandExecuter::prepareDispatchCallResources()
	{
		if (computeState == nullptr)
		{
			THROWLOG(LOGERROR() << "dispatch 前必须设置计算管线状态");
		}

		flushBindingInfos();

		commandList->flushResourceBarriers();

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

	void GraphicsCommandExecuter::resetComputeRootSignature()
	{
		computeRootSignature = nullptr;

		resetRootParameterCache<false>();
	}

	void GraphicsCommandExecuter::constantsWriteCheck(const D3D12Core::ShaderType shaderType,
	                                                  const uint32_t numWrite,
	                                                  const uint32_t offset) const
	{
		uint32_t numShaderConstants = 0u;

		switch (shaderType)
		{
		case D3D12Core::ShaderType::VERTEX:
		case D3D12Core::ShaderType::HULL:
		case D3D12Core::ShaderType::DOMAIN:
		case D3D12Core::ShaderType::GEOMETRY:
		case D3D12Core::ShaderType::PIXEL:
		case D3D12Core::ShaderType::AMPLIFICATION:
		case D3D12Core::ShaderType::MESH:
			numShaderConstants = getGraphicsRootSignature()->getNumShaderConstants(shaderType);
			break;
		case D3D12Core::ShaderType::COMPUTE:
			numShaderConstants = getComputeRootSignature()->getNumShaderConstants(shaderType);
			break;
		default:
			break;
		}

		if (numShaderConstants < numWrite + offset)
		{
			std::string shaderName = "";

			switch (shaderType)
			{
			case D3D12Core::ShaderType::VERTEX:
				shaderName = "顶点着色器";
				break;
			case D3D12Core::ShaderType::HULL:
				shaderName = "外壳着色器";
				break;
			case D3D12Core::ShaderType::DOMAIN:
				shaderName = "域着色器";
				break;
			case D3D12Core::ShaderType::GEOMETRY:
				shaderName = "几何着色器";
				break;
			case D3D12Core::ShaderType::PIXEL:
				shaderName = "像素着色器";
				break;
			case D3D12Core::ShaderType::COMPUTE:
				shaderName = "计算着色器";
				break;
			case D3D12Core::ShaderType::AMPLIFICATION:
				shaderName = "放大着色器";
				break;
			case D3D12Core::ShaderType::MESH:
				shaderName = "网格着色器";
				break;
			default:
				break;
			}

			THROWLOG(LOGERROR() << "侦测到常量写入终止位置" << offset + numWrite - 1u << "越界" << shaderName
			                    << "的常量写入终止位置最高为" << numShaderConstants - 1u);
		}
	}

	void GraphicsCommandExecuter::bindRootConstantSlot(
		const D3D12Core::ShaderType shaderType,
		const uint32_t slot,
		const Resource::ShaderResourceDesc::TransitionDesc& desc)
	{
		{
			const uint32_t shaderIndex = static_cast<uint32_t>(shaderType);

			rootConstantResources[shaderIndex][slot] = desc;

			rootConstantResourceValid[shaderIndex] |= 1u << slot;

			if (desc.state == Resource::ShaderResourceDesc::TransitionDesc::UAV)
			{
				rootConstantUAVValid[shaderIndex] |= 1u << slot;
			}
			else
			{
				rootConstantUAVValid[shaderIndex] &= ~(1u << slot);
			}
		}

		if (desc.state == Resource::ShaderResourceDesc::TransitionDesc::CBV)
		{
			const ShaderBindingInfo::Usage targetUsage = ShaderBindingInfo::Usage::CBV;

			D3D12Resource::Buffer* const buffer = desc.bufferDesc.buffer;

			//作为 CBV 使用的话，buffer 有可能为 nullptr
			if (buffer)
			{
				if (buffer->getPeer())
				{
					D3D12Resource::Buffer* const peerBuffer = buffer->getPeer();

					ShaderBindingInfo& peerBindingInfo = peerBuffer->getBindingInfo();

					//这里判断有点冗余，先保留这个判断语句
					//如果使用者的当前用途为 UAV，那么得将其从已登记的着色器资源中移除
					if (peerBindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
					    peerBindingInfo.getCurrentUsage() != targetUsage)
					{
						unbindResourceFromCurrentUsage(&peerBindingInfo);
					}

					// 清除同伴关系
					buffer->setPeer(nullptr);

					peerBuffer->setPeer(nullptr);
				}

				ShaderBindingInfo& bindingInfo = buffer->getBindingInfo();

				if (bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
				    bindingInfo.getCurrentUsage() != targetUsage)
				{
					unbindResourceFromCurrentUsage(&bindingInfo);
				}

				const bool enqueue = bindingInfo.bindAsRootConstantResource(shaderType, slot, targetUsage);

				if (enqueue)
				{
					bufferBindingInfos.push_back({ buffer, &bindingInfo });
				}
			}
		}
		else if (desc.state == Resource::ShaderResourceDesc::TransitionDesc::SRV)
		{
			const ShaderBindingInfo::Usage targetUsage = ShaderBindingInfo::Usage::SRV;

			if (desc.type == Resource::ShaderResourceDesc::TransitionDesc::BUFFER)
			{
				D3D12Resource::Buffer* const buffer = desc.bufferDesc.buffer;

				//当 buffer 作为 SRV 被使用时，如果它有同伴，就意味着它要不是 buffer 要不就是 counter buffer，且两个 buffer 的当前用途都为 UAV
				if (buffer->getPeer())
				{
					D3D12Resource::Buffer* const peerBuffer = buffer->getPeer();

					ShaderBindingInfo& peerBindingInfo = peerBuffer->getBindingInfo();

					//这里判断有点冗余，先保留这个判断语句
					//如果使用者的当前用途为 UAV，那么得将其从已登记的着色器资源中移除
					if (peerBindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
					    peerBindingInfo.getCurrentUsage() != targetUsage)
					{
						unbindResourceFromCurrentUsage(&peerBindingInfo);
					}

					// 清除同伴关系
					buffer->setPeer(nullptr);

					peerBuffer->setPeer(nullptr);
				}

				ShaderBindingInfo& bindingInfo = buffer->getBindingInfo();

				if (bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
				    bindingInfo.getCurrentUsage() != targetUsage)
				{
					unbindResourceFromCurrentUsage(&bindingInfo);
				}

				const bool enqueue = bindingInfo.bindAsRootConstantResource(shaderType, slot, targetUsage);

				if (enqueue)
				{
					bufferBindingInfos.push_back({ buffer, &bindingInfo });
				}
			}
			else if (desc.type == Resource::ShaderResourceDesc::TransitionDesc::TEXTURE)
			{
				D3D12Resource::Texture* const texture = desc.textureDesc.texture;

				const uint32_t targetMipslice = desc.textureDesc.mipSlice;

				if (targetMipslice == D3D12Resource::D3D12_TRANSITION_ALL_MIPLEVELS)
				{
					if (texture->getMipLevels() > 1)
					{
						for (uint32_t mipSlice = 0; mipSlice < texture->getMipLevels(); mipSlice++)
						{
							ShaderBindingInfo& bindingInfo = texture->getMipBindingInfo(mipSlice);

							if (bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
							    bindingInfo.getCurrentUsage() != targetUsage)
							{
								unbindResourceFromCurrentUsage(&bindingInfo);
							}

							const bool enqueue =
								bindingInfo.bindAsRootConstantResource(shaderType, slot, targetUsage);

							if (enqueue)
							{
								textureBindingInfos.push_back({ texture, mipSlice, &bindingInfo });
							}
						}
					}

					ShaderBindingInfo& bindingInfo = texture->getAllBindingInfo();

					// miplevel 为 1 时，texture 会退化为只持有一个 allBindingInfo，因此这里需要有个分支处理这种情况
					// miplelve 大于 1 时，分支内的逻辑不可达，因为全绑定信息在这种情况下的当前用法只能是 NONE 或者 SRV（targetUsage）
					if (bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
					    bindingInfo.getCurrentUsage() != targetUsage)
					{
						unbindResourceFromCurrentUsage(&bindingInfo);
					}

					const bool enqueue =
						bindingInfo.bindAsRootConstantResource(shaderType, slot, targetUsage);

					if (enqueue)
					{
						textureBindingInfos.push_back({ texture, targetMipslice, &bindingInfo });
					}
				}
				else
				{
					ShaderBindingInfo& bindingInfo = texture->getMipBindingInfo(targetMipslice);

					if (bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
					    bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::SRV)
					{
						unbindResourceFromCurrentUsage(&bindingInfo);
					}

					const bool enqueue =
						bindingInfo.bindAsRootConstantResource(shaderType, slot, targetUsage);

					if (enqueue)
					{
						textureBindingInfos.push_back({ texture, targetMipslice, &bindingInfo });
					}
				}
			}
		}
		else if (desc.state == Resource::ShaderResourceDesc::TransitionDesc::UAV)
		{
			const ShaderBindingInfo::Usage targetUsage = ShaderBindingInfo::Usage::UAV;

			if (desc.type == Resource::ShaderResourceDesc::TransitionDesc::BUFFER)
			{
				D3D12Resource::Buffer* const buffer = desc.bufferDesc.buffer;

				D3D12Resource::Buffer* const counterBuffer = desc.bufferDesc.counterBuffer;

				{
					ShaderBindingInfo& bindingInfo = buffer->getBindingInfo();

					if (bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
					    bindingInfo.getCurrentUsage() != targetUsage)
					{
						unbindResourceFromCurrentUsage(&bindingInfo);
					}

					const bool enqueue =
						bindingInfo.bindAsRootConstantResource(shaderType, slot, targetUsage);

					if (enqueue)
					{
						bufferBindingInfos.push_back({ buffer, &bindingInfo });
					}

					if (counterBuffer)
					{
						counterBuffer->setPeer(buffer);
					}
				}

				if (counterBuffer)
				{
					ShaderBindingInfo& bindingInfo = counterBuffer->getBindingInfo();

					if (bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
					    bindingInfo.getCurrentUsage() != targetUsage)
					{
						unbindResourceFromCurrentUsage(&bindingInfo);
					}

					const bool enqueue =
						bindingInfo.bindAsRootConstantResource(shaderType, slot, targetUsage);

					if (enqueue)
					{
						bufferBindingInfos.push_back({ counterBuffer, &bindingInfo });
					}

					buffer->setPeer(counterBuffer);
				}
			}
			else if (desc.type == Resource::ShaderResourceDesc::TransitionDesc::TEXTURE)
			{
				D3D12Resource::Texture* const texture = desc.textureDesc.texture;

				if (texture->getMipLevels() > 1)
				{
					ShaderBindingInfo& bindingInfo = texture->getAllBindingInfo();

					//当 texture 的 miplevel 大于 1 时，如果全绑定信息有当前的用法，那么它的用法一定为 SRV，且所有 mipslice 的当前用法也一定为 SRV
					//因此先将所有 mip 从全绑定信息绑定的槽位上解绑，然后再解绑全绑定信息
					if (bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
					    bindingInfo.getCurrentUsage() != targetUsage)
					{
						for (uint32_t shaderIndex = 0;
						     shaderIndex < static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT);
						     shaderIndex++)
						{
							const uint32_t slotMask =
								bindingInfo.getSlotMask(static_cast<D3D12Core::ShaderType>(shaderIndex));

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

						unbindResourceFromCurrentUsage(&bindingInfo);
					}
				}

				const uint32_t targetMipslice = desc.textureDesc.mipSlice;

				ShaderBindingInfo& bindingInfo = texture->getMipBindingInfo(targetMipslice);

				if (bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
				    bindingInfo.getCurrentUsage() != targetUsage)
				{
					unbindResourceFromCurrentUsage(&bindingInfo);
				}

				const bool enqueue = bindingInfo.bindAsRootConstantResource(shaderType, slot, targetUsage);

				if (enqueue)
				{
					textureBindingInfos.push_back({ texture, targetMipslice, &bindingInfo });
				}
			}
		}
	}

	void GraphicsCommandExecuter::unbindFromRootConstantSlot(const D3D12Core::ShaderType shaderType,
	                                                         const uint32_t slot)
	{
		const uint32_t shaderIndex = static_cast<uint32_t>(shaderType);

		if (!(rootConstantResourceValid[shaderIndex] & (1u << slot)))
		{
			return;
		}

		const Resource::ShaderResourceDesc::TransitionDesc& oldDesc =
			rootConstantResources[shaderIndex][slot];

		if (oldDesc.type == Resource::ShaderResourceDesc::TransitionDesc::TEXTURE)
		{
			D3D12Resource::Texture* const texture = oldDesc.textureDesc.texture;

			const uint32_t mipSlice = oldDesc.textureDesc.mipSlice;

			if (mipSlice == D3D12Resource::D3D12_TRANSITION_ALL_MIPLEVELS)
			{
				if (texture->getMipLevels() > 1)
				{
					for (uint32_t mip = 0; mip < texture->getMipLevels(); mip++)
					{
						ShaderBindingInfo& mipInfo = texture->getMipBindingInfo(mip);

						if (mipInfo.unbindFromRootConstantSlot(shaderType, slot))
						{
							checkBindingInfos.push_back(&mipInfo);
						}
					}
				}

				ShaderBindingInfo& allInfo = texture->getAllBindingInfo();

				if (allInfo.unbindFromRootConstantSlot(shaderType, slot))
				{
					checkBindingInfos.push_back(&allInfo);
				}
			}
			else
			{
				ShaderBindingInfo& mipInfo = texture->getMipBindingInfo(mipSlice);

				if (mipInfo.unbindFromRootConstantSlot(shaderType, slot))
				{
					checkBindingInfos.push_back(&mipInfo);
				}
			}
		}
		else
		{
			D3D12Resource::Buffer* const buffer = oldDesc.bufferDesc.buffer;

			D3D12Resource::Buffer* const counterBuffer = oldDesc.bufferDesc.counterBuffer;

			if (buffer)
			{
				ShaderBindingInfo& info = buffer->getBindingInfo();

				if (info.unbindFromRootConstantSlot(shaderType, slot))
				{
					checkBindingInfos.push_back(&info);
				}
			}

			if (counterBuffer)
			{
				ShaderBindingInfo& info = counterBuffer->getBindingInfo();

				if (info.unbindFromRootConstantSlot(shaderType, slot))
				{
					checkBindingInfos.push_back(&info);
				}
			}
		}

		rootConstantResourceValid[shaderIndex] &= ~(1u << slot);

		rootConstantUAVValid[shaderIndex] &= ~(1u << slot);
	}

	void GraphicsCommandExecuter::bindRootConstantBuffer(
		const D3D12Core::ShaderType shaderType,
		const Resource::ConstantBufferDesc::TransitionDesc& desc)
	{
		{
			const uint32_t shaderIndex = static_cast<uint32_t>(shaderType);

			rootConstantBufferResources[shaderIndex].cbufferTransitionDesc = desc;

			rootConstantBufferResources[shaderIndex].resourceTransitionDescs = nullptr;

			rootConstantBufferResources[shaderIndex].numResourceTransitionDescs = 0;

			rootConstantBufferResources[shaderIndex].uavDescMask = 0;

			rootConstantBufferResourceValid |= 1u << shaderIndex;
		}

		D3D12Resource::Buffer* const buffer = desc.buffer;

		if (buffer)
		{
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

			rootConstantBufferResources[shaderIndex] = desc;

			rootConstantBufferResourceValid |= 1u << shaderIndex;
		}

		//索引表本身也是绑定在根常量缓冲槽位上的资源
		if (D3D12Resource::Buffer* const cbuffer = desc.cbufferTransitionDesc.buffer)
		{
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
			const Resource::ShaderResourceDesc::TransitionDesc& resourceDesc =
				resourceDescs[descIndex];

			if (resourceDesc.state == Resource::ShaderResourceDesc::TransitionDesc::CBV)
			{
				const ShaderBindingInfo::Usage targetUsage = ShaderBindingInfo::Usage::CBV;

				D3D12Resource::Buffer* const buffer = resourceDesc.bufferDesc.buffer;

				//作为 CBV 使用的话，buffer 有可能为 nullptr
				if (buffer)
				{
					if (buffer->getPeer())
					{
						D3D12Resource::Buffer* const peerBuffer = buffer->getPeer();

						ShaderBindingInfo& peerBindingInfo = peerBuffer->getBindingInfo();

						//这里判断有点冗余，先保留这个判断语句
						//如果使用者的当前用途为 UAV，那么得将其从已登记的着色器资源中移除
						if (peerBindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
						    peerBindingInfo.getCurrentUsage() != targetUsage)
						{
							unbindResourceFromCurrentUsage(&peerBindingInfo);
						}

						// 清除同伴关系
						buffer->setPeer(nullptr);

						peerBuffer->setPeer(nullptr);
					}

					ShaderBindingInfo& bindingInfo = buffer->getBindingInfo();

					if (bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
					    bindingInfo.getCurrentUsage() != targetUsage)
					{
						unbindResourceFromCurrentUsage(&bindingInfo);
					}

					const bool enqueue = bindingInfo.bindAsIndexTableResource(shaderType, targetUsage);

					if (enqueue)
					{
						bufferBindingInfos.push_back({ buffer, &bindingInfo });
					}
				}
			}
			else if (resourceDesc.state == Resource::ShaderResourceDesc::TransitionDesc::SRV)
			{
				const ShaderBindingInfo::Usage targetUsage = ShaderBindingInfo::Usage::SRV;

				if (resourceDesc.type == Resource::ShaderResourceDesc::TransitionDesc::BUFFER)
				{
					D3D12Resource::Buffer* const buffer = resourceDesc.bufferDesc.buffer;

					//当 buffer 作为 SRV 被使用时，如果它有同伴，就意味着它要不是 buffer 要不就是 counter buffer，且两个 buffer 的当前用途都为 UAV
					if (buffer->getPeer())
					{
						D3D12Resource::Buffer* const peerBuffer = buffer->getPeer();

						ShaderBindingInfo& peerBindingInfo = peerBuffer->getBindingInfo();

						//这里判断有点冗余，先保留这个判断语句
						//如果使用者的当前用途为 UAV，那么得将其从已登记的着色器资源中移除
						if (peerBindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
						    peerBindingInfo.getCurrentUsage() != targetUsage)
						{
							unbindResourceFromCurrentUsage(&peerBindingInfo);
						}

						// 清除同伴关系
						buffer->setPeer(nullptr);

						peerBuffer->setPeer(nullptr);
					}

					ShaderBindingInfo& bindingInfo = buffer->getBindingInfo();

					if (bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
					    bindingInfo.getCurrentUsage() != targetUsage)
					{
						unbindResourceFromCurrentUsage(&bindingInfo);
					}

					const bool enqueue = bindingInfo.bindAsIndexTableResource(shaderType, targetUsage);

					if (enqueue)
					{
						bufferBindingInfos.push_back({ buffer, &bindingInfo });
					}
				}
				else if (resourceDesc.type == Resource::ShaderResourceDesc::TransitionDesc::TEXTURE)
				{
					D3D12Resource::Texture* const texture = resourceDesc.textureDesc.texture;

					const uint32_t targetMipslice = resourceDesc.textureDesc.mipSlice;

					if (targetMipslice == D3D12Resource::D3D12_TRANSITION_ALL_MIPLEVELS)
					{
						if (texture->getMipLevels() > 1)
						{
							for (uint32_t mipSlice = 0; mipSlice < texture->getMipLevels(); mipSlice++)
							{
								ShaderBindingInfo& bindingInfo = texture->getMipBindingInfo(mipSlice);

								if (bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
								    bindingInfo.getCurrentUsage() != targetUsage)
								{
									unbindResourceFromCurrentUsage(&bindingInfo);
								}

								const bool enqueue =
									bindingInfo.bindAsIndexTableResource(shaderType, targetUsage);

								if (enqueue)
								{
									textureBindingInfos.push_back({ texture, mipSlice, &bindingInfo });
								}
							}
						}

						ShaderBindingInfo& bindingInfo = texture->getAllBindingInfo();

						// miplevel 为 1 时，texture 会退化为只持有一个 allBindingInfo，因此这里需要有个分支处理这种情况
						// miplelve 大于 1 时，分支内的逻辑不可达，因为全绑定信息在这种情况下的当前用法只能是 NONE 或者 SRV（targetUsage）
						if (bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
						    bindingInfo.getCurrentUsage() != targetUsage)
						{
							unbindResourceFromCurrentUsage(&bindingInfo);
						}

						const bool enqueue = bindingInfo.bindAsIndexTableResource(shaderType, targetUsage);

						if (enqueue)
						{
							textureBindingInfos.push_back({ texture, targetMipslice, &bindingInfo });
						}
					}
					else
					{
						ShaderBindingInfo& bindingInfo = texture->getMipBindingInfo(targetMipslice);

						if (bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
						    bindingInfo.getCurrentUsage() != targetUsage)
						{
							unbindResourceFromCurrentUsage(&bindingInfo);
						}

						const bool enqueue = bindingInfo.bindAsIndexTableResource(shaderType, targetUsage);

						if (enqueue)
						{
							textureBindingInfos.push_back({ texture, targetMipslice, &bindingInfo });
						}
					}
				}
			}
			else if (resourceDesc.state == Resource::ShaderResourceDesc::TransitionDesc::UAV)
			{
				const ShaderBindingInfo::Usage targetUsage = ShaderBindingInfo::Usage::UAV;

				if (resourceDesc.type == Resource::ShaderResourceDesc::TransitionDesc::BUFFER)
				{
					D3D12Resource::Buffer* const buffer = resourceDesc.bufferDesc.buffer;

					D3D12Resource::Buffer* const counterBuffer = resourceDesc.bufferDesc.counterBuffer;

					{
						ShaderBindingInfo& bindingInfo = buffer->getBindingInfo();

						if (bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
						    bindingInfo.getCurrentUsage() != targetUsage)
						{
							unbindResourceFromCurrentUsage(&bindingInfo);
						}

						const bool enqueue =
							bindingInfo.bindAsIndexTableResource(shaderType, targetUsage);

						if (enqueue)
						{
							bufferBindingInfos.push_back({ buffer, &bindingInfo });
						}

						if (counterBuffer)
						{
							counterBuffer->setPeer(buffer);
						}
					}

					if (counterBuffer)
					{
						ShaderBindingInfo& bindingInfo = counterBuffer->getBindingInfo();

						if (bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
						    bindingInfo.getCurrentUsage() != targetUsage)
						{
							unbindResourceFromCurrentUsage(&bindingInfo);
						}

						const bool enqueue =
							bindingInfo.bindAsIndexTableResource(shaderType, targetUsage);

						if (enqueue)
						{
							bufferBindingInfos.push_back({ counterBuffer, &bindingInfo });
						}

						buffer->setPeer(counterBuffer);
					}
				}
				else if (resourceDesc.type == Resource::ShaderResourceDesc::TransitionDesc::TEXTURE)
				{
					D3D12Resource::Texture* const texture = resourceDesc.textureDesc.texture;

					if (texture->getMipLevels() > 1)
					{
						ShaderBindingInfo& bindingInfo = texture->getAllBindingInfo();

						//当 texture 的 miplevel 大于 1 时，如果全绑定信息有当前的用法，那么它的用法一定为 SRV，且所有 mipslice 的当前用法也一定为 SRV
						//因此先将所有 mip 从全绑定信息绑定的槽位上解绑，然后再解绑全绑定信息
						if (bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
						    bindingInfo.getCurrentUsage() != targetUsage)
						{
							for (uint32_t shaderIndex = 0;
							     shaderIndex < static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT);
							     shaderIndex++)
							{
								const uint32_t slotMask =
									bindingInfo.getSlotMask(static_cast<D3D12Core::ShaderType>(shaderIndex));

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

							unbindResourceFromCurrentUsage(&bindingInfo);
						}
					}

					const uint32_t targetMipslice = resourceDesc.textureDesc.mipSlice;

					ShaderBindingInfo& bindingInfo = texture->getMipBindingInfo(targetMipslice);

					if (bindingInfo.getCurrentUsage() != ShaderBindingInfo::Usage::NONE &&
					    bindingInfo.getCurrentUsage() != targetUsage)
					{
						unbindResourceFromCurrentUsage(&bindingInfo);
					}

					const bool enqueue = bindingInfo.bindAsIndexTableResource(shaderType, targetUsage);

					if (enqueue)
					{
						textureBindingInfos.push_back({ texture, targetMipslice, &bindingInfo });
					}
				}
			}
		}
	}

	void GraphicsCommandExecuter::unbindRootConstantBuffer(const D3D12Core::ShaderType shaderType)
	{
		const uint32_t shaderIndex = static_cast<uint32_t>(shaderType);

		if (!(rootConstantBufferResourceValid & (1u << shaderIndex)))
		{
			return;
		}

		const Resource::IndexTableDesc::TransitionDesc& oldDesc =
			rootConstantBufferResources[shaderIndex];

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
				const Resource::ShaderResourceDesc::TransitionDesc& resourceDesc =
					resourceDescs[descIndex];

				if (resourceDesc.type == Resource::ShaderResourceDesc::TransitionDesc::TEXTURE)
				{
					D3D12Resource::Texture* const texture = resourceDesc.textureDesc.texture;

					const uint32_t mipSlice = resourceDesc.textureDesc.mipSlice;

					if (mipSlice == D3D12Resource::D3D12_TRANSITION_ALL_MIPLEVELS)
					{
						if (texture->getMipLevels() > 1)
						{
							for (uint32_t mip = 0; mip < texture->getMipLevels(); mip++)
							{
								ShaderBindingInfo& mipInfo = texture->getMipBindingInfo(mip);

								if (mipInfo.unbindFromIndexTable(shaderType))
								{
									checkBindingInfos.push_back(&mipInfo);
								}
							}
						}

						ShaderBindingInfo& allInfo = texture->getAllBindingInfo();

						if (allInfo.unbindFromIndexTable(shaderType))
						{
							checkBindingInfos.push_back(&allInfo);
						}
					}
					else
					{
						ShaderBindingInfo& mipInfo = texture->getMipBindingInfo(mipSlice);

						if (mipInfo.unbindFromIndexTable(shaderType))
						{
							checkBindingInfos.push_back(&mipInfo);
						}
					}
				}
				else
				{
					D3D12Resource::Buffer* const buffer = resourceDesc.bufferDesc.buffer;

					D3D12Resource::Buffer* const counterBuffer = resourceDesc.bufferDesc.counterBuffer;

					if (buffer)
					{
						ShaderBindingInfo& bindingInfo = buffer->getBindingInfo();

						if (bindingInfo.unbindFromIndexTable(shaderType))
						{
							checkBindingInfos.push_back(&bindingInfo);
						}
					}

					if (counterBuffer)
					{
						ShaderBindingInfo& bindingInfo = counterBuffer->getBindingInfo();

						if (bindingInfo.unbindFromIndexTable(shaderType))
						{
							checkBindingInfos.push_back(&bindingInfo);
						}
					}
				}
			}
		}

		//必须整体清空，否则下一次绑定普通常量缓冲时残留的 uavDescMask 会让 insertUAVBarriers 做出不合理的状态转变
		rootConstantBufferResources[shaderIndex] = {};

		rootConstantBufferResourceValid &= ~(1u << shaderIndex);

		//该着色器阶段的根常量缓冲已失效，需要让 draw / dispatch 前的收尾逻辑把对应根参数置 0
		uint32_t rootParameterIndex = UINT32_MAX;

		switch (shaderType)
		{
		case D3D12Core::ShaderType::VERTEX:
			rootParameterIndex = getGraphicsRootSignature()->getVSConstantBufferParameterIndex();
			break;
		case D3D12Core::ShaderType::HULL:
			rootParameterIndex = getGraphicsRootSignature()->getHSConstantBufferParameterIndex();
			break;
		case D3D12Core::ShaderType::DOMAIN:
			rootParameterIndex = getGraphicsRootSignature()->getDSConstantBufferParameterIndex();
			break;
		case D3D12Core::ShaderType::GEOMETRY:
			rootParameterIndex = getGraphicsRootSignature()->getGSConstantBufferParameterIndex();
			break;
		case D3D12Core::ShaderType::PIXEL:
			rootParameterIndex = getGraphicsRootSignature()->getPSConstantBufferParameterIndex();
			break;
		case D3D12Core::ShaderType::COMPUTE:
			rootParameterIndex = getComputeRootSignature()->getCSConstantBufferParameterIndex();
			break;
		case D3D12Core::ShaderType::AMPLIFICATION:
			rootParameterIndex = getGraphicsRootSignature()->getASConstantBufferParameterIndex();
			break;
		case D3D12Core::ShaderType::MESH:
			rootParameterIndex = getGraphicsRootSignature()->getMSConstantBufferParameterIndex();
			break;
		default:
			break;
		}

		if (rootParameterIndex != UINT32_MAX)
		{
			if (shaderType == D3D12Core::ShaderType::COMPUTE)
			{
				pendingResetComputeRootCBVMask |= 1ull << rootParameterIndex;
			}
			else
			{
				pendingResetGraphicsRootCBVMask |= 1ull << rootParameterIndex;
			}
		}
	}

	void GraphicsCommandExecuter::unbindResourceFromCurrentUsage(ShaderBindingInfo* const bindingInfo)
	{
		const ShaderBindingInfo::Usage currentUsage = bindingInfo->getCurrentUsage();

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
				const uint32_t mask =
					bindingInfo->unbindFromRootConstant(static_cast<D3D12Core::ShaderType>(shaderIndex));

				rootConstantResourceValid[shaderIndex] &= ~mask;

				rootConstantUAVValid[shaderIndex] &= ~mask;
			}

			//用法如果为 CBV，那么也可能绑定在着色器的根常量缓冲槽位上
			if (bindingInfo->getCurrentUsage() == ShaderBindingInfo::Usage::CBV)
			{
				uint8_t constantBufferMask = bindingInfo->unbindFromRootConstantBuffer();

				while (constantBufferMask)
				{
					const uint32_t otherShaderIndex =
						Utils::Math::bitScanForward(constantBufferMask);

					constantBufferMask &= constantBufferMask - 1u;

					//走完整路径，否则该阶段的索引表资源和登记会残留
					unbindRootConstantBuffer(
						static_cast<D3D12Core::ShaderType>(otherShaderIndex));
				}
			}
		}

		bindingInfo->resetCurrentUsage();
	}

	void GraphicsCommandExecuter::insertUAVBarriers()
	{
		//暴力扫 UAV Mask 就行，列表难维护，需要添加、删除、顺序遍历
		for (uint32_t shaderIndex = 0; shaderIndex < static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT);
		     shaderIndex++)
		{
			uint32_t mask = rootConstantUAVValid[shaderIndex];

			while (mask)
			{
				const uint32_t slot = Utils::Math::bitScanForward(mask);

				mask &= mask - 1u;

				const Resource::ShaderResourceDesc::TransitionDesc& desc =
					rootConstantResources[shaderIndex][slot];

				if (desc.state != Resource::ShaderResourceDesc::TransitionDesc::UAV)
				{
					continue;
				}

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
			}
		}

		//索引表里的 UAV 同样需要插入屏障
		//这里也是暴力扫索引表维护的 UAV Mask
		for (uint32_t shaderIndex = 0; shaderIndex < static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT);
		     shaderIndex++)
		{
			if (!(rootConstantBufferResourceValid & (1u << shaderIndex)))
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
						commandList->trackAndSetResourceState(buffer,
						                                      D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
					}

					if (D3D12Resource::Buffer* const counterBuffer = desc.bufferDesc.counterBuffer)
					{
						commandList->trackAndSetResourceState(counterBuffer,
						                                      D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
					}
				}
				else if (D3D12Resource::Texture* const texture = desc.textureDesc.texture)
				{
					commandList->trackAndSetResourceState(texture,
					                                      desc.textureDesc.mipSlice,
					                                      D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
				}
			}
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

	void GraphicsCommandExecuter::DepthStencilClearDesc::setHandle(
		const D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle) noexcept
	{
		handle = cpuHandle;
	}

	void GraphicsCommandExecuter::DepthStencilClearDesc::setClearData(const D3D12_CLEAR_FLAGS clearFlags,
	                                                                  const float clearDepth,
	                                                                  const uint8_t clearStencil) noexcept
	{
		flags = clearFlags;

		depth = clearDepth;

		stencil = clearStencil;
	}

	void GraphicsCommandExecuter::DepthStencilClearDesc::reset() noexcept
	{
		flags = 0;
	}

	D3D12_CPU_DESCRIPTOR_HANDLE GraphicsCommandExecuter::DepthStencilClearDesc::getHandle() const noexcept
	{
		return handle;
	}

	D3D12_CLEAR_FLAGS GraphicsCommandExecuter::DepthStencilClearDesc::getFlags() const noexcept
	{
		return static_cast<D3D12_CLEAR_FLAGS>(flags);
	}

	float GraphicsCommandExecuter::DepthStencilClearDesc::getDepth() const noexcept
	{
		return depth;
	}

	uint8_t GraphicsCommandExecuter::DepthStencilClearDesc::getStencil() const noexcept
	{
		return stencil;
	}

}
