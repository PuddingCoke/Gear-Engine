#include <Gear/Core/GraphicsContext.h>

#include <Gear/Core/RenderEngine.h>

#include <Gear/Core/Graphics.h>

#include <Gear/Core/TOPOLOGY.h>

#include <Gear/Core/D3D12Resource/Buffer.h>

#include <Gear/Core/D3D12Resource/Texture.h>

#include <Gear/Core/D3D12Resource/ShaderBindingInfo.h>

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

#include <Gear/Core/GraphicsCommand/SetScissorRectsCommand.h>

#include <Gear/Core/D3D12Core/RenderStatePool.h>

#include <Gear/Core/GraphicsCommand/ResolveSubresourceCommand.h>

#include <Gear/Core/GraphicsCommand/SetViewportsCommand.h>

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
		pendingComputeState(nullptr),
		lastPipelineStateType(LastPipelineStateType::UNKNOWN)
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
#ifdef _DEBUG
			LOGWARNING() << "侦测到更新缓冲的大小" << size << "超出上传堆的大小" << uploadHeapSize
						 << "，已跳过本次缓冲更新";
#endif

			return;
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

	void GraphicsContext::clearDefRenderTarget(const float clearValue[4])
	{
		auto* const command = ClearDefRenderTargetCommand::acquire();

		command->set(clearValue);

		pushGraphicsCommand(command);
	}

	void GraphicsContext::resolveSubresource(const Resource::ResolveSubresourceDesc& dstDesc,
	                                         const Resource::ResolveSubresourceDesc& srcDesc)
	{
		D3D12Resource::Texture* const dstTexture = dstDesc.transitionDesc.texture;

		D3D12Resource::Texture* const srcTexture = srcDesc.transitionDesc.texture;

		const uint32_t dstMipSlice = dstDesc.transitionDesc.mipSlice;

		const uint32_t srcMipSlice = srcDesc.transitionDesc.mipSlice;

		if (dstTexture == nullptr || srcTexture == nullptr)
		{
#ifdef _DEBUG
			LOGWARNING() << "ResolveSubresource的源纹理或目标纹理为空，已跳过本次resolve";
#endif
			return;
		}

		if (!srcTexture->isMultisampled())
		{
#ifdef _DEBUG
			LOGWARNING() << "ResolveSubresource的源纹理不是多重采样纹理，已跳过本次resolve";
#endif
			return;
		}

		if (dstTexture->isMultisampled())
		{
#ifdef _DEBUG
			LOGWARNING() << "ResolveSubresource的目标纹理不是单采样纹理，已跳过本次resolve";
#endif
			return;
		}

		if (srcMipSlice >= srcTexture->getMipLevels() || dstMipSlice >= dstTexture->getMipLevels())
		{
#ifdef _DEBUG
			LOGWARNING() << "ResolveSubresource的mipSlice越界，已跳过本次resolve";
#endif
			return;
		}

		if ((srcTexture->getWidth() >> srcMipSlice) != (dstTexture->getWidth() >> dstMipSlice) ||
		    (srcTexture->getHeight() >> srcMipSlice) != (dstTexture->getHeight() >> dstMipSlice))
		{
#ifdef _DEBUG
			LOGWARNING() << "ResolveSubresource的源纹理与目标纹理mip尺寸不匹配，已跳过本次resolve";
#endif
			return;
		}

		if (srcTexture->getArraySize() != dstTexture->getArraySize())
		{
#ifdef _DEBUG
			LOGWARNING() << "ResolveSubresource的源纹理与目标纹理arraySize不匹配，已跳过本次resolve";
#endif
			return;
		}

		const DXGI_FORMAT srcResolveFormat = srcDesc.resolveFormat;

		const DXGI_FORMAT dstResolveFormat = dstDesc.resolveFormat;

		if (srcResolveFormat == FMT::UNKNOWN || FMT::isTypeLessFormat(srcResolveFormat))
		{
#ifdef _DEBUG
			LOGWARNING() << "ResolveSubresource的源resolveFormat无效，已跳过本次resolve";
#endif
			return;
		}

		if (!FMT::isValidResolveFormat(srcResolveFormat))
		{
#ifdef _DEBUG
			LOGWARNING() << "ResolveSubresource的resolveFormat不支持多重采样解析，已跳过本次resolve";
#endif
			return;
		}

		if (srcTexture->getFormat() != srcResolveFormat)
		{
#ifdef _DEBUG
			LOGWARNING() << "ResolveSubresource的源纹理格式与源resolveFormat不匹配，已跳过本次resolve";
#endif
			return;
		}

		if (dstResolveFormat != srcResolveFormat)
		{
#ifdef _DEBUG
			LOGWARNING() << "ResolveSubresource的源与目标resolveFormat不匹配，已跳过本次resolve";
#endif
			return;
		}

		if (!FMT::isTypeLessFormat(dstTexture->getFormat()) &&
		    dstTexture->getFormat() != srcResolveFormat)
		{
#ifdef _DEBUG
			LOGWARNING() << "ResolveSubresource的目标纹理格式与resolveFormat不匹配，已跳过本次resolve";
#endif
			return;
		}

		auto* const command = ResolveSubresourceCommand::acquire();

		command->set(dstDesc, srcDesc);

		pushGraphicsCommand(command);
	}

	D3D12Resource::ShaderBindingInfo* GraphicsContext::getClearBindingInfo(
		const Resource::RenderTargetDesc& desc) const
	{
		D3D12Resource::Texture* const texture = desc.transitionDesc.texture;

		if (texture == nullptr)
		{
			return nullptr;
		}

		return &texture->getMipBindingInfo(desc.transitionDesc.mipSlice);
	}

	D3D12Resource::ShaderBindingInfo* GraphicsContext::getClearBindingInfo(
		const Resource::DepthStencilDesc& desc) const
	{
		D3D12Resource::Texture* const texture = desc.transitionDesc.texture;

		if (texture == nullptr)
		{
			return nullptr;
		}

		return &texture->getMipBindingInfo(desc.transitionDesc.mipSlice);
	}

	D3D12Resource::ShaderBindingInfo* GraphicsContext::getClearBindingInfo(
		const Resource::UnorderedAccessDesc& desc) const
	{
		if (desc.transitionDesc.type == Resource::UnorderedAccessDesc::TransitionDesc::BUFFER)
		{
			D3D12Resource::Buffer* const buffer = desc.transitionDesc.bufferDesc.buffer;

			return buffer ? &buffer->getBindingInfo() : nullptr;
		}

		if (desc.transitionDesc.type == Resource::UnorderedAccessDesc::TransitionDesc::TEXTURE)
		{
			D3D12Resource::Texture* const texture = desc.transitionDesc.textureDesc.texture;

			return texture ? &texture->getMipBindingInfo(desc.transitionDesc.textureDesc.mipSlice) : nullptr;
		}

		return nullptr;
	}

	GraphicsContext::PendingClear& GraphicsContext::acquirePendingClear(
		D3D12Resource::ShaderBindingInfo* const bindingInfo)
	{
		if (bindingInfo)
		{
			const uint32_t index = bindingInfo->getPendingClearIndex();

			if (index != D3D12Resource::ShaderBindingInfo::INVALID_PENDING_CLEAR_INDEX &&
			    index < static_cast<uint32_t>(pendingClears.size()))
			{
#ifdef _DEBUG
				LOGWARNING() << "侦测到同一批次内重复请求清理同一资源，后写清理将覆盖先写清理";
#endif

				return pendingClears[index];
			}

			bindingInfo->setPendingClearIndex(static_cast<uint32_t>(pendingClears.size()));
		}

		PendingClear pending{};

		pending.bindingInfo = bindingInfo;

		pendingClears.push_back(pending);

		return pendingClears.back();
	}

	void GraphicsContext::clearPendingClears()
	{
		for (PendingClear& clear : pendingClears)
		{
			if (clear.bindingInfo)
			{
				clear.bindingInfo->setPendingClearIndex(
					D3D12Resource::ShaderBindingInfo::INVALID_PENDING_CLEAR_INDEX);
			}
		}

		pendingClears.clear();
	}

	void GraphicsContext::clearRenderTarget(const Resource::RenderTargetDesc& desc, const float clearValue[4])
	{
		ClearRenderTargetDesc clear{};

		clear.desc = desc;

		for (uint32_t i = 0; i < 4u; i++)
		{
			clear.clearValue[i] = clearValue[i];
		}

		PendingClear& pending = acquirePendingClear(getClearBindingInfo(desc));

		pending.type = PendingClear::Type::RTV;

		pending.renderTarget = clear;
	}

	void GraphicsContext::clearDepthStencil(const Resource::DepthStencilDesc& desc,
	                                        const D3D12_CLEAR_FLAGS flags,
	                                        const float depth,
	                                        const uint8_t stencil)
	{
		if (flags == static_cast<D3D12_CLEAR_FLAGS>(0))
		{
#ifdef _DEBUG
			LOGWARNING() << "侦测到深度模板清除标志为0，已丢弃该清理请求";
#endif
			return;
		}

		ClearDepthStencilDesc clear{};

		clear.desc = desc;

		clear.flags = flags;

		clear.depth = depth;

		clear.stencil = stencil;

		PendingClear& pending = acquirePendingClear(getClearBindingInfo(desc));

		pending.type = PendingClear::Type::DSV;

		pending.depthStencil = clear;
	}

	void GraphicsContext::clearUnorderedAccess(const Resource::UnorderedAccessDesc& desc,
	                                           const float values[4])
	{
		ClearUnorderedAccessDesc clear{};

		clear.desc = desc;

		clear.isFloat = true;

		for (uint32_t i = 0; i < 4u; i++)
		{
			clear.floatValues[i] = values[i];
		}

		PendingClear& pending = acquirePendingClear(getClearBindingInfo(desc));

		pending.type = PendingClear::Type::UAV;

		pending.unorderedAccess = clear;
	}

	void GraphicsContext::clearUnorderedAccess(const Resource::UnorderedAccessDesc& desc,
	                                           const uint32_t values[4])
	{
		ClearUnorderedAccessDesc clear{};

		clear.desc = desc;

		clear.isFloat = false;

		for (uint32_t i = 0; i < 4u; i++)
		{
			clear.uintValues[i] = values[i];
		}

		PendingClear& pending = acquirePendingClear(getClearBindingInfo(desc));

		pending.type = PendingClear::Type::UAV;

		pending.unorderedAccess = clear;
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
#ifdef _DEBUG
		if (primitiveTopologyDirty)
		{
			LOGWARNING() << "侦测到同一批次内重复设置了图元拓扑，后写设置将覆盖先写设置";
		}
#endif

		pendingPrimitiveTopology = topology;

		primitiveTopologyDirty = true;
	}

	void GraphicsContext::setViewports(const D3D12_VIEWPORT* const viewports,
	                                   const uint32_t numViewports)
	{
		if (viewports == nullptr)
		{
#ifdef _DEBUG
			LOGWARNING() << "侦测到传入的视口指针为 nullptr，已丢弃本次视口设置";
#endif

			return;
		}

		if (numViewports == 0u)
		{
#ifdef _DEBUG
			LOGWARNING() << "侦测到设置的视口数量为0，已丢弃本次视口设置";
#endif

			return;
		}

		if (numViewports > D3D12_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE)
		{
#ifdef _DEBUG
			LOGWARNING() << "侦测到设置的视口数量" << numViewports << "超出上限"
						 << D3D12_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE
						 << "，已丢弃本次视口设置";
#endif

			return;
		}

#ifdef _DEBUG
		if (viewportsDirty)
		{
			LOGWARNING() << "侦测到同一批次内重复设置了视口，后写设置将覆盖先写设置";
		}
#endif

		pendingViewports.assign(viewports, viewports + numViewports);

		viewportsDirty = true;
	}

	void GraphicsContext::setViewport(const D3D12_VIEWPORT& viewport)
	{
		setViewports(&viewport, 1u);
	}

	void GraphicsContext::setViewport(const float width, const float height)
	{
		const D3D12_VIEWPORT viewport = { 0.f, 0.f, width, height, 0.f, 1.f };

		setViewports(&viewport, 1u);
	}

	void GraphicsContext::setViewport(const uint32_t width, const uint32_t height)
	{
		setViewport(static_cast<float>(width), static_cast<float>(height));
	}

	void GraphicsContext::setViewport(const DirectX::XMUINT2 dimension)
	{
		setViewport(dimension.x, dimension.y);
	}

	void GraphicsContext::setScissorRects(const D3D12_RECT* const scissorRects,
	                                      const uint32_t numScissorRects)
	{
		if (scissorRects == nullptr)
		{
#ifdef _DEBUG
			LOGWARNING() << "侦测到传入的剪刀矩形指针为 nullptr，已丢弃本次剪刀矩形设置";
#endif

			return;
		}

		if (numScissorRects == 0u)
		{
#ifdef _DEBUG
			LOGWARNING() << "侦测到设置的剪刀矩形数量为0，已丢弃本次剪刀矩形设置";
#endif

			return;
		}

		if (numScissorRects > D3D12_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE)
		{
#ifdef _DEBUG
			LOGWARNING() << "侦测到设置的剪刀矩形数量" << numScissorRects << "超出上限"
						 << D3D12_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE
						 << "，已丢弃本次剪刀矩形设置";
#endif

			return;
		}

#ifdef _DEBUG
		if (scissorRectsDirty)
		{
			LOGWARNING() << "侦测到同一批次内重复设置了剪刀矩形，后写设置将覆盖先写设置";
		}
#endif

		pendingScissorRects.assign(scissorRects, scissorRects + numScissorRects);

		scissorRectsDirty = true;
	}

	void GraphicsContext::setScissorRect(const D3D12_RECT& scissorRect)
	{
		setScissorRects(&scissorRect, 1u);
	}

	void GraphicsContext::setScissorRect(const int32_t left,
	                                     const int32_t top,
	                                     const int32_t right,
	                                     const int32_t bottom)
	{
		const D3D12_RECT scissorRect = { left, top, right, bottom };

		setScissorRects(&scissorRect, 1u);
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

	bool GraphicsContext::validateDrawPipelineState(const bool isIndexed)
	{
		[[maybe_unused]] const char* const drawName = isIndexed ? "索引绘制" : "绘制";

		if (pendingComputeState)
		{
#ifdef _DEBUG
			LOGWARNING() << "侦测到当前待提交的是计算管线状态，与" << drawName << "调用互斥，不能调用"
						 << drawName << "，已忽略本次" << drawName;
#endif

			discardInvalidGraphicsShaderStates();

			return false;
		}

		if (pendingGraphicsState == nullptr && lastPipelineStateType != LastPipelineStateType::GRAPHICS)
		{
#ifdef _DEBUG
			if (lastPipelineStateType == LastPipelineStateType::COMPUTE)
			{
				LOGWARNING() << "侦测到最近一次使用的管线状态为计算管线状态且未设置新的图形管线状态，与" << drawName
							 << "调用互斥，不能调用" << drawName << "，已忽略本次" << drawName;
			}
			else
			{
				LOGWARNING() << "侦测到最近一次使用的管线状态为UNKNOWN（本帧尚未提交管线状态或经自定义图形命令后失效）且未设置新的图形管线状态，无法确认管线状态类型，不能调用"
							 << drawName << "，已忽略本次" << drawName;
			}
#endif

			discardInvalidGraphicsShaderStates();

			return false;
		}

		return true;
	}

	bool GraphicsContext::validateDispatchPipelineState()
	{
		if (pendingGraphicsState)
		{
#ifdef _DEBUG
			LOGWARNING() << "侦测到当前待提交的是图形管线状态，与分发调用互斥，不能调用分发，已忽略本次分发";
#endif

			discardPendingShaderState<true>(static_cast<uint32_t>(D3D12Core::ShaderType::COMPUTE));

			return false;
		}

		if (pendingComputeState == nullptr && lastPipelineStateType != LastPipelineStateType::COMPUTE)
		{
#ifdef _DEBUG
			if (lastPipelineStateType == LastPipelineStateType::GRAPHICS)
			{
				LOGWARNING() << "侦测到最近一次使用的管线状态为图形管线状态且未设置新的计算管线状态，与分发调用互斥，不能调用分发，已忽略本次分发";
			}
			else
			{
				LOGWARNING() << "侦测到最近一次使用的管线状态为UNKNOWN（本帧尚未提交管线状态或经自定义图形命令后失效）且未设置新的计算管线状态，无法确认管线状态类型，不能调用分发，已忽略本次分发";
			}
#endif

			discardPendingShaderState<true>(static_cast<uint32_t>(D3D12Core::ShaderType::COMPUTE));

			return false;
		}

		return true;
	}

	void GraphicsContext::draw(const uint32_t vertexCountPerInstance,
	                           const uint32_t instanceCount,
	                           const uint32_t startVertexLocation,
	                           const uint32_t startInstanceLocation)
	{
		if (!validateDrawPipelineState(false))
		{
			return;
		}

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

		command->set(vertexCountPerInstance, instanceCount, startVertexLocation, startInstanceLocation);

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
		if (!validateDrawPipelineState(true))
		{
			return;
		}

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
		if (!validateDispatchPipelineState())
		{
			return;
		}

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

		command->set(threadGroupCountX, threadGroupCountY, threadGroupCountZ);

		pushGraphicsCommand(command);
	}

	void GraphicsContext::dispatchDim(const uint32_t dispatchThreadCountX,
	                                  const uint32_t dispatchThreadCountY,
	                                  const uint32_t dispatchThreadCountZ)
	{
		if (!validateDispatchPipelineState())
		{
			return;
		}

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

		command->set(dispatchThreadCountX, dispatchThreadCountY, dispatchThreadCountZ);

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

	void GraphicsContext::endEvent()
	{
		pushGpuEventCommand(GpuEventCommand::Type::END, nullptr, 0u);
	}

	void GraphicsContext::pushGpuEventCommand(const GpuEventCommand::Type type,
	                                          const char* const name,
	                                          const uint32_t color)
	{
		auto* const command = GpuEventCommand::acquire();

		command->set(type, name, color);

		pushGraphicsCommand(command);
	}

	void GraphicsContext::pushCustomGraphicsCommand(GraphicsCommand* command)
	{
		graphicsCommands.push_back(command);

		lastPipelineStateType = LastPipelineStateType::UNKNOWN;
	}

	void GraphicsContext::begin()
	{
		graphicsCommandExecuter->begin();

		if (indexTableUpdateList.size())
		{
#ifdef _DEBUG
			LOGWARNING() << "侦测到" << COLORIZEVAR(indexTableUpdateList)
						 << "非空，是否忘记调用 end 方法又或者是在调用 begin 方法前调用了图形上下文的方法？已丢弃残留的索引表更新请求";
#endif

			for (const Resource::IndexTableDesc& indexTableDesc : indexTableUpdateList)
			{
				if (indexTableDesc.updater)
				{
					indexTableDesc.updater->setInCheckedList(false);
				}
			}

			indexTableUpdateList.clear();
		}

		if (uploadHeapCopyCommands.size())
		{
#ifdef _DEBUG
			LOGWARNING() << "侦测到" << COLORIZEVAR(uploadHeapCopyCommands)
						 << "非空，是否忘记调用 end 方法又或者是在调用 begin 方法前调用了图形上下文的方法？已丢弃残留的上传拷贝命令";
#endif

			uploadHeapCopyCommands.clear();
		}

		if (graphicsCommands.size())
		{
#ifdef _DEBUG
			LOGWARNING() << "侦测到" << COLORIZEVAR(graphicsCommands)
						 << "非空，是否忘记调用 end 方法又或者是在调用 begin 方法前调用了图形上下文的方法？已丢弃残留的图形命令";
#endif

			graphicsCommands.clear();
		}

		discardPendingPassStates();

		lastPipelineStateType = LastPipelineStateType::UNKNOWN;

		resetPendingWindowStates();

		CommandPoolRegistry::resetAll();
	}

	void GraphicsContext::end()
	{
		discardPendingPassStates();

		//帧尾若仍有未消费的延迟清理请求（最后一次 draw/dispatch 之后调用的 clear*），
		//将其转成清理命令追加到图形命令末尾，由 GraphicsCommandExecuter::end() 完成清理
		flushPendingClears();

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

	bool GraphicsContext::discardPendingShaderStates()
	{
		bool discarded = false;

		for (uint32_t i = 0; i < static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT); i++)
		{
			if (discardPendingShaderState<false>(i))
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

	void GraphicsContext::discardInvalidGraphicsShaderStates()
	{
		discardPendingShaderState<true>(static_cast<uint32_t>(D3D12Core::ShaderType::VERTEX));

		discardPendingShaderState<true>(static_cast<uint32_t>(D3D12Core::ShaderType::HULL));

		discardPendingShaderState<true>(static_cast<uint32_t>(D3D12Core::ShaderType::DOMAIN));

		discardPendingShaderState<true>(static_cast<uint32_t>(D3D12Core::ShaderType::GEOMETRY));

		discardPendingShaderState<true>(static_cast<uint32_t>(D3D12Core::ShaderType::PIXEL));

		discardPendingShaderState<true>(static_cast<uint32_t>(D3D12Core::ShaderType::AMPLIFICATION));

		discardPendingShaderState<true>(static_cast<uint32_t>(D3D12Core::ShaderType::MESH));
	}

	void GraphicsContext::resetPendingWindowStates()
	{
#ifdef _DEBUG
		if (pendingRenderTargetKind != PendingRenderTargetKind::NONE)
		{
			LOGWARNING() << "侦测到未提交的渲染目标设置，已丢弃";
		}

		bool hasRenderTargetClear = false;

		bool hasDepthStencilClear = false;

		bool hasUnorderedAccessClear = false;

		for (const PendingClear& clear : pendingClears)
		{
			switch (clear.type)
			{
			case PendingClear::Type::RTV:
				hasRenderTargetClear = true;
				break;
			case PendingClear::Type::DSV:
				hasDepthStencilClear = true;
				break;
			case PendingClear::Type::UAV:
				hasUnorderedAccessClear = true;
				break;
			default:
				break;
			}
		}

		if (hasRenderTargetClear)
		{
			LOGWARNING() << "侦测到未提交的渲染目标清除设置，已丢弃";
		}

		if (hasDepthStencilClear)
		{
			LOGWARNING() << "侦测到未提交的深度模板清除设置，已丢弃";
		}

		if (hasUnorderedAccessClear)
		{
			LOGWARNING() << "侦测到未提交的无序访问清除设置，已丢弃";
		}

		if (!pendingVertexBuffers.empty())
		{
			LOGWARNING() << "侦测到未提交的顶点缓冲设置，已丢弃";
		}

		if (indexBufferDirty)
		{
			LOGWARNING() << "侦测到未提交的索引缓冲设置，已丢弃";
		}

		if (primitiveTopologyDirty)
		{
			LOGWARNING() << "侦测到未提交的图元拓扑设置，已丢弃";
		}

		if (viewportsDirty)
		{
			LOGWARNING() << "侦测到未提交的视口设置，已丢弃";
		}

		if (scissorRectsDirty)
		{
			LOGWARNING() << "侦测到未提交的剪刀矩形设置，已丢弃";
		}
#endif

		pendingRenderTargets.clear();

		pendingDepthStencil = {};

		pendingRenderTargetKind = PendingRenderTargetKind::NONE;

		clearPendingClears();

		pendingVertexBuffers.clear();

		indexBufferDirty = false;

		pendingPrimitiveTopology = D3D_PRIMITIVE_TOPOLOGY_UNDEFINED;

		primitiveTopologyDirty = false;

		pendingViewports.clear();

		viewportsDirty = false;

		pendingScissorRects.clear();

		scissorRectsDirty = false;
	}

	void GraphicsContext::flushPendingClears()
	{
		for (const PendingClear& clear : pendingClears)
		{
			switch (clear.type)
			{
			case PendingClear::Type::RTV:
			{
				auto* const command = ClearRenderTargetCommand::acquire();

				command->set(clear.renderTarget);

				pushGraphicsCommand(command);

				break;
			}
			case PendingClear::Type::DSV:
			{
				auto* const command = ClearDepthStencilCommand::acquire();

				command->set(clear.depthStencil);

				pushGraphicsCommand(command);

				break;
			}
			case PendingClear::Type::UAV:
			{
				auto* const command = ClearUnorderedAccessCommand::acquire();

				command->set(clear.unorderedAccess);

				pushGraphicsCommand(command);

				break;
			}
			default:
				break;
			}
		}

		clearPendingClears();
	}

	void GraphicsContext::flushGraphicsPassStates()
	{
		discardPendingComputePipelineState();

		discardPendingShaderState<false>(static_cast<uint32_t>(D3D12Core::ShaderType::COMPUTE));

		if (pendingGraphicsState)
		{
			auto* const command = SetGraphicsPipelineStateCommand::acquire();

			command->set(*pendingGraphicsState);

			pushGraphicsCommand(command);

			pendingGraphicsState = nullptr;

			lastPipelineStateType = LastPipelineStateType::GRAPHICS;
		}

		flushPendingRenderTargets();

		flushPendingVertexBuffers();

		flushPendingIndexBuffer();

		flushPendingPrimitiveTopology();

		flushPendingViewports();

		flushPendingScissorRects();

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

		flushPendingClears();
	}

	void GraphicsContext::flushComputePassStates()
	{
		discardPendingGraphicsPipelineState();

		constexpr uint32_t computeIndex = static_cast<uint32_t>(D3D12Core::ShaderType::COMPUTE);

		for (uint32_t i = 0; i < static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT); i++)
		{
			if (i != computeIndex)
			{
				discardPendingShaderState<false>(i);
			}
		}

		discardPendingRenderStates();

		if (pendingComputeState)
		{
			auto* const command = SetComputePipelineStateCommand::acquire();

			command->set(*pendingComputeState);

			pushGraphicsCommand(command);

			pendingComputeState = nullptr;

			lastPipelineStateType = LastPipelineStateType::COMPUTE;
		}

		flushShaderConstants<D3D12Core::ShaderType::COMPUTE>();

		flushShaderConstantBuffer<D3D12Core::ShaderType::COMPUTE>();

		flushPendingClears();
	}

	void GraphicsContext::flushPendingRenderTargets()
	{
		if (pendingRenderTargetKind == PendingRenderTargetKind::NONE)
		{
			return;
		}

		if (pendingRenderTargetKind == PendingRenderTargetKind::DEFAULT)
		{
			const uint64_t formatOffset = graphicsCommandExecuter->getRenderTargetFormatsWriteLocation();

			graphicsCommandExecuter->pushRenderTargetFormat(Graphics::backBufferFormat);

			auto* const command = SetDefRenderTargetCommand::acquire();

			command->set(0ull, 0ull, formatOffset, 1u, Resource::DepthStencilDesc{});

			pushGraphicsCommand(command);
		}
		else
		{
			const uint64_t descOffset = graphicsCommandExecuter->getRenderTargetDescsWriteLocation();

			const uint64_t handleOffset = graphicsCommandExecuter->getRenderTargetHandlesWriteLocation();

			const uint64_t formatOffset = graphicsCommandExecuter->getRenderTargetFormatsWriteLocation();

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
		pendingVertexBuffers.forEachRun([this](const uint32_t startSlot, const uint32_t count)
		{
			const uint64_t descOffset = graphicsCommandExecuter->getVertexBufferDescsWriteLocation();

			const uint64_t viewOffset = graphicsCommandExecuter->getVertexBufferViewsWriteLocation();

			for (uint32_t i = 0; i < count; i++)
			{
				const Resource::VertexBufferDesc& desc = pendingVertexBuffers[startSlot + i];

				graphicsCommandExecuter->pushVertexBufferDesc(desc);

				graphicsCommandExecuter->pushVertexBufferView(desc.vbv);
			}

			auto* const command = SetVertexBuffersCommand::acquire();

			command->set(descOffset, viewOffset, count, startSlot);

			pushGraphicsCommand(command);
		});

		pendingVertexBuffers.clear();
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

	void GraphicsContext::flushPendingPrimitiveTopology()
	{
		if (!primitiveTopologyDirty)
		{
			return;
		}

		auto* const command = SetPrimitiveTopologyCommand::acquire();

		command->set(pendingPrimitiveTopology);

		pushGraphicsCommand(command);

		pendingPrimitiveTopology = D3D_PRIMITIVE_TOPOLOGY_UNDEFINED;

		primitiveTopologyDirty = false;
	}

	void GraphicsContext::flushPendingViewports()
	{
		if (!viewportsDirty)
		{
			return;
		}

		const uint64_t offset = graphicsCommandExecuter->getViewportsWriteLocation();

		graphicsCommandExecuter->pushViewports(pendingViewports.data(),
		                                       static_cast<uint32_t>(pendingViewports.size()));

		auto* const command = SetViewportsCommand::acquire();

		command->set(offset, static_cast<uint32_t>(pendingViewports.size()));

		pushGraphicsCommand(command);

		pendingViewports.clear();

		viewportsDirty = false;
	}

	void GraphicsContext::flushPendingScissorRects()
	{
		if (!scissorRectsDirty)
		{
			return;
		}

		const uint64_t offset = graphicsCommandExecuter->getScissorRectsWriteLocation();

		graphicsCommandExecuter->pushScissorRects(pendingScissorRects.data(),
		                                          static_cast<uint32_t>(pendingScissorRects.size()));

		auto* const command = SetScissorRectsCommand::acquire();

		command->set(offset, static_cast<uint32_t>(pendingScissorRects.size()));

		pushGraphicsCommand(command);

		pendingScissorRects.clear();

		scissorRectsDirty = false;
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
