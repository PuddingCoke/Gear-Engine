#ifndef _GEAR_CORE_D3D12RESOURCE_SHADERBINDINGINFO_H_
#define _GEAR_CORE_D3D12RESOURCE_SHADERBINDINGINFO_H_

#include <Gear/Core/D3D12Core/ShaderType.h>

#include <Gear/Core/D3D12Core/RootSignature.h>

#include <Gear/Core/D3D12Resource/D3D12ResourceBase.h>

#include <Gear/Utils/Log.h>

#include <cstdint>

namespace Gear::Core::D3D12Resource
{
	static_assert(static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT) == 8, "着色器个数应该为 8");

	class ShaderBindingInfo
	{
	public:

		enum class Usage : uint8_t
		{
			NONE = 0,
			SRV = 1,
			UAV = 2,
			CBV = 4,
			IBV = 8,
			VBV = 16,
			RTV = 32,
			DSV = 64
		};

		//从某个着色器的根常量上解绑，并返回需要重置的槽位掩码
		//只能在切换资源用途时调用这个方法
		//切换资源用途时依次调用 unbindFromRootConstant
		//最后将 currentUsage 置为 NONE
		uint32_t unbindFromRootConstant(const D3D12Core::ShaderType shaderType);

		//从某个着色器的根常量上的某个槽位解绑，并返回是否需要入列
		//只能在替代某个槽位上的资源时调用这个方法
		bool unbindFromRootConstantSlot(const D3D12Core::ShaderType shaderType, const uint32_t slot);

		//从某个着色器的根常量上的多个槽位解绑，并返回是否需要入列
		//只能在替代某个槽位上的资源时调用这个方法
		bool unbindFromRootConstantSlotMask(const D3D12Core::ShaderType shaderType, const uint32_t mask);

		//从根常量缓冲上解绑，返回需要重置的缓冲区掩码
		uint8_t unbindFromRootConstantBuffer();

		//从某个着色器的根常量缓冲上解绑，并返回是否需要入列
		//只能在替代某个槽位上的资源时调用这个方法
		bool unbindFromRootConstantBuffer(const D3D12Core::ShaderType shaderType);

		//从某个着色器的索引表解绑
		bool unbindFromIndexTable(const D3D12Core::ShaderType shaderType);

		//从所有着色器的顶点缓冲上解绑，并返回需要重置的槽位掩码
		uint32_t unbindFromVertexBuffer();

		//从某个着色器的顶点缓冲上解绑
		void unbindFromVertexBuffer(const uint32_t slot);

		//从渲染目标上解绑
		void unbindFromRenderTarget();

		//从深度模板缓冲上解绑
		void unbindFromDepthStencil();

		//设置目标用途
		//会一并检测是否有冲突
		bool setTargetUsage(const Usage usage);

		//调用这个方法前应检查资源当前的用途，如果当前的用途不是 usage 那么必须先解绑
		bool bindAsRootConstantResource(const D3D12Core::ShaderType shaderType,
		                                const uint32_t slot,
		                                const Usage usage);

		//调用这个方法前应检查资源当前的用途，如果当前的用途不是 CBV 那么必须先解绑
		bool bindAsRootConstantBuffer(const D3D12Core::ShaderType shaderType);

		//调用这个方法前应检查资源当前的用途，如果当前的用途不是 usage 那么必须先解绑
		bool bindAsIndexTableResource(const D3D12Core::ShaderType shaderType, const Usage usage);

		//调用这个方法前应检查资源当前的用途，如果当前的用途不是 IBV 那么必须先解绑
		bool bindAsIndexBuffer();

		//调用这个方法前应检查资源当前的用途，如果当前的用途不是 VBV 那么必须先解绑
		bool bindAsVertexBuffer(const uint32_t slot);

		//调用这个方法前应检查资源当前的用途，如果当前的用途不是 RTV 那么必须先解绑
		bool bindAsRenderTarget(const uint32_t slot);

		//调用这个方法前应检查资源当前的用途，如果当前的用途不是 DSV 那么必须先解绑
		bool bindAsDepthStencil();

		//检查是否还有任何绑定，如没有则重置当前用法
		void checkAnyBinding();

		//更新并返回目标资源转变状态
		uint32_t updateAndGetState();

		//返回用于重新绑定的目标资源转变状态
		uint32_t getRebindState();

		bool markDirty();

		void clearDirtyMark();

		void update();

		void resetCurrentUsage();

		void reset();

		uint32_t getSlotMask(const D3D12Core::ShaderType shaderType) const;

		uint8_t getIndexTableMask() const;

		Usage getCurrentUsage() const;

		Usage getTargetUsage() const;

		static constexpr uint32_t INVALID_PENDING_CLEAR_INDEX = ~0u;

		uint32_t getPendingClearIndex() const;

		void setPendingClearIndex(const uint32_t index);

		//判断资源当前是否有用途，即是否在管线上被使用
		bool isInPipeline() const;

		//判断资源当前的用途是否为根资源（CBV、SRV、UAV）
		bool isRootResource() const;

	private:

		//每个着色器的根常量槽位最多 32 个
		//顺序为 V H D G P C A M
		uint32_t slotMask[static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT)] = {};

		uint32_t vertexBufferMask = 0;

		//当前用法
		Usage currentUsage = Usage::NONE;

		//目标用法 用于检测是否有冲突设置
		Usage targetUsage = Usage::NONE;

		//从低位到高位分别为 V H D G P C A M
		uint8_t constantBufferMask = 0;

		//从低位到高位分别为 V H D G P C A M
		//用法为 CBV/SRV/UAV 时，资源可能被索引表索引
		uint8_t indexTableMask = 0;

		uint8_t renderTargetMask = 0;

		//该资源子资源在 GraphicsContext 延迟清理队列中的索引
		uint32_t pendingClearIndex = INVALID_PENDING_CLEAR_INDEX;

		//是否在检查列表中
		bool inCheckList = false;

		//是否在绑定列表中
		bool inBindList = false;

		//是否在重新绑定列表中
		bool inDirtyList = false;

		//设置当前用途
		void setCurrentUsage(const Usage usage);

		bool hasAnyBinding() const;

		uint32_t getResourceState() const;
	};
}

#endif // _GEAR_CORE_D3D12RESOURCE_SHADERBINDINGINFO_H_
