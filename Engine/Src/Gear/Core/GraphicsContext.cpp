#include <Gear/Core/GraphicsContext.h>

#include <Gear/Core/RenderEngine.h>

#include <Gear/Core/Graphics.h>

#include <Gear/Core/TOPOLOGY.h>

#include <Gear/Utils/Math.h>

#include <Gear/Core/GraphicsCommand/ClearDepthStencilCommandBase.h>

#include <Gear/Core/GraphicsCommand/ClearRenderTargetCommandBase.h>

#include <Gear/Core/GraphicsCommand/ClearUnorderedAccessCommandBase.h>

#include <Gear/Core/GraphicsCommand/DispatchCommandBase.h>

#include <Gear/Core/GraphicsCommand/DrawCommandBase.h>

#include <Gear/Core/GraphicsCommand/SetIndexBufferCommand.h>

#include <Gear/Core/GraphicsCommand/SetPipelineStateCommandBase.h>

#include <Gear/Core/GraphicsCommand/SetPrimitiveTopologyCommand.h>

#include <Gear/Core/GraphicsCommand/SetRenderStateCommands.h>

#include <Gear/Core/GraphicsCommand/SetScissorRectCommand.h>

#include <Gear/Core/D3D12Core/RenderStatePool.h>

#include <Gear/Core/GraphicsCommand/SetViewportCommand.h>

#include <Gear/Core/GraphicsCommand/UpdateBufferCommand.h>

#include <Gear/Core/GraphicsCommand/UpdateTextureCommand.h>

namespace Gear::Core
{

	GraphicsContext::GraphicsContext() :
		graphicsCommandExecuter(makeUnique<GraphicsCommandExecuter>()),
		pendingBlendStateId(D3D12Core::INVALID_STATE_ID),
		pendingRasterizerStateId(D3D12Core::INVALID_STATE_ID),
		pendingDepthStencilStateId(D3D12Core::INVALID_STATE_ID),
		blendStateDirty(false),
		rasterizerStateDirty(false),
		depthStencilStateDirty(false),
		pendingGraphicsState(nullptr),
		pendingComputeState(nullptr)
	{
	}

	GraphicsContext::~GraphicsContext()
	{
	}

	void GraphicsContext::updateBuffer(const Resource::BufferUpdateResources& updateResources,
	                                   const void* const data,
	                                   const uint32_t size)
	{
		if (size == 0u)
		{
#ifdef _DEBUG
			LOGWARNING() << "侦测到更新缓冲的大小为0，已丢弃本次更新";
#endif

			return;
		}

		const uint64_t uploadHeapSize = updateResources.uploadHeap->getSize();

		if (size > uploadHeapSize)
		{
			THROWLOG(LOGERROR() << "侦测到更新缓冲的大小" << size << "超出上传堆的大小" << uploadHeapSize);
		}

		updateResources.uploadHeap->update(0, data, size);

		const Resource::BufferUpdateDesc updateDesc = {
			.resources = updateResources, .dstOffset = 0, .srcOffset = 0, .numBytes = size
		};

		updateResource(updateDesc);
	}

	void GraphicsContext::updateResource(const Resource::BufferUpdateDesc& updateDesc)
	{
		auto* const command = UpdateBufferCommand::acquire();

		command->set(updateDesc);

		uploadHeapCopyCommands.push_back(command);
	}

	void GraphicsContext::updateResource(const Resource::TextureUpdateDesc& updateDesc)
	{
		auto* const command = UpdateTextureCommand::acquire();

		command->set(updateDesc);

		uploadHeapCopyCommands.push_back(command);
	}

	void GraphicsContext::setVSConstants(const uint32_t numValues, const void* const data, uint32_t& offset)
	{
		setShaderConstants<D3D12Core::ShaderType::VERTEX>(numValues, data, offset);
	}

	void GraphicsContext::setHSConstants(const uint32_t numValues, const void* const data, uint32_t& offset)
	{
		setShaderConstants<D3D12Core::ShaderType::HULL>(numValues, data, offset);
	}

	void GraphicsContext::setDSConstants(const uint32_t numValues, const void* const data, uint32_t& offset)
	{
		setShaderConstants<D3D12Core::ShaderType::DOMAIN>(numValues, data, offset);
	}

	void GraphicsContext::setGSConstants(const uint32_t numValues, const void* const data, uint32_t& offset)
	{
		setShaderConstants<D3D12Core::ShaderType::GEOMETRY>(numValues, data, offset);
	}

	void GraphicsContext::setPSConstants(const uint32_t numValues, const void* const data, uint32_t& offset)
	{
		setShaderConstants<D3D12Core::ShaderType::PIXEL>(numValues, data, offset);
	}

	void GraphicsContext::setCSConstants(const uint32_t numValues, const void* const data, uint32_t& offset)
	{
		setShaderConstants<D3D12Core::ShaderType::COMPUTE>(numValues, data, offset);
	}

	void GraphicsContext::setVSConstantBuffer(const Resource::ConstantBufferDesc& constantBuffer)
	{
		setShaderConstantBuffer<D3D12Core::ShaderType::VERTEX>(constantBuffer);
	}

	void GraphicsContext::setHSConstantBuffer(const Resource::ConstantBufferDesc& constantBuffer)
	{
		setShaderConstantBuffer<D3D12Core::ShaderType::HULL>(constantBuffer);
	}

	void GraphicsContext::setDSConstantBuffer(const Resource::ConstantBufferDesc& constantBuffer)
	{
		setShaderConstantBuffer<D3D12Core::ShaderType::DOMAIN>(constantBuffer);
	}

	void GraphicsContext::setGSConstantBuffer(const Resource::ConstantBufferDesc& constantBuffer)
	{
		setShaderConstantBuffer<D3D12Core::ShaderType::GEOMETRY>(constantBuffer);
	}

	void GraphicsContext::setPSConstantBuffer(const Resource::ConstantBufferDesc& constantBuffer)
	{
		setShaderConstantBuffer<D3D12Core::ShaderType::PIXEL>(constantBuffer);
	}

	void GraphicsContext::setCSConstantBuffer(const Resource::ConstantBufferDesc& constantBuffer)
	{
		setShaderConstantBuffer<D3D12Core::ShaderType::COMPUTE>(constantBuffer);
	}

	void GraphicsContext::setVSConstantBuffer(const Resource::IndexTableDesc& indexTable)
	{
		setShaderConstantBuffer<D3D12Core::ShaderType::VERTEX>(indexTable);
	}

	void GraphicsContext::setHSConstantBuffer(const Resource::IndexTableDesc& indexTable)
	{
		setShaderConstantBuffer<D3D12Core::ShaderType::HULL>(indexTable);
	}

	void GraphicsContext::setDSConstantBuffer(const Resource::IndexTableDesc& indexTable)
	{
		setShaderConstantBuffer<D3D12Core::ShaderType::DOMAIN>(indexTable);
	}

	void GraphicsContext::setGSConstantBuffer(const Resource::IndexTableDesc& indexTable)
	{
		setShaderConstantBuffer<D3D12Core::ShaderType::GEOMETRY>(indexTable);
	}

	void GraphicsContext::setPSConstantBuffer(const Resource::IndexTableDesc& indexTable)
	{
		setShaderConstantBuffer<D3D12Core::ShaderType::PIXEL>(indexTable);
	}

	void GraphicsContext::setCSConstantBuffer(const Resource::IndexTableDesc& indexTable)
	{
		setShaderConstantBuffer<D3D12Core::ShaderType::COMPUTE>(indexTable);
	}

	void GraphicsContext::setPipelineState(D3D12Core::GraphicsState& graphicsPipelineState)
	{
		discardPendingPassStates();

		pendingGraphicsState = &graphicsPipelineState;
	}

	void GraphicsContext::setPipelineState(D3D12Core::ComputeState& computePipelineState)
	{
		discardPendingPassStates();

		pendingComputeState = &computePipelineState;
	}

	void GraphicsContext::setBlendState(const D3D12_BLEND_DESC& blendState)
	{
		pendingBlendStateId = D3D12Core::getRenderStatePools().internBlendState(blendState);

		blendStateDirty = true;
	}

	void GraphicsContext::setRasterizerState(const D3D12_RASTERIZER_DESC& rasterizerState)
	{
		pendingRasterizerStateId = D3D12Core::getRenderStatePools().internRasterizerState(rasterizerState);

		rasterizerStateDirty = true;
	}

	void GraphicsContext::setDepthStencilState(const D3D12_DEPTH_STENCIL_DESC& depthStencilState)
	{
		pendingDepthStencilStateId =
			D3D12Core::getRenderStatePools().internDepthStencilState(depthStencilState);

		depthStencilStateDirty = true;
	}

	void GraphicsContext::setRenderTargets(const Resource::DepthStencilDesc& depthStencil)
	{
#ifdef _DEBUG
		if (pendingRenderTargetKind != PendingRenderTargetKind::NONE)
		{
			LOGWARNING() << "侦测到同一批次内重复设置了渲染目标，后写设置将覆盖先写设置";
		}
#endif

		pendingRenderTargets.clear();

		pendingDepthStencil = depthStencil;

		pendingRenderTargetKind = PendingRenderTargetKind::CUSTOM;
	}

	void GraphicsContext::setDefRenderTarget()
	{
#ifdef _DEBUG
		if (pendingRenderTargetKind != PendingRenderTargetKind::NONE)
		{
			LOGWARNING() << "侦测到同一批次内重复设置了渲染目标，后写设置将覆盖先写设置";
		}
#endif

		pendingRenderTargets.clear();

		pendingDepthStencil = {};

		pendingRenderTargetKind = PendingRenderTargetKind::DEFAULT;
	}

	void GraphicsContext::clearDefRenderTargetInstant(const float clearValue[4])
	{
		auto* const command = ClearDefRenderTargetCommand::acquire();

		command->set(clearValue);

		pushGraphicsCommand(command);
	}

	void GraphicsContext::clearRenderTarget(const Resource::RenderTargetDesc& desc, const float clearValue[4])
	{
		for (uint32_t i = 0; i < static_cast<uint32_t>(pendingRenderTargetClears.size()); i++)
		{
			PendingClearRenderTarget& clear = pendingRenderTargetClears[i];

			if (clear.desc.transitionDesc.texture == desc.transitionDesc.texture &&
			    clear.desc.transitionDesc.mipSlice == desc.transitionDesc.mipSlice)
			{
#ifdef _DEBUG
				LOGWARNING() << "侦测到同一批次内重复清除同一个渲染目标，后写清除值将覆盖先写清除值";
#endif

				for (uint32_t j = 0; j < 4u; j++)
				{
					clear.clearValue[j] = clearValue[j];
				}

				return;
			}
		}

		PendingClearRenderTarget clear{};

		clear.desc = desc;

		for (uint32_t i = 0; i < 4u; i++)
		{
			clear.clearValue[i] = clearValue[i];
		}

		pendingRenderTargetClears.push(clear);
	}

	void GraphicsContext::clearRenderTargetInstant(const Resource::RenderTargetDesc& desc,
	                                               const float clearValue[4])
	{
		auto* const command = ClearRenderTargetInstantCommand::acquire();

		command->set(desc, clearValue);

		pushGraphicsCommand(command);
	}

	void GraphicsContext::clearDepthStencil(const D3D12_CLEAR_FLAGS flags,
	                                        const float depth,
	                                        const uint8_t stencil)
	{
		if (pendingRenderTargetKind != PendingRenderTargetKind::CUSTOM ||
		    pendingDepthStencil.transitionDesc.texture == nullptr)
		{
#ifdef _DEBUG
			LOGWARNING() << "clearDepthStencil 调用前没有通过 setRenderTargets 设置深度模板缓冲，已丢弃";
#endif

			return;
		}

#ifdef _DEBUG
		if (pendingDepthClear.dirty)
		{
			LOGWARNING() << "侦测到同一批次内重复清除了深度模板缓冲，后写清除设置将覆盖先写清除设置";
		}
#endif

		pendingDepthClear.dirty = true;

		pendingDepthClear.flags = flags;

		pendingDepthClear.depth = depth;

		pendingDepthClear.stencil = stencil;
	}

	void GraphicsContext::clearDepthStencilInstant(const Resource::DepthStencilDesc& desc,
	                                               const D3D12_CLEAR_FLAGS flags,
	                                               const float depth,
	                                               const uint8_t stencil)
	{
		auto* const command = ClearDepthStencilInstantCommand::acquire();

		command->set(desc, flags, depth, stencil);

		pushGraphicsCommand(command);
	}

	void GraphicsContext::setIndexBuffer(const Resource::IndexBufferDesc& indexBuffer)
	{
#ifdef _DEBUG
		if (indexBufferDirty)
		{
			LOGWARNING() << "侦测到同一批次内重复设置了索引缓冲，后写设置将覆盖先写设置";
		}
#endif

		pendingIndexBuffer = indexBuffer;

		indexBufferDirty = true;
	}

	void GraphicsContext::setPrimitiveTopology(const D3D12_PRIMITIVE_TOPOLOGY topology)
	{
		auto* const command = SetPrimitiveTopologyCommand::acquire();

		command->set(topology);

		pushGraphicsCommand(command);
	}

	void GraphicsContext::setViewport(const float width, const float height)
	{
		auto* const command = SetViewportCommand::acquire();

		command->set(width, height);

		pushGraphicsCommand(command);
	}

	void GraphicsContext::setViewport(const uint32_t width, const uint32_t height)
	{
		setViewport(static_cast<float>(width), static_cast<float>(height));
	}

	void GraphicsContext::setViewport(const DirectX::XMUINT2 dimension)
	{
		setViewport(dimension.x, dimension.y);
	}

	void GraphicsContext::setScissorRect(const int32_t left,
	                                     const int32_t top,
	                                     const int32_t right,
	                                     const int32_t bottom)
	{
		auto* const command = SetScissorRectCommand::acquire();

		command->set(left, top, right, bottom);

		pushGraphicsCommand(command);
	}

	void GraphicsContext::setScissorRect(const float left,
	                                     const float top,
	                                     const float right,
	                                     const float bottom)
	{
		setScissorRect(static_cast<int32_t>(left),
		               static_cast<int32_t>(top),
		               static_cast<int32_t>(right),
		               static_cast<int32_t>(bottom));
	}

	void GraphicsContext::setViewportSimple(const float width, const float height)
	{
		setViewport(width, height);

		setScissorRect(0.f, 0.f, width, height);
	}

	void GraphicsContext::setViewportSimple(const uint32_t width, const uint32_t height)
	{
		setViewport(width, height);

		setScissorRect(0, 0, static_cast<int32_t>(width), static_cast<int32_t>(height));
	}

	void GraphicsContext::setViewportSimple(const DirectX::XMUINT2 dimension)
	{
		setViewport(dimension);

		setScissorRect(0, 0, static_cast<int32_t>(dimension.x), static_cast<int32_t>(dimension.y));
	}

	void GraphicsContext::clearUnorderedAccess(const Resource::UnorderedAccessDesc& desc, const float values[4])
	{
		auto* const command = ClearUnorderedAccessFloatCommand::acquire();

		command->set(desc, values);

		pushGraphicsCommand(command);
	}

	void GraphicsContext::clearUnorderedAccess(const Resource::UnorderedAccessDesc& desc, const uint32_t values[4])
	{
		auto* const command = ClearUnorderedAccessUintCommand::acquire();

		command->set(desc, values);

		pushGraphicsCommand(command);
	}

	void GraphicsContext::draw(const uint32_t vertexCountPerInstance,
	                           const uint32_t instanceCount,
	                           const uint32_t startVertexLocation,
	                           const uint32_t startInstanceLocation)
	{
		if (vertexCountPerInstance == 0u || instanceCount == 0u)
		{
#ifdef _DEBUG
			LOGWARNING() << "侦测到绘制数量为0，vertexCountPerInstance=" << vertexCountPerInstance
			             << "instanceCount=" << instanceCount << "，已跳过本次绘制并丢弃未提交的绘制状态";
#endif

			discardPendingDrawStates();

			return;
		}

		flushGraphicsPassStates();

		auto* const command = DrawCommand::acquire();

		command->set(vertexCountPerInstance,
		             instanceCount,
		             startVertexLocation,
		             startInstanceLocation);

		pushGraphicsCommand(command);
	}

	void GraphicsContext::drawQuad()
	{
		draw(3, 1, 0, 0);
	}

	void GraphicsContext::drawIndexed(const uint32_t indexCountPerInstance,
	                                  const uint32_t instanceCount,
	                                  const uint32_t startIndexLocation,
	                                  const int32_t baseVertexLocation,
	                                  const uint32_t startInstanceLocation)
	{
		if (indexCountPerInstance == 0u || instanceCount == 0u)
		{
#ifdef _DEBUG
			LOGWARNING() << "侦测到索引绘制数量为0，indexCountPerInstance=" << indexCountPerInstance
			             << "instanceCount=" << instanceCount << "，已跳过本次绘制并丢弃未提交的绘制状态";
#endif

			discardPendingDrawStates();

			return;
		}

		flushGraphicsPassStates();

		auto* const command = DrawIndexedCommand::acquire();

		command->set(indexCountPerInstance,
		             instanceCount,
		             startIndexLocation,
		             baseVertexLocation,
		             startInstanceLocation);

		pushGraphicsCommand(command);
	}

	void GraphicsContext::dispatchGrp(const uint32_t threadGroupCountX,
	                                  const uint32_t threadGroupCountY,
	                                  const uint32_t threadGroupCountZ)
	{
		if (threadGroupCountX == 0u || threadGroupCountY == 0u || threadGroupCountZ == 0u)
		{
#ifdef _DEBUG
			LOGWARNING() << "侦测到线程组数量为0，threadGroupCount=(" << threadGroupCountX << ", "
			             << threadGroupCountY << ", " << threadGroupCountZ
			             << ")，已跳过本次分发并丢弃未提交的计算状态";
#endif

			discardPendingDrawStates();

			return;
		}

		flushComputePassStates();

		auto* const command = DispatchGrpCommand::acquire();

		command->set(threadGroupCountX,
		             threadGroupCountY,
		             threadGroupCountZ);

		pushGraphicsCommand(command);
	}

	void GraphicsContext::dispatchDim(const uint32_t dispatchThreadCountX,
	                                  const uint32_t dispatchThreadCountY,
	                                  const uint32_t dispatchThreadCountZ)
	{
		if (dispatchThreadCountX == 0u || dispatchThreadCountY == 0u || dispatchThreadCountZ == 0u)
		{
#ifdef _DEBUG
			LOGWARNING() << "侦测到线程数量为0，dispatchThreadCount=(" << dispatchThreadCountX << ", "
			             << dispatchThreadCountY << ", " << dispatchThreadCountZ
			             << ")，已跳过本次分发并丢弃未提交的计算状态";
#endif

			discardPendingDrawStates();

			return;
		}

		flushComputePassStates();

		auto* const command = DispatchDimCommand::acquire();

		command->set(dispatchThreadCountX,
		             dispatchThreadCountY,
		             dispatchThreadCountZ);

		pushGraphicsCommand(command);
	}

	void GraphicsContext::dispatchDim(const DirectX::XMUINT3 dispatchThreadCount)
	{
		dispatchDim(dispatchThreadCount.x, dispatchThreadCount.y, dispatchThreadCount.z);
	}

	void GraphicsContext::pushGraphicsCommand(GraphicsCommand* command)
	{
		graphicsCommands.push_back(command);
	}

	void GraphicsContext::begin()
	{
		graphicsCommandExecuter->begin();

		if (indexTableUpdateList.size())
		{
			THROWLOG(LOGERROR()
			         << "侦测到" << COLORIZEVAR(indexTableUpdateList)
			         << "非空，是否忘记调用 end 方法又或者是在调用 begin 方法前调用了图形上下文的方法？");
		}

		if (uploadHeapCopyCommands.size())
		{
			THROWLOG(LOGERROR()
			         << "侦测到" << COLORIZEVAR(uploadHeapCopyCommands)
			         << "非空，是否忘记调用 end 方法又或者是在调用 begin 方法前调用了图形上下文的方法？");
		}

		if (graphicsCommands.size())
		{
			THROWLOG(LOGERROR()
			         << "侦测到" << COLORIZEVAR(graphicsCommands)
			         << "非空，是否忘记调用 end 方法又或者是在调用 begin 方法前调用了图形上下文的方法？");
		}

		discardPendingPassStates();

		resetPendingWindowStates();

		CommandPoolRegistry::resetAll();
	}

	void GraphicsContext::end()
	{
		discardPendingPassStates();

		// 处理默认索引表更新
		if (indexTableUpdateList.size())
		{
			for (const Resource::IndexTableDesc& indexTableDesc : indexTableUpdateList)
			{
				if (indexTableDesc.updater->getNeedUpdate())
				{
					const Resource::BufferUpdateDesc updateDesc = indexTableDesc.updater->consumeUpdate();

					auto* const command = UpdateBufferCommand::acquire();

					command->set(updateDesc);

					uploadHeapCopyCommands.push_back(command);
				}

				indexTableDesc.updater->setInCheckedList(false);
			}

			indexTableUpdateList.clear();
		}

		//执行所有命令

		if (uploadHeapCopyCommands.size())
		{
			for (auto* const command : uploadHeapCopyCommands)
			{
				command->execute(*graphicsCommandExecuter);
			}

			uploadHeapCopyCommands.clear();
		}

		if (graphicsCommands.size())
		{
			for (auto* const command : graphicsCommands)
			{
				command->execute(*graphicsCommandExecuter);
			}

			graphicsCommands.clear();
		}

		graphicsCommandExecuter->end();
	}

	D3D12Core::GraphicsCommandList* GraphicsContext::getCommandList() const
	{
		return graphicsCommandExecuter->getCommandList();
	}

	bool GraphicsContext::discardPendingShaderState(const uint32_t shaderIndex)
	{
		PendingShaderState& shaderState = pendingShaderStates[shaderIndex];

		const bool hasConstants = shaderState.writtenMask != 0u;

		const bool hasRootCBV = shaderState.pendingRootCBV.kind != PendingRootCBV::Kind::NONE;

		if (!hasConstants && !hasRootCBV)
		{
			shaderState.writtenMask = 0u;

			shaderState.descriptorMask = 0u;

			return false;
		}

#ifdef _DEBUG
		const D3D12Core::ShaderType shaderType = static_cast<D3D12Core::ShaderType>(shaderIndex);

		if (hasConstants)
		{
			LOGWARNING() << "侦测到未提交的" << D3D12Core::getShaderTypeName(shaderType)
			             << "常量设置，已丢弃";
		}

		if (hasRootCBV)
		{
			LOGWARNING() << "侦测到未提交的" << D3D12Core::getShaderTypeName(shaderType)
			             << "根常量缓冲设置，已丢弃";
		}
#endif

		shaderState.pendingRootCBV.kind = PendingRootCBV::Kind::NONE;

		shaderState.writtenMask = 0u;

		shaderState.descriptorMask = 0u;

		return true;
	}

	bool GraphicsContext::discardPendingShaderStates()
	{
		bool discarded = false;

		for (uint32_t i = 0; i < static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT); i++)
		{
			if (discardPendingShaderState(i))
			{
				discarded = true;
			}
		}

		return discarded;
	}

	bool GraphicsContext::discardPendingRenderStates()
	{
		const bool discarded = blendStateDirty || rasterizerStateDirty || depthStencilStateDirty;

#ifdef _DEBUG
		if (blendStateDirty)
		{
			LOGWARNING() << "侦测到未提交的混合状态设置，已丢弃";
		}

		if (rasterizerStateDirty)
		{
			LOGWARNING() << "侦测到未提交的光栅化状态设置，已丢弃";
		}

		if (depthStencilStateDirty)
		{
			LOGWARNING() << "侦测到未提交的深度模板状态设置，已丢弃";
		}
#endif

		pendingBlendStateId = D3D12Core::INVALID_STATE_ID;

		pendingRasterizerStateId = D3D12Core::INVALID_STATE_ID;

		pendingDepthStencilStateId = D3D12Core::INVALID_STATE_ID;

		blendStateDirty = false;

		rasterizerStateDirty = false;

		depthStencilStateDirty = false;

		return discarded;
	}

	bool GraphicsContext::discardPendingGraphicsPipelineState()
	{
		if (pendingGraphicsState == nullptr)
		{
			return false;
		}

#ifdef _DEBUG
		LOGWARNING() << "侦测到未提交的图形管线状态设置，已丢弃";
#endif

		pendingGraphicsState = nullptr;

		return true;
	}

	bool GraphicsContext::discardPendingComputePipelineState()
	{
		if (pendingComputeState == nullptr)
		{
			return false;
		}

#ifdef _DEBUG
		LOGWARNING() << "侦测到未提交的计算管线状态设置，已丢弃";
#endif

		pendingComputeState = nullptr;

		return true;
	}

	void GraphicsContext::discardPendingDrawStates()
	{
		discardPendingShaderStates();

		discardPendingRenderStates();
	}

	void GraphicsContext::discardPendingPassStates()
	{
		discardPendingGraphicsPipelineState();

		discardPendingComputePipelineState();

		discardPendingDrawStates();
	}

	void GraphicsContext::resetPendingWindowStates()
	{
#ifdef _DEBUG
		if (pendingRenderTargetKind != PendingRenderTargetKind::NONE)
		{
			LOGWARNING() << "侦测到未提交的渲染目标设置，已丢弃";
		}

		if (pendingRenderTargetClears.size() != 0u)
		{
			LOGWARNING() << "侦测到未提交的渲染目标清除设置，已丢弃";
		}

		if (pendingDepthClear.dirty)
		{
			LOGWARNING() << "侦测到未提交的深度模板清除设置，已丢弃";
		}

		if (pendingVertexBufferMask != 0u)
		{
			LOGWARNING() << "侦测到未提交的顶点缓冲设置，已丢弃";
		}

		if (indexBufferDirty)
		{
			LOGWARNING() << "侦测到未提交的索引缓冲设置，已丢弃";
		}
#endif

		pendingRenderTargets.clear();

		pendingDepthStencil = {};

		pendingRenderTargetKind = PendingRenderTargetKind::NONE;

		pendingRenderTargetClears.clear();

		pendingDepthClear.dirty = false;

		pendingVertexBufferMask = 0u;

		indexBufferDirty = false;
	}

	void GraphicsContext::flushPendingClears()
	{
		for (const PendingClearRenderTarget& clear : pendingRenderTargetClears)
		{
			auto* const command = ClearRenderTargetCommand::acquire();

			command->set(clear.desc, clear.clearValue.data());

			pushGraphicsCommand(command);
		}

		pendingRenderTargetClears.clear();

		if (pendingDepthClear.dirty)
		{
			auto* const command = ClearDepthStencilCommand::acquire();

			command->set(Resource::DepthStencilDesc{},
			             pendingDepthClear.flags,
			             pendingDepthClear.depth,
			             pendingDepthClear.stencil);

			pushGraphicsCommand(command);

			pendingDepthClear.dirty = false;
		}
	}

	void GraphicsContext::flushGraphicsPassStates()
	{
		discardPendingComputePipelineState();

		discardPendingShaderState(static_cast<uint32_t>(D3D12Core::ShaderType::COMPUTE));

		if (pendingGraphicsState)
		{
			auto* const command = SetGraphicsPipelineStateCommand::acquire();

			command->set(*pendingGraphicsState);

			pushGraphicsCommand(command);

			pendingGraphicsState = nullptr;
		}

		flushPendingRenderTargets();

		flushPendingClears();

		flushPendingVertexBuffers();

		flushPendingIndexBuffer();

		flushShaderConstants<D3D12Core::ShaderType::VERTEX>();

		flushShaderConstantBuffer<D3D12Core::ShaderType::VERTEX>();

		flushShaderConstants<D3D12Core::ShaderType::HULL>();

		flushShaderConstantBuffer<D3D12Core::ShaderType::HULL>();

		flushShaderConstants<D3D12Core::ShaderType::DOMAIN>();

		flushShaderConstantBuffer<D3D12Core::ShaderType::DOMAIN>();

		flushShaderConstants<D3D12Core::ShaderType::GEOMETRY>();

		flushShaderConstantBuffer<D3D12Core::ShaderType::GEOMETRY>();

		flushShaderConstants<D3D12Core::ShaderType::PIXEL>();

		flushShaderConstantBuffer<D3D12Core::ShaderType::PIXEL>();

		flushShaderConstants<D3D12Core::ShaderType::AMPLIFICATION>();

		flushShaderConstantBuffer<D3D12Core::ShaderType::AMPLIFICATION>();

		flushShaderConstants<D3D12Core::ShaderType::MESH>();

		flushShaderConstantBuffer<D3D12Core::ShaderType::MESH>();

		flushPendingRenderStates();
	}

	void GraphicsContext::flushComputePassStates()
	{
		discardPendingGraphicsPipelineState();

		constexpr uint32_t computeIndex = static_cast<uint32_t>(D3D12Core::ShaderType::COMPUTE);

		for (uint32_t i = 0; i < static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT); i++)
		{
			if (i != computeIndex)
			{
				discardPendingShaderState(i);
			}
		}

		discardPendingRenderStates();

		if (pendingComputeState)
		{
			auto* const command = SetComputePipelineStateCommand::acquire();

			command->set(*pendingComputeState);

			pushGraphicsCommand(command);

			pendingComputeState = nullptr;
		}

		flushShaderConstants<D3D12Core::ShaderType::COMPUTE>();

		flushShaderConstantBuffer<D3D12Core::ShaderType::COMPUTE>();
	}

	void GraphicsContext::flushPendingRenderTargets()
	{
		if (pendingRenderTargetKind == PendingRenderTargetKind::NONE)
		{
			return;
		}

		if (pendingRenderTargetKind == PendingRenderTargetKind::DEFAULT)
		{
			const uint64_t formatOffset =
				graphicsCommandExecuter->getRenderTargetFormatsWriteLocation();

			graphicsCommandExecuter->pushRenderTargetFormat(Graphics::backBufferFormat);

			auto* const command = SetDefRenderTargetCommand::acquire();

			command->set(0ull, 0ull, formatOffset, 1u, Resource::DepthStencilDesc{});

			pushGraphicsCommand(command);
		}
		else
		{
			const uint64_t descOffset =
				graphicsCommandExecuter->getRenderTargetDescsWriteLocation();

			const uint64_t handleOffset =
				graphicsCommandExecuter->getRenderTargetHandlesWriteLocation();

			const uint64_t formatOffset =
				graphicsCommandExecuter->getRenderTargetFormatsWriteLocation();

			const uint32_t count = static_cast<uint32_t>(pendingRenderTargets.size());

			for (uint32_t i = 0; i < count; i++)
			{
				const Resource::RenderTargetDesc& renderTarget = pendingRenderTargets[i];

				graphicsCommandExecuter->pushRenderTargetDesc(renderTarget);

				graphicsCommandExecuter->pushRenderTargetHandle(renderTarget.rtvHandle);

				graphicsCommandExecuter->pushRenderTargetFormat(renderTarget.rtvFormat);
			}

			auto* const command = SetRenderTargetsCommand::acquire();

			command->set(descOffset, handleOffset, formatOffset, count, pendingDepthStencil);

			pushGraphicsCommand(command);
		}

		pendingRenderTargets.clear();

		pendingDepthStencil = {};

		pendingRenderTargetKind = PendingRenderTargetKind::NONE;
	}

	void GraphicsContext::flushPendingVertexBuffers()
	{
		constexpr uint32_t maxSlots =
			static_cast<uint32_t>(D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT);

		uint32_t remainingSlots = pendingVertexBufferMask;

		while (remainingSlots)
		{
			const uint32_t startSlot = Utils::Math::bitScanForward(remainingSlots);

			const uint32_t shiftedSlots = remainingSlots >> startSlot;

			const uint32_t firstZero = Utils::Math::bitScanForward(~shiftedSlots);

			const uint32_t count = firstZero == UINT32_MAX ? (maxSlots - startSlot) : firstZero;

			const uint32_t runMask =
				count == maxSlots ?
					0xFFFFFFFFu :
					(((1u << count) - 1u) << startSlot);

			remainingSlots &= ~runMask;

			const uint64_t descOffset =
				graphicsCommandExecuter->getVertexBufferDescsWriteLocation();

			const uint64_t viewOffset =
				graphicsCommandExecuter->getVertexBufferViewsWriteLocation();

			for (uint32_t i = 0; i < count; i++)
			{
				const Resource::VertexBufferDesc& desc = pendingVertexBuffers[startSlot + i];

				graphicsCommandExecuter->pushVertexBufferDesc(desc);

				graphicsCommandExecuter->pushVertexBufferView(desc.vbv);
			}

			auto* const command = SetVertexBuffersCommand::acquire();

			command->set(descOffset, viewOffset, count, startSlot);

			pushGraphicsCommand(command);
		}

		pendingVertexBufferMask = 0u;
	}

	void GraphicsContext::flushPendingIndexBuffer()
	{
		if (!indexBufferDirty)
		{
			return;
		}

		auto* const command = SetIndexBufferCommand::acquire();

		command->set(pendingIndexBuffer);

		pushGraphicsCommand(command);

		indexBufferDirty = false;
	}

	void GraphicsContext::flushPendingRenderStates()
	{
		if (blendStateDirty)
		{
			auto* const command = SetBlendStateCommand::acquire();

			command->set(pendingBlendStateId);

			pushGraphicsCommand(command);

			blendStateDirty = false;
		}

		if (rasterizerStateDirty)
		{
			auto* const command = SetRasterizerStateCommand::acquire();

			command->set(pendingRasterizerStateId);

			pushGraphicsCommand(command);

			rasterizerStateDirty = false;
		}

		if (depthStencilStateDirty)
		{
			auto* const command = SetDepthStencilStateCommand::acquire();

			command->set(pendingDepthStencilStateId);

			pushGraphicsCommand(command);

			depthStencilStateDirty = false;
		}
	}

}
