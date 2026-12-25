#include <Gear/Core/D3D12Resource/ShaderBindingInfo.h>

namespace Gear::Core::D3D12Resource
{
	uint32_t ShaderBindingInfo::unbindFromRootConstant(const D3D12Core::ShaderType shaderType)
	{
		const uint32_t shaderIndex = static_cast<uint32_t>(shaderType);

		const uint32_t mask = slotMask[shaderIndex];

		slotMask[shaderIndex] = 0;

		return mask;
	}

	bool ShaderBindingInfo::unbindFromRootConstantSlot(const D3D12Core::ShaderType shaderType,
	                                                   const uint32_t slot)
	{
		const uint32_t mask = 1u << slot;

		return unbindFromRootConstantSlotMask(shaderType, mask);
	}

	bool ShaderBindingInfo::unbindFromRootConstantSlotMask(const D3D12Core::ShaderType shaderType,
	                                                       const uint32_t mask)
	{
		const uint32_t shaderIndex = static_cast<uint32_t>(shaderType);

		//已经是 0 了，不需要入列
		if (!slotMask[shaderIndex])
		{
			return false;
		}

		slotMask[shaderIndex] &= ~mask;

		//解绑后变成 0 了才需要入列
		if (!slotMask[shaderIndex] && !inCheckList)
		{
			inCheckList = true;

			return true;
		}

		//否则不需要入列
		return false;
	}

	uint8_t ShaderBindingInfo::unbindFromRootConstantBuffer()
	{
		const uint8_t mask = constantBufferMask;

		constantBufferMask = 0;

		return mask;
	}

	bool ShaderBindingInfo::unbindFromRootConstantBuffer(const D3D12Core::ShaderType shaderType)
	{
		const uint32_t shaderIndex = static_cast<uint32_t>(shaderType);

		if (!constantBufferMask)
		{
			return false;
		}

		constantBufferMask &= ~(1u << shaderIndex);

		if (!constantBufferMask && !inCheckList)
		{
			inCheckList = true;

			return true;
		}

		return false;
	}

	bool ShaderBindingInfo::unbindFromIndexTable(const D3D12Core::ShaderType shaderType)
	{
		const uint32_t shaderIndex = static_cast<uint32_t>(shaderType);

		if (!indexTableMask)
		{
			return false;
		}

		indexTableMask &= ~(1u << shaderIndex);

		if (!indexTableMask && !inCheckList)
		{
			inCheckList = true;

			return true;
		}

		return false;
	}

	uint32_t ShaderBindingInfo::unbindFromVertexBuffer()
	{
		const uint32_t mask = vertexBufferMask;

		vertexBufferMask = 0;

		return mask;
	}

	void ShaderBindingInfo::unbindFromVertexBuffer(const uint32_t slot)
	{
		if (!vertexBufferMask)
		{
			return;
		}

		vertexBufferMask &= ~(1u << slot);

		if (!vertexBufferMask)
		{
			resetCurrentUsage();
		}
	}

	void ShaderBindingInfo::unbindFromRenderTarget()
	{
		if (!renderTargetMask)
		{
			return;
		}

		renderTargetMask = 0;

		resetCurrentUsage();
	}

	void ShaderBindingInfo::unbindFromDepthStencil()
	{
		if (currentUsage != Usage::DSV)
		{
			return;
		}

		resetCurrentUsage();
	}

	bool ShaderBindingInfo::setTargetUsage(const Usage usage)
	{
		if (usage == Usage::NONE)
		{
			THROWLOG(LOGERROR() << "目标用途不能为 NONE");
		}

		if (currentUsage != usage)
		{
			if (targetUsage == Usage::NONE)
			{
				targetUsage = usage;

				if (!inBindList)
				{
					inBindList = true;

					return true;
				}
			}
			else if (targetUsage != usage)
			{
				THROWLOG(LOGERROR() << "绑定批次内不能有不同的目标用法");
			}
		}

		return false;
	}

	bool ShaderBindingInfo::bindAsRootConstantResource(const D3D12Core::ShaderType shaderType,
	                                                   const uint32_t slot,
	                                                   const Usage usage)
	{
		if (usage != Usage::CBV && usage != Usage::SRV && usage != Usage::UAV)
		{
			THROWLOG(LOGERROR() << "当资源作为根常量资源时，用法只能是CBV、SRV或UAV");
		}
		else if (slot >= D3D12Core::RootSignature::maxPerShaderConstants)
		{
			THROWLOG(LOGERROR() << "根常量资源槽位超出范围");
		}

		if (currentUsage != usage && currentUsage != Usage::NONE)
		{
			THROWLOG(LOGERROR() << "切换资源的用途前，必须先解除当前用途");
		}

		if (!(slotMask[static_cast<uint32_t>(shaderType)] & (1u << slot)))
		{
			bool enqueue = setTargetUsage(usage);

			const uint32_t shaderIndex = static_cast<uint32_t>(shaderType);

			if (currentUsage == Usage::SRV && usage == Usage::SRV && !inBindList)
			{
				if (!slotMask[shaderIndex])
				{
					inBindList = true;

					enqueue = true;
				}
			}

			slotMask[shaderIndex] |= (1u << slot);

			return enqueue;
		}

		return false;
	}

	bool ShaderBindingInfo::bindAsRootConstantBuffer(const D3D12Core::ShaderType shaderType)
	{
		if (currentUsage != Usage::CBV && currentUsage != Usage::NONE)
		{
			THROWLOG(LOGERROR() << "切换资源的用途前，必须先解除当前用途");
		}

		const uint32_t shaderIndex = static_cast<uint32_t>(shaderType);

		if (!(constantBufferMask & (1u << shaderIndex)))
		{
			const bool enqueue = setTargetUsage(Usage::CBV);

			constantBufferMask |= (1u << shaderIndex);

			return enqueue;
		}

		return false;
	}

	bool ShaderBindingInfo::bindAsIndexTableResource(const D3D12Core::ShaderType shaderType,
	                                                 const Usage usage)
	{
		if (usage != Usage::CBV && usage != Usage::SRV && usage != Usage::UAV)
		{
			THROWLOG(LOGERROR() << "当资源作为索引表资源时，用法只能是CBV、SRV或UAV");
		}

		if (currentUsage != usage && currentUsage != Usage::NONE)
		{
			THROWLOG(LOGERROR() << "切换资源的用途前，必须先解除当前用途");
		}

		const uint32_t shaderIndex = static_cast<uint32_t>(shaderType);

		const uint8_t bit = 1u << shaderIndex;

		if (!(indexTableMask & bit))
		{
			bool enqueue = setTargetUsage(usage);

			indexTableMask |= bit;

			if (currentUsage == Usage::SRV && usage == Usage::SRV && !inBindList)
			{
				inBindList = true;

				enqueue = true;
			}

			return enqueue;
		}

		return false;
	}

	bool ShaderBindingInfo::bindAsIndexBuffer()
	{
		if (currentUsage != Usage::NONE && currentUsage != Usage::IBV)
		{
			THROWLOG(LOGERROR() << "切换资源的用途前，必须先解除当前用途");
		}

		const bool enqueue = setTargetUsage(Usage::IBV);

		return enqueue;
	}

	bool ShaderBindingInfo::bindAsVertexBuffer(const uint32_t slot)
	{
		if (currentUsage != Usage::NONE && currentUsage != Usage::VBV)
		{
			THROWLOG(LOGERROR() << "切换资源的用途前，必须先解除当前用途");
		}

		if (!(vertexBufferMask & (1u << slot)))
		{
			const bool enqueue = setTargetUsage(Usage::VBV);

			vertexBufferMask |= (1u << slot);

			return enqueue;
		}

		return false;
	}

	bool ShaderBindingInfo::bindAsRenderTarget(const uint32_t slot)
	{
		if (currentUsage != Usage::NONE && currentUsage != Usage::RTV)
		{
			THROWLOG(LOGERROR() << "切换资源的用途前，必须先解除当前用途");
		}

		const uint8_t bit = static_cast<uint8_t>(1u << slot);

		//同一个渲染目标不能绑定到不同的槽位
		if (renderTargetMask & static_cast<uint8_t>(~bit))
		{
			THROWLOG(LOGERROR() << "不能将相同的渲染目标绑定到不同的槽位！");
		}

		if (!(renderTargetMask & bit))
		{
			const bool enqueue = setTargetUsage(Usage::RTV);

			renderTargetMask |= bit;

			return enqueue;
		}

		return false;
	}

	bool ShaderBindingInfo::bindAsDepthStencil()
	{
		if (currentUsage != Usage::NONE && currentUsage != Usage::DSV)
		{
			THROWLOG(LOGERROR() << "切换资源的用途前，必须先解除当前用途");
		}

		const bool enqueue = setTargetUsage(Usage::DSV);

		return enqueue;
	}

	void ShaderBindingInfo::checkAnyBinding()
	{
		inCheckList = false;

		//如果 inBindList 为真，则说明有绑定操作，不需要检测是否还有任何绑定
		if (!inBindList && !hasAnyBinding())
		{
			setCurrentUsage(Usage::NONE);
		}
	}

	uint32_t ShaderBindingInfo::updateAndGetState()
	{
		update();

		return getResourceState();
	}

	uint32_t ShaderBindingInfo::getRebindState()
	{
		inDirtyList = false;

		//在绑定列表里意味着有新状态，因此重新绑定状态必须返回未知状态
		return inBindList ? D3D12_RESOURCE_STATE_UNKNOWN : getResourceState();
	}

	bool ShaderBindingInfo::markDirty()
	{
		if (!inDirtyList)
		{
			inDirtyList = true;

			return true;
		}

		return false;
	}

	void ShaderBindingInfo::clearDirtyMark()
	{
		inDirtyList = false;
	}

	void ShaderBindingInfo::update()
	{
		inBindList = false;

		if (targetUsage != Usage::NONE)
		{
			setCurrentUsage(targetUsage);

			targetUsage = Usage::NONE;
		}
	}

	void ShaderBindingInfo::resetCurrentUsage()
	{
		setCurrentUsage(Usage::NONE);
	}

	void ShaderBindingInfo::reset()
	{
		currentUsage = Usage::NONE;

		targetUsage = Usage::NONE;

		for (uint32_t& mask : slotMask)
		{
			mask = 0u;
		}

		vertexBufferMask = 0u;

		constantBufferMask = 0u;

		renderTargetMask = 0u;

		indexTableMask = 0u;

		pendingClearIndex = INVALID_PENDING_CLEAR_INDEX;

		inCheckList = false;

		inBindList = false;

		inDirtyList = false;
	}

	uint32_t ShaderBindingInfo::getSlotMask(const D3D12Core::ShaderType shaderType) const
	{
		return slotMask[static_cast<uint32_t>(shaderType)];
	}

	uint8_t ShaderBindingInfo::getIndexTableMask() const
	{
		return indexTableMask;
	}

	ShaderBindingInfo::Usage ShaderBindingInfo::getCurrentUsage() const
	{
		return currentUsage;
	}

	ShaderBindingInfo::Usage ShaderBindingInfo::getTargetUsage() const
	{
		return targetUsage;
	}

	uint32_t ShaderBindingInfo::getPendingClearIndex() const
	{
		return pendingClearIndex;
	}

	void ShaderBindingInfo::setPendingClearIndex(const uint32_t index)
	{
		pendingClearIndex = index;
	}

	bool ShaderBindingInfo::isInPipeline() const
	{
		return currentUsage != Usage::NONE;
	}

	bool ShaderBindingInfo::isRootResource() const
	{
		return currentUsage == Usage::CBV || currentUsage == Usage::SRV || currentUsage == Usage::UAV;
	}

	void ShaderBindingInfo::setCurrentUsage(const Usage usage)
	{
		currentUsage = usage;
	}

	bool ShaderBindingInfo::hasAnyBinding() const
	{
		if (constantBufferMask != 0u || indexTableMask != 0u)
		{
			return true;
		}

		for (uint32_t mask : slotMask)
		{
			if (mask != 0u)
			{
				return true;
			}
		}

		//不检查 vertexBufferMask 因为顶点缓冲只需要一个 vertexBufferMask
		//解绑的时候如果数值归零那么就可以直接重置用法
		//也不检查 renderTargetMask 因为 RTV 由 setRenderTargets 一次性成批绑定和解绑
		//解绑时直接调用 unbindFromRenderTarget 重置用法，不经过 checkAnyBinding

		return false;
	}

	uint32_t ShaderBindingInfo::getResourceState() const
	{
		uint32_t state = 0u;

		//返回资源当前应该处于的状态
		//SRV 的状态取决于被 PIXEL 还是非 PIXEL 着色器使用
		if (currentUsage == Usage::SRV)
		{
			if (slotMask[static_cast<uint32_t>(D3D12Core::ShaderType::PIXEL)] != 0u ||
			    (indexTableMask & (1u << static_cast<uint32_t>(D3D12Core::ShaderType::PIXEL))) != 0u)
			{
				state |= D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
			}

			const uint32_t nonPixelSlots =
				slotMask[static_cast<uint32_t>(D3D12Core::ShaderType::VERTEX)] |
				slotMask[static_cast<uint32_t>(D3D12Core::ShaderType::HULL)] |
				slotMask[static_cast<uint32_t>(D3D12Core::ShaderType::DOMAIN)] |
				slotMask[static_cast<uint32_t>(D3D12Core::ShaderType::GEOMETRY)] |
				slotMask[static_cast<uint32_t>(D3D12Core::ShaderType::COMPUTE)] |
				slotMask[static_cast<uint32_t>(D3D12Core::ShaderType::AMPLIFICATION)] |
				slotMask[static_cast<uint32_t>(D3D12Core::ShaderType::MESH)];

			if (nonPixelSlots != 0u ||
			    (indexTableMask & ~(1u << static_cast<uint32_t>(D3D12Core::ShaderType::PIXEL))) != 0u)
			{
				state |= D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
			}
		}
		else if (currentUsage == Usage::CBV || currentUsage == Usage::VBV)
		{
			state = D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER;
		}
		else if (currentUsage == Usage::IBV)
		{
			state = D3D12_RESOURCE_STATE_INDEX_BUFFER;
		}
		else if (currentUsage == Usage::RTV)
		{
			state = D3D12_RESOURCE_STATE_RENDER_TARGET;
		}
		else if (currentUsage == Usage::DSV)
		{
			state = D3D12_RESOURCE_STATE_DEPTH_WRITE;
		}
		else if (currentUsage == Usage::UAV)
		{
			//由 GraphicsCommandExecuter 负责 UAV 的情况
			state = D3D12_RESOURCE_STATE_UNKNOWN;
		}
		else
		{
			state = D3D12_RESOURCE_STATE_UNKNOWN;
		}

		return state;
	}
}
