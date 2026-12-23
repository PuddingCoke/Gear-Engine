#pragma once

#ifndef _GEAR_CORE_GRAPHICSCONTEXT_H_
#define _GEAR_CORE_GRAPHICSCONTEXT_H_

#include "GraphicsCommand/GraphicsCommandExecuter.h"

#include <Gear/Core/GraphicsCommand/GraphicsCommand.h>

#include <Gear/Core/GraphicsCommand/LambdaCommand.h>

#include <Gear/Core/GraphicsCommand/SetRenderTargetsCommandBase.h>

#include <Gear/Core/GraphicsCommand/SetShaderConstantBufferCommand.h>

#include <Gear/Core/GraphicsCommand/SetShaderConstantsCommand.h>

#include <Gear/Core/GraphicsCommand/SetShaderResourcesCommand.h>

#include <Gear/Core/GraphicsCommand/SetShaderIndexTableCommand.h>

#include <Gear/Core/GraphicsCommand/SetVertexBuffersCommand.h>

#include <array>

//创建一个作用域，内置默认值为 0 的临时偏移 co
//每个着色器的常量设置对应一个 SETCONSTS 宏
#define SETCONSTS(...) \
	{ \
		uint32_t co = 0u; \
		__VA_ARGS__ \
	}

namespace Gear::Core
{
	namespace CLEARFLAG
	{
		constexpr D3D12_CLEAR_FLAGS DEPTH = D3D12_CLEAR_FLAGS::D3D12_CLEAR_FLAG_DEPTH;

		constexpr D3D12_CLEAR_FLAGS STENCIL = D3D12_CLEAR_FLAGS::D3D12_CLEAR_FLAG_STENCIL;

		constexpr D3D12_CLEAR_FLAGS ALL =
			D3D12_CLEAR_FLAGS::D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAGS::D3D12_CLEAR_FLAG_STENCIL;
	}

	CREATESAFETYPE(GraphicsContext);

	/// <summary>
	/// 注意：禁止将 UAV 用于只读用途，否则引擎会插入不必要的 UAV 屏障
	/// </summary>
	class GraphicsContext
	{
	public:

		GraphicsContext(const GraphicsContext&) = delete;

		void operator=(const GraphicsContext&) = delete;

		GraphicsContext();

		~GraphicsContext();

		//更新缓冲，会被重排序到首位执行
		void updateBuffer(const Resource::BufferUpdateResources& updateResources,
		                  const void* const data,
		                  const uint32_t size);

		//更新缓冲，会被重排序到首位执行
		void updateResource(const Resource::BufferUpdateDesc& updateDesc);

		//更新纹理，会被重排序到首位执行
		void updateResource(const Resource::TextureUpdateDesc& updateDesc);

		//以下的方法用于设置每个着色器独享的根常量

		template<size_t N>
		void setVSConstants(const Resource::ShaderResourceDesc (&descs)[N], uint32_t& offset);

		template<size_t N>
		void setHSConstants(const Resource::ShaderResourceDesc (&descs)[N], uint32_t& offset);

		template<size_t N>
		void setDSConstants(const Resource::ShaderResourceDesc (&descs)[N], uint32_t& offset);

		template<size_t N>
		void setGSConstants(const Resource::ShaderResourceDesc (&descs)[N], uint32_t& offset);

		template<size_t N>
		void setPSConstants(const Resource::ShaderResourceDesc (&descs)[N], uint32_t& offset);

		template<size_t N>
		void setCSConstants(const Resource::ShaderResourceDesc (&descs)[N], uint32_t& offset);

		template<typename StructType>
			requires std::is_class_v<StructType>
		void setVSConstants(const StructType& structVal, uint32_t& offset);

		template<typename StructType>
			requires std::is_class_v<StructType>
		void setHSConstants(const StructType& structVal, uint32_t& offset);

		template<typename StructType>
			requires std::is_class_v<StructType>
		void setDSConstants(const StructType& structVal, uint32_t& offset);

		template<typename StructType>
			requires std::is_class_v<StructType>
		void setGSConstants(const StructType& structVal, uint32_t& offset);

		template<typename StructType>
			requires std::is_class_v<StructType>
		void setPSConstants(const StructType& structVal, uint32_t& offset);

		template<typename StructType>
			requires std::is_class_v<StructType>
		void setCSConstants(const StructType& structVal, uint32_t& offset);

		void setVSConstants(const uint32_t numValues, const void* const data, uint32_t& offset);

		void setHSConstants(const uint32_t numValues, const void* const data, uint32_t& offset);

		void setDSConstants(const uint32_t numValues, const void* const data, uint32_t& offset);

		void setGSConstants(const uint32_t numValues, const void* const data, uint32_t& offset);

		void setPSConstants(const uint32_t numValues, const void* const data, uint32_t& offset);

		void setCSConstants(const uint32_t numValues, const void* const data, uint32_t& offset);

		void setVSConstantBuffer(const Resource::ConstantBufferDesc& constantBuffer);

		void setHSConstantBuffer(const Resource::ConstantBufferDesc& constantBuffer);

		void setDSConstantBuffer(const Resource::ConstantBufferDesc& constantBuffer);

		void setGSConstantBuffer(const Resource::ConstantBufferDesc& constantBuffer);

		void setPSConstantBuffer(const Resource::ConstantBufferDesc& constantBuffer);

		void setCSConstantBuffer(const Resource::ConstantBufferDesc& constantBuffer);

		void setVSConstantBuffer(const Resource::IndexTableDesc& indexTable);

		void setHSConstantBuffer(const Resource::IndexTableDesc& indexTable);

		void setDSConstantBuffer(const Resource::IndexTableDesc& indexTable);

		void setGSConstantBuffer(const Resource::IndexTableDesc& indexTable);

		void setPSConstantBuffer(const Resource::IndexTableDesc& indexTable);

		void setCSConstantBuffer(const Resource::IndexTableDesc& indexTable);

		//注意：必须置于新 PASS 首位，因为它标志着新 PASS 的开始
		void setPipelineState(D3D12Core::GraphicsState& graphicsPipelineState);

		//注意：必须置于新 PASS 首位，因为它标志着新 PASS 的开始
		void setPipelineState(D3D12Core::ComputeState& computePipelineState);

		//动态覆盖当前图形管线状态的混合状态
		void setBlendState(const D3D12_BLEND_DESC& blendState);

		//动态覆盖当前图形管线状态的光栅化状态
		void setRasterizerState(const D3D12_RASTERIZER_DESC& rasterizerState);

		//动态覆盖当前图形管线状态的深度模板状态
		void setDepthStencilState(const D3D12_DEPTH_STENCIL_DESC& depthStencilState);

		//以下的方法用于设置渲染目标

		template<size_t N>
		void setRenderTargets(const Resource::RenderTargetDesc (&renderTargets)[N],
		                      const Resource::DepthStencilDesc& depthStencil = {});

		void setRenderTargets(const Resource::DepthStencilDesc& depthStencil);

		//将后备缓冲设置为渲染目标
		void setDefRenderTarget();

		//立即清理后备缓冲
		void clearDefRenderTargetInstant(const float clearValue[4]);

		//推迟到draw call清理渲染目标视图
		//注意：desc 必须要在 setRenderTargets 的 renderTargets 中，并且一定要在 setRenderTargets 之后调用这个方法
		void clearRenderTarget(const Resource::RenderTargetDesc& desc, const float clearValue[4]);

		//立刻清理渲染目标视图
		void clearRenderTargetInstant(const Resource::RenderTargetDesc& desc, const float clearValue[4]);

		//清理当前 draw call 绑定的深度模板视图
		//注意：desc 必须要等价于 setRenderTargets 的 depthStencil，并且一定要在 setRenderTargets 之后调用这个方法
		void clearDepthStencil(const D3D12_CLEAR_FLAGS flags, const float depth, const uint8_t stencil);

		//立刻清理深度模板视图
		void clearDepthStencilInstant(const Resource::DepthStencilDesc& desc,
		                              const D3D12_CLEAR_FLAGS flags,
		                              const float depth,
		                              const uint8_t stencil);

		//设置顶点缓冲
		template<size_t N>
		void setVertexBuffers(const Resource::VertexBufferDesc (&vertexBuffers)[N], const uint32_t startSlot);

		//设置索引缓冲
		void setIndexBuffer(const Resource::IndexBufferDesc& indexBuffers);

		//设置图元拓扑
		void setPrimitiveTopology(const D3D12_PRIMITIVE_TOPOLOGY topology);

		//设置视口
		void setViewport(const float width, const float height);

		//设置视口
		void setViewport(const uint32_t width, const uint32_t height);

		//设置视口
		void setViewport(const DirectX::XMUINT2 dimension);

		//设置剪刀矩形
		void setScissorRect(const int32_t left, const int32_t top, const int32_t right, const int32_t bottom);

		//设置剪刀矩形
		void setScissorRect(const float left, const float top, const float right, const float bottom);

		//以下是帮手方法，同时设置视口和剪刀矩形

		void setViewportSimple(const float width, const float height);

		void setViewportSimple(const uint32_t width, const uint32_t height);

		void setViewportSimple(const DirectX::XMUINT2 dimension);

		//清理UAV
		void clearUnorderedAccess(const Resource::UnorderedAccessDesc& desc, const float values[4]);

		//清理UAV
		void clearUnorderedAccess(const Resource::UnorderedAccessDesc& desc, const uint32_t values[4]);

		//绘制实例
		void draw(const uint32_t vertexCountPerInstance,
		          const uint32_t instanceCount,
		          const uint32_t startVertexLocation,
		          const uint32_t startInstanceLocation);

		//绘制全屏三角形
		void drawQuad();

		//绘制索引化实例
		void drawIndexed(const uint32_t indexCountPerInstance,
		                 const uint32_t instanceCount,
		                 const uint32_t startIndexLocation,
		                 const int32_t baseVertexLocation,
		                 const uint32_t startInstanceLocation);

		//分发线程（设置线程组维度）
		void dispatchGrp(const uint32_t threadGroupCountX,
		                 const uint32_t threadGroupCountY,
		                 const uint32_t threadGroupCountZ);

		//分发线程（设置线程维度）
		void dispatchDim(const uint32_t dispatchThreadCountX,
		                 const uint32_t dispatchThreadCountY,
		                 const uint32_t dispatchThreadCountZ);

		//分发线程（设置线程维度）
		void dispatchDim(const DirectX::XMUINT3 dispatchThreadCount);

		//推送自定义图形命令
		void pushGraphicsCommand(GraphicsCommand* command);

		//由RenderTask自动调用
		void begin();

		//由RenderTask和RenderThread自动调用
		void end();

		D3D12Core::GraphicsCommandList* getCommandList() const;

	private:

		struct PendingClearRenderTarget
		{
			Resource::RenderTargetDesc desc{};

			std::array<float, 4> clearValue{};
		};

		struct PendingDepthClear
		{
			bool dirty = false;

			D3D12_CLEAR_FLAGS flags = static_cast<D3D12_CLEAR_FLAGS>(0);

			float depth = 0.f;

			uint8_t stencil = 0;
		};

		struct PendingRootCBV
		{
			enum class Kind : uint8_t
			{
				NONE,
				CONSTANT_BUFFER,
				INDEX_TABLE
			};

			Kind kind = Kind::NONE;

			Resource::ConstantBufferDesc constantBuffer{};

			Resource::IndexTableDesc indexTable{};
		};

		struct PendingShaderState
		{
			std::array<uint32_t, D3D12Core::RootSignature::maxPerShaderConstants> constants{};

			std::array<Resource::ShaderResourceDesc::TransitionDesc,
			           D3D12Core::RootSignature::maxPerShaderConstants>
				descriptors{};

			PendingRootCBV pendingRootCBV;

			uint32_t writtenMask = 0u;

			uint32_t descriptorMask = 0u;
		};

		//从提供的ShaderResourceDesc提取索引到shaderConstants
		template<D3D12Core::ShaderType ShaderType, size_t N>
		void setShaderConstants(const Resource::ShaderResourceDesc (&descs)[N], uint32_t& offset);

		template<D3D12Core::ShaderType ShaderType>
		void setShaderConstants(const uint32_t numValues, const void* const data, uint32_t& offset);

		template<D3D12Core::ShaderType ShaderType>
		void flushShaderConstants();

		template<D3D12Core::ShaderType ShaderType>
		void pushShaderConstantsCommand(const uint64_t dataPtrOffset,
		                                const uint32_t numConstantValues,
		                                const uint32_t constantWriteOffset,
		                                const uint32_t resetFlags);

		template<D3D12Core::ShaderType ShaderType>
		void pushShaderResourcesCommand(const uint64_t descPtrOffset,
		                                const uint32_t descCount,
		                                const uint32_t descWriteOffset);

		template<D3D12Core::ShaderType ShaderType>
		void setShaderConstantBuffer(const Resource::ConstantBufferDesc& constantBuffer);

		template<D3D12Core::ShaderType ShaderType>
		void setShaderConstantBuffer(const Resource::IndexTableDesc& indexTable);

		template<D3D12Core::ShaderType ShaderType>
		void flushShaderConstantBuffer();

		bool discardPendingShaderState(const uint32_t shaderIndex);

		bool discardPendingShaderStates();

		bool discardPendingRenderStates();

		bool discardPendingGraphicsPipelineState();

		bool discardPendingComputePipelineState();

		void discardPendingDrawStates();

		void discardPendingPassStates();

		void resetPendingWindowStates();

		void flushPendingClears();

		void flushPendingRenderStates();

		void flushPendingVertexBuffers();

		void flushPendingIndexBuffer();

		void flushPendingRenderTargets();

		void flushGraphicsPassStates();

		void flushComputePassStates();

		GraphicsCommandExecuterPtr graphicsCommandExecuter;

		std::vector<GraphicsCommand*> uploadHeapCopyCommands;

		std::vector<GraphicsCommand*> graphicsCommands;

		//用于自动更新默认类型的索引表
		std::vector<Resource::IndexTableDesc> indexTableUpdateList;

		std::array<PendingShaderState, static_cast<size_t>(D3D12Core::ShaderType::TYPECOUNT)>
			pendingShaderStates;

		std::array<Resource::VertexBufferDesc, D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT>
			pendingVertexBuffers{};

		uint32_t pendingVertexBufferMask = 0u;

		Resource::IndexBufferDesc pendingIndexBuffer{};

		bool indexBufferDirty = false;

		enum class PendingRenderTargetKind : uint8_t
		{
			NONE,
			DEFAULT,
			CUSTOM
		};

		PendingRenderTargetKind pendingRenderTargetKind = PendingRenderTargetKind::NONE;

		Utils::StaticVector<Resource::RenderTargetDesc, D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT>
			pendingRenderTargets{ TOSTRING(pendingRenderTargets) };

		Resource::DepthStencilDesc pendingDepthStencil{};

		Utils::StaticVector<PendingClearRenderTarget, D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT>
			pendingRenderTargetClears{ TOSTRING(pendingRenderTargetClears) };

		PendingDepthClear pendingDepthClear;

		//三态设置延迟到 draw 提交
		uint32_t pendingBlendStateId;

		uint32_t pendingRasterizerStateId;

		uint32_t pendingDepthStencilStateId;

		bool blendStateDirty;

		bool rasterizerStateDirty;

		bool depthStencilStateDirty;

		//待提交的管线状态，在第一个有效的 draw/dispatch 时才生成命令
		D3D12Core::GraphicsState* pendingGraphicsState;

		D3D12Core::ComputeState* pendingComputeState;

	};

	template<size_t N>
	inline void GraphicsContext::setVSConstants(const Resource::ShaderResourceDesc (&descs)[N],
	                                            uint32_t& offset)
	{
		setShaderConstants<D3D12Core::ShaderType::VERTEX>(descs, offset);
	}

	template<size_t N>
	inline void GraphicsContext::setHSConstants(const Resource::ShaderResourceDesc (&descs)[N],
	                                            uint32_t& offset)
	{
		setShaderConstants<D3D12Core::ShaderType::HULL>(descs, offset);
	}

	template<size_t N>
	inline void GraphicsContext::setDSConstants(const Resource::ShaderResourceDesc (&descs)[N],
	                                            uint32_t& offset)
	{
		setShaderConstants<D3D12Core::ShaderType::DOMAIN>(descs, offset);
	}

	template<size_t N>
	inline void GraphicsContext::setGSConstants(const Resource::ShaderResourceDesc (&descs)[N],
	                                            uint32_t& offset)
	{
		setShaderConstants<D3D12Core::ShaderType::GEOMETRY>(descs, offset);
	}

	template<size_t N>
	inline void GraphicsContext::setPSConstants(const Resource::ShaderResourceDesc (&descs)[N],
	                                            uint32_t& offset)
	{
		setShaderConstants<D3D12Core::ShaderType::PIXEL>(descs, offset);
	}

	template<size_t N>
	inline void GraphicsContext::setCSConstants(const Resource::ShaderResourceDesc (&descs)[N],
	                                            uint32_t& offset)
	{
		setShaderConstants<D3D12Core::ShaderType::COMPUTE>(descs, offset);
	}

	template<typename StructType>
		requires std::is_class_v<StructType>
	inline void GraphicsContext::setVSConstants(const StructType& structVal, uint32_t& offset)
	{
		const uint32_t numElements = sizeof(StructType) / sizeof(uint32_t);

		setVSConstants(numElements, &structVal, offset);
	}

	template<typename StructType>
		requires std::is_class_v<StructType>
	inline void GraphicsContext::setHSConstants(const StructType& structVal, uint32_t& offset)
	{
		const uint32_t numElements = sizeof(StructType) / sizeof(uint32_t);

		setHSConstants(numElements, &structVal, offset);
	}

	template<typename StructType>
		requires std::is_class_v<StructType>
	inline void GraphicsContext::setDSConstants(const StructType& structVal, uint32_t& offset)
	{
		const uint32_t numElements = sizeof(StructType) / sizeof(uint32_t);

		setDSConstants(numElements, &structVal, offset);
	}

	template<typename StructType>
		requires std::is_class_v<StructType>
	inline void GraphicsContext::setGSConstants(const StructType& structVal, uint32_t& offset)
	{
		const uint32_t numElements = sizeof(StructType) / sizeof(uint32_t);

		setGSConstants(numElements, &structVal, offset);
	}

	template<typename StructType>
		requires std::is_class_v<StructType>
	inline void GraphicsContext::setPSConstants(const StructType& structVal, uint32_t& offset)
	{
		const uint32_t numElements = sizeof(StructType) / sizeof(uint32_t);

		setPSConstants(numElements, &structVal, offset);
	}

	template<typename StructType>
		requires std::is_class_v<StructType>
	inline void GraphicsContext::setCSConstants(const StructType& structVal, uint32_t& offset)
	{
		const uint32_t numElements = sizeof(StructType) / sizeof(uint32_t);

		setCSConstants(numElements, &structVal, offset);
	}

	template<D3D12Core::ShaderType ShaderType, size_t N>
	inline void GraphicsContext::setShaderConstants(const Resource::ShaderResourceDesc (&descs)[N],
	                                                uint32_t& offset)
	{
#ifdef _DEBUG
		if (N == 0)
		{
			THROWLOG(LOGERROR() << "不可写入" << 0 << "个常量");
		}
#endif

		constexpr uint32_t maxConstants = D3D12Core::RootSignature::maxPerShaderConstants;

		if (offset > maxConstants || static_cast<uint32_t>(N) > maxConstants - offset)
		{
			const uint64_t end = static_cast<uint64_t>(offset) + N - 1u;

			THROWLOG(LOGERROR() << "侦测到写入区间[" << offset << ", " << end << "]超出单个着色器的根常量上限"
			                    << (maxConstants - 1u));
		}

		constexpr uint32_t shaderIndex = static_cast<uint32_t>(ShaderType);

		PendingShaderState& shaderState = pendingShaderStates[shaderIndex];

		const uint32_t resetFlags =
			static_cast<uint32_t>(((1ull << static_cast<uint32_t>(N)) - 1ull) << offset);

#ifdef _DEBUG
		if ((shaderState.writtenMask & resetFlags) != 0u)
		{
			LOGWARNING() << "侦测到同一批次内重复写入了" << D3D12Core::getShaderTypeName(ShaderType)
			             << "的常量位置，后写设置将覆盖先写设置";
		}
#endif

		for (uint32_t i = 0; i < static_cast<uint32_t>(N); i++)
		{
			const uint32_t slot = offset + i;

			shaderState.constants[slot] = descs[i].resourceIndex;

			shaderState.descriptors[slot] = descs[i].transitionDesc;
		}

		shaderState.writtenMask |= resetFlags;

		shaderState.descriptorMask |= resetFlags;

		offset += static_cast<uint32_t>(N);
	}

	template<D3D12Core::ShaderType ShaderType>
	void GraphicsContext::setShaderConstants(const uint32_t numValues,
	                                         const void* const data,
	                                         uint32_t& offset)
	{
		if (numValues == 0)
		{
			THROWLOG(LOGERROR() << "不可写入" << 0 << "个常量");
		}

		if (data == nullptr)
		{
			THROWLOG(LOGERROR() << "传入的数据指针不能为 nullptr");
		}

		constexpr uint32_t maxConstants = D3D12Core::RootSignature::maxPerShaderConstants;

		if (offset > maxConstants || numValues > maxConstants - offset)
		{
			const uint64_t end = static_cast<uint64_t>(offset) + numValues - 1u;

			THROWLOG(LOGERROR() << "侦测到写入区间[" << offset << ", " << end << "]超出单个着色器的根常量上限"
			                    << (maxConstants - 1u));
		}

		constexpr uint32_t shaderIndex = static_cast<uint32_t>(ShaderType);

		PendingShaderState& shaderState = pendingShaderStates[shaderIndex];

		const uint32_t resetFlags = static_cast<uint32_t>(((1ull << numValues) - 1ull) << offset);

#ifdef _DEBUG
		if ((shaderState.writtenMask & resetFlags) != 0u)
		{
			LOGWARNING() << "侦测到同一批次内重复写入了" << D3D12Core::getShaderTypeName(ShaderType)
			             << "的常量位置，后写设置将覆盖先写设置";
		}
#endif

		const uint32_t* const values = static_cast<const uint32_t*>(data);

		for (uint32_t i = 0; i < numValues; i++)
		{
			shaderState.constants[offset + i] = values[i];
		}

		shaderState.writtenMask |= resetFlags;

		shaderState.descriptorMask &= ~resetFlags;

		offset += numValues;
	}

	template<D3D12Core::ShaderType ShaderType>
	inline void GraphicsContext::pushShaderConstantsCommand(const uint64_t dataPtrOffset,
	                                                        const uint32_t numConstantValues,
	                                                        const uint32_t constantWriteOffset,
	                                                        const uint32_t resetFlags)
	{
		if constexpr (ShaderType == D3D12Core::ShaderType::VERTEX)
		{
			auto* const command = SetVSConstantsCommand::acquire();

			command->set(dataPtrOffset, numConstantValues, constantWriteOffset, resetFlags);

			pushGraphicsCommand(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::HULL)
		{
			auto* const command = SetHSConstantsCommand::acquire();

			command->set(dataPtrOffset, numConstantValues, constantWriteOffset, resetFlags);

			pushGraphicsCommand(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::DOMAIN)
		{
			auto* const command = SetDSConstantsCommand::acquire();

			command->set(dataPtrOffset, numConstantValues, constantWriteOffset, resetFlags);

			pushGraphicsCommand(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::GEOMETRY)
		{
			auto* const command = SetGSConstantsCommand::acquire();

			command->set(dataPtrOffset, numConstantValues, constantWriteOffset, resetFlags);

			pushGraphicsCommand(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::PIXEL)
		{
			auto* const command = SetPSConstantsCommand::acquire();

			command->set(dataPtrOffset, numConstantValues, constantWriteOffset, resetFlags);

			pushGraphicsCommand(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::COMPUTE)
		{
			auto* const command = SetCSConstantsCommand::acquire();

			command->set(dataPtrOffset, numConstantValues, constantWriteOffset, resetFlags);

			pushGraphicsCommand(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::AMPLIFICATION)
		{
			auto* const command = SetASConstantsCommand::acquire();

			command->set(dataPtrOffset, numConstantValues, constantWriteOffset, resetFlags);

			pushGraphicsCommand(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::MESH)
		{
			auto* const command = SetMSConstantsCommand::acquire();

			command->set(dataPtrOffset, numConstantValues, constantWriteOffset, resetFlags);

			pushGraphicsCommand(command);
		}
	}

	template<D3D12Core::ShaderType ShaderType>
	inline void GraphicsContext::pushShaderResourcesCommand(const uint64_t descPtrOffset,
	                                                        const uint32_t descCount,
	                                                        const uint32_t descWriteOffset)
	{
		if constexpr (ShaderType == D3D12Core::ShaderType::VERTEX)
		{
			auto* const command = SetVSResourcesCommand::acquire();

			command->set(descPtrOffset, descCount, descWriteOffset);

			pushGraphicsCommand(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::HULL)
		{
			auto* const command = SetHSResourcesCommand::acquire();

			command->set(descPtrOffset, descCount, descWriteOffset);

			pushGraphicsCommand(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::DOMAIN)
		{
			auto* const command = SetDSResourcesCommand::acquire();

			command->set(descPtrOffset, descCount, descWriteOffset);

			pushGraphicsCommand(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::GEOMETRY)
		{
			auto* const command = SetGSResourcesCommand::acquire();

			command->set(descPtrOffset, descCount, descWriteOffset);

			pushGraphicsCommand(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::PIXEL)
		{
			auto* const command = SetPSResourcesCommand::acquire();

			command->set(descPtrOffset, descCount, descWriteOffset);

			pushGraphicsCommand(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::COMPUTE)
		{
			auto* const command = SetCSResourcesCommand::acquire();

			command->set(descPtrOffset, descCount, descWriteOffset);

			pushGraphicsCommand(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::AMPLIFICATION)
		{
			auto* const command = SetASResourcesCommand::acquire();

			command->set(descPtrOffset, descCount, descWriteOffset);

			pushGraphicsCommand(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::MESH)
		{
			auto* const command = SetMSResourcesCommand::acquire();

			command->set(descPtrOffset, descCount, descWriteOffset);

			pushGraphicsCommand(command);
		}
	}

	template<D3D12Core::ShaderType ShaderType>
	void GraphicsContext::flushShaderConstants()
	{
		constexpr uint32_t shaderIndex = static_cast<uint32_t>(ShaderType);

		constexpr uint32_t maxConstants = D3D12Core::RootSignature::maxPerShaderConstants;

		PendingShaderState& shaderState = pendingShaderStates[shaderIndex];

		uint32_t remainingWritten = shaderState.writtenMask;

		while (remainingWritten)
		{
			const uint32_t startSlot = Utils::Math::bitScanForward(remainingWritten);

			const uint32_t shiftedWritten = remainingWritten >> startSlot;

			const uint32_t firstZero = Utils::Math::bitScanForward(~shiftedWritten);

			const uint32_t numConstantValues =
				firstZero == UINT32_MAX ? (maxConstants - startSlot) : firstZero;

			const uint32_t resetFlags =
				numConstantValues == maxConstants ?
					0xFFFFFFFFu :
					(((1u << numConstantValues) - 1u) << startSlot);

			remainingWritten &= ~resetFlags;

			const uint64_t dataOffset = graphicsCommandExecuter->getShaderConstantsWriteLocation(ShaderType);

			graphicsCommandExecuter->pushShaderConstants(
				ShaderType, shaderState.constants.data() + startSlot, numConstantValues);

			pushShaderConstantsCommand<ShaderType>(
				dataOffset, numConstantValues, startSlot, resetFlags);
		}

		const uint64_t descBaseOffset =
			graphicsCommandExecuter->getShaderResourceDescsWriteLocation(ShaderType);

		uint32_t remainingDescs = shaderState.descriptorMask;

		uint32_t descIndex = 0u;

		while (remainingDescs)
		{
			const uint32_t descStartSlot = Utils::Math::bitScanForward(remainingDescs);

			const uint32_t shiftedDescs = remainingDescs >> descStartSlot;

			const uint32_t descFirstZero = Utils::Math::bitScanForward(~shiftedDescs);

			const uint32_t descCount =
				descFirstZero == UINT32_MAX ? (maxConstants - descStartSlot) : descFirstZero;

			const uint32_t descRunMask =
				descCount == maxConstants ?
					0xFFFFFFFFu :
					(((1u << descCount) - 1u) << descStartSlot);

			remainingDescs &= ~descRunMask;

			graphicsCommandExecuter->pushShaderResourceDescs(
				ShaderType, shaderState.descriptors.data() + descStartSlot, descCount);

			pushShaderResourcesCommand<ShaderType>(
				descBaseOffset + descIndex, descCount, descStartSlot);

			descIndex += descCount;
		}

		shaderState.writtenMask = 0u;

		shaderState.descriptorMask = 0u;
	}

	template<D3D12Core::ShaderType ShaderType>
	void GraphicsContext::setShaderConstantBuffer(const Resource::ConstantBufferDesc& constantBuffer)
	{
		constexpr uint32_t shaderIndex = static_cast<uint32_t>(ShaderType);

		PendingRootCBV& pendingRootCBV = pendingShaderStates[shaderIndex].pendingRootCBV;

		if (pendingRootCBV.kind != PendingRootCBV::Kind::NONE)
		{
#ifdef _DEBUG
			LOGWARNING() << "侦测到重复设置" << D3D12Core::getShaderTypeName(ShaderType)
			             << "的根常量缓冲，已丢弃之前的设置";
#endif
		}

		pendingRootCBV.kind = PendingRootCBV::Kind::CONSTANT_BUFFER;

		pendingRootCBV.constantBuffer = constantBuffer;
	}

	template<D3D12Core::ShaderType ShaderType>
	void GraphicsContext::setShaderConstantBuffer(const Resource::IndexTableDesc& indexTable)
	{
		constexpr uint32_t shaderIndex = static_cast<uint32_t>(ShaderType);

		PendingRootCBV& pendingRootCBV = pendingShaderStates[shaderIndex].pendingRootCBV;

		if (pendingRootCBV.kind != PendingRootCBV::Kind::NONE)
		{
#ifdef _DEBUG
			LOGWARNING() << "侦测到重复设置" << D3D12Core::getShaderTypeName(ShaderType)
			             << "的根常量缓冲，已丢弃之前的设置";
#endif
		}

		pendingRootCBV.kind = PendingRootCBV::Kind::INDEX_TABLE;

		pendingRootCBV.indexTable = indexTable;
	}

	template<D3D12Core::ShaderType ShaderType>
	void GraphicsContext::flushShaderConstantBuffer()
	{
		constexpr uint32_t shaderIndex = static_cast<uint32_t>(ShaderType);

		PendingRootCBV& pendingRootCBV = pendingShaderStates[shaderIndex].pendingRootCBV;

		if (pendingRootCBV.kind == PendingRootCBV::Kind::NONE)
		{
			return;
		}

		if (pendingRootCBV.kind == PendingRootCBV::Kind::CONSTANT_BUFFER)
		{
			if constexpr (ShaderType == D3D12Core::ShaderType::VERTEX)
			{
				auto* const command = SetVSConstantBufferCommand::acquire();

				command->set(pendingRootCBV.constantBuffer);

				pushGraphicsCommand(command);
			}
			else if constexpr (ShaderType == D3D12Core::ShaderType::HULL)
			{
				auto* const command = SetHSConstantBufferCommand::acquire();

				command->set(pendingRootCBV.constantBuffer);

				pushGraphicsCommand(command);
			}
			else if constexpr (ShaderType == D3D12Core::ShaderType::DOMAIN)
			{
				auto* const command = SetDSConstantBufferCommand::acquire();

				command->set(pendingRootCBV.constantBuffer);

				pushGraphicsCommand(command);
			}
			else if constexpr (ShaderType == D3D12Core::ShaderType::GEOMETRY)
			{
				auto* const command = SetGSConstantBufferCommand::acquire();

				command->set(pendingRootCBV.constantBuffer);

				pushGraphicsCommand(command);
			}
			else if constexpr (ShaderType == D3D12Core::ShaderType::PIXEL)
			{
				auto* const command = SetPSConstantBufferCommand::acquire();

				command->set(pendingRootCBV.constantBuffer);

				pushGraphicsCommand(command);
			}
			else if constexpr (ShaderType == D3D12Core::ShaderType::COMPUTE)
			{
				auto* const command = SetCSConstantBufferCommand::acquire();

				command->set(pendingRootCBV.constantBuffer);

				pushGraphicsCommand(command);
			}
			else if constexpr (ShaderType == D3D12Core::ShaderType::AMPLIFICATION)
			{
				auto* const command = SetASConstantBufferCommand::acquire();

				command->set(pendingRootCBV.constantBuffer);

				pushGraphicsCommand(command);
			}
			else if constexpr (ShaderType == D3D12Core::ShaderType::MESH)
			{
				auto* const command = SetMSConstantBufferCommand::acquire();

				command->set(pendingRootCBV.constantBuffer);

				pushGraphicsCommand(command);
			}
		}
		else if (pendingRootCBV.kind == PendingRootCBV::Kind::INDEX_TABLE)
		{
			if (pendingRootCBV.indexTable.updater && !pendingRootCBV.indexTable.updater->getInCheckedList())
			{
				pendingRootCBV.indexTable.updater->setInCheckedList(true);

				indexTableUpdateList.push_back(pendingRootCBV.indexTable);
			}

			if constexpr (ShaderType == D3D12Core::ShaderType::VERTEX)
			{
				auto* const command = SetVSIndexTableCommand::acquire();

				command->set(pendingRootCBV.indexTable);

				pushGraphicsCommand(command);
			}
			else if constexpr (ShaderType == D3D12Core::ShaderType::HULL)
			{
				auto* const command = SetHSIndexTableCommand::acquire();

				command->set(pendingRootCBV.indexTable);

				pushGraphicsCommand(command);
			}
			else if constexpr (ShaderType == D3D12Core::ShaderType::DOMAIN)
			{
				auto* const command = SetDSIndexTableCommand::acquire();

				command->set(pendingRootCBV.indexTable);

				pushGraphicsCommand(command);
			}
			else if constexpr (ShaderType == D3D12Core::ShaderType::GEOMETRY)
			{
				auto* const command = SetGSIndexTableCommand::acquire();

				command->set(pendingRootCBV.indexTable);

				pushGraphicsCommand(command);
			}
			else if constexpr (ShaderType == D3D12Core::ShaderType::PIXEL)
			{
				auto* const command = SetPSIndexTableCommand::acquire();

				command->set(pendingRootCBV.indexTable);

				pushGraphicsCommand(command);
			}
			else if constexpr (ShaderType == D3D12Core::ShaderType::COMPUTE)
			{
				auto* const command = SetCSIndexTableCommand::acquire();

				command->set(pendingRootCBV.indexTable);

				pushGraphicsCommand(command);
			}
			else if constexpr (ShaderType == D3D12Core::ShaderType::AMPLIFICATION)
			{
				auto* const command = SetASIndexTableCommand::acquire();

				command->set(pendingRootCBV.indexTable);

				pushGraphicsCommand(command);
			}
			else if constexpr (ShaderType == D3D12Core::ShaderType::MESH)
			{
				auto* const command = SetMSIndexTableCommand::acquire();

				command->set(pendingRootCBV.indexTable);

				pushGraphicsCommand(command);
			}
		}

		pendingRootCBV.kind = PendingRootCBV::Kind::NONE;
	}

	template<size_t N>
	inline void GraphicsContext::setRenderTargets(const Resource::RenderTargetDesc (&renderTargets)[N],
	                                              const Resource::DepthStencilDesc& depthStencil)
	{
		if (N > D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT)
		{
			THROWLOG(LOGERROR() << "无法绑定超过" << D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT << "个渲染目标");
		}

#ifdef _DEBUG
		if (pendingRenderTargetKind != PendingRenderTargetKind::NONE)
		{
			LOGWARNING() << "侦测到同一批次内重复设置了渲染目标，后写设置将覆盖先写设置";
		}
#endif

		pendingRenderTargets.clear();

		for (uint32_t i = 0; i < static_cast<uint32_t>(N); i++)
		{
			pendingRenderTargets.push(renderTargets[i]);
		}

		pendingDepthStencil = depthStencil;

		pendingRenderTargetKind = PendingRenderTargetKind::CUSTOM;
	}

	template<size_t N>
	inline void GraphicsContext::setVertexBuffers(const Resource::VertexBufferDesc (&vertexBuffers)[N],
	                                              const uint32_t startSlot)
	{
		if (startSlot + N > D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT)
		{
			THROWLOG(LOGERROR() << "无法绑定超过" << D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT
			                    << "个顶点缓冲");
		}

		uint32_t slotMask = 0u;

		for (uint32_t i = 0; i < static_cast<uint32_t>(N); i++)
		{
			slotMask |= 1u << (startSlot + i);
		}

#ifdef _DEBUG
		if ((pendingVertexBufferMask & slotMask) != 0u)
		{
			LOGWARNING() << "侦测到同一批次内重复设置了顶点缓冲槽位，后写设置将覆盖先写设置";
		}
#endif

		for (uint32_t i = 0; i < static_cast<uint32_t>(N); i++)
		{
			pendingVertexBuffers[startSlot + i] = vertexBuffers[i];
		}

		pendingVertexBufferMask |= slotMask;
	}
}

#endif // !_GEAR_CORE_GRAPHICSCONTEXT_H_
