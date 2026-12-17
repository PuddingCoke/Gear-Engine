#pragma once

#ifndef _GEAR_CORE_GRAPHICSCONTEXT_H_
#define _GEAR_CORE_GRAPHICSCONTEXT_H_

#include "GraphicsCommand/GraphicsCommandExecuter.h"

#include <Gear/Core/GraphicsCommand/GraphicsCommand.h>

#include <Gear/Core/GraphicsCommand/LambdaCommand.h>

#include <Gear/Core/GraphicsCommand/SetRenderTargetsCommandBase.h>

#include <Gear/Core/GraphicsCommand/SetShaderConstantBufferCommand.h>

#include <Gear/Core/GraphicsCommand/SetShaderConstantsCommand.h>

#include <Gear/Core/GraphicsCommand/SetShaderIndexTableCommand.h>

#include <Gear/Core/GraphicsCommand/SetVertexBuffersCommand.h>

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

		void setPipelineState(D3D12Core::GraphicsState& graphicsPipelineState);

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
		//注意：desc 必须要在 setRenderTargets 的 renderTargets 中
		void clearRenderTarget(const Resource::RenderTargetDesc& desc, const float clearValue[4]);

		//立刻清理渲染目标视图
		void clearRenderTargetInstant(const Resource::RenderTargetDesc& desc, const float clearValue[4]);

		//清理当前 draw call 绑定的深度模板视图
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

		//从提供的ShaderResourceDesc提取索引到shaderConstants
		template<D3D12Core::ShaderType ShaderType, size_t N>
		void setShaderConstants(const Resource::ShaderResourceDesc (&descs)[N], uint32_t& offset);

		template<D3D12Core::ShaderType ShaderType>
		void setShaderConstants(const uint32_t numValues, const void* const data, uint32_t& offset);

		template<D3D12Core::ShaderType ShaderType>
		void flushShaderConstants();

		template<D3D12Core::ShaderType ShaderType>
		void setShaderConstantBuffer(const Resource::ConstantBufferDesc& constantBuffer);

		template<D3D12Core::ShaderType ShaderType>
		void setShaderConstantBuffer(const Resource::IndexTableDesc& indexTable);

		void flushSetRootParameterCommands();

		void flushPendingRenderStates();

		GraphicsCommandExecuterPtr graphicsCommandExecuter;

		std::vector<GraphicsCommand*> uploadHeapCopyCommands;

		std::vector<GraphicsCommand*> graphicsCommands;

		//用于自动更新默认类型的索引表
		std::vector<Resource::IndexTableDesc> indexTableUpdateList;

		//需要重排序常量设置指令和根常量缓冲设置指令，因为用户可能在任意位置调用 SetPipelineState，而 SetPipelineState 可能改变根签名
		//对于根常量来说这会导致当前设置的常量失效，因此必须重排序根常量设置到 SetPipelineState 后
		//对于根常量缓冲来说，当前的实现会引用当前已绑定的根签名，一旦根常量缓冲设置调用在 SetPipelineState 之前，那么会使用之前绑定的根签名
		//最多有 D3D12Core::RootSignature::maxDWORD / D3D12Core::RootSignature::perConstantDWORD 个根参数设置指令，因为单个 RootSignature 有双字大小限制
		Utils::StaticVector<GraphicsCommand*,
		                    D3D12Core::RootSignature::maxDWORD / D3D12Core::RootSignature::perConstantDWORD>
			setRootParameterCommands{ TOSTRING(setRootParameterCommands) };

		//三态设置也需要重排序到 SetPipelineState 后，因为它们会覆盖当前图形管线状态的默认三态
		uint32_t pendingBlendStateId;

		uint32_t pendingRasterizerStateId;

		uint32_t pendingDepthStencilStateId;

		bool blendStateDirty;

		bool rasterizerStateDirty;

		bool depthStencilStateDirty;

		//以下是用于每次draw call或dispatch call的临时资源

		uint64_t renderTargetHandlesPtrOffset;

		uint64_t renderTargetFormatsPtrOffset;

		uint64_t vertexBufferViewsPtrOffset;

		uint64_t shaderResourceDescsPtrOffsets[static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT)];

		uint64_t renderTargetDescsPtrOffset;

		uint64_t vertexBufferDescsPtrOffset;

		uint64_t shaderConstantsPtrOffsets[static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT)];

		uint32_t numShaderConstantsValues[static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT)];

		uint32_t shaderConstantsStartOffsets[static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT)];

		//本批次（一次 draw call 或 dispatch call）内已经写入过的常量位置
		uint32_t shaderConstantsWrittenMask[static_cast<uint32_t>(D3D12Core::ShaderType::TYPECOUNT)];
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

			THROWLOG(LOGERROR() << "侦测到写入区间[" << offset << ", " << end
			                    << "]超出单个着色器的根常量上限" << (maxConstants - 1u));
		}

		constexpr uint32_t shaderIndex = static_cast<uint32_t>(ShaderType);

		if (shaderConstantsStartOffsets[shaderIndex] == UINT32_MAX)
		{
			shaderConstantsStartOffsets[shaderIndex] = offset;
		}

		const uint32_t expectedOffset =
			shaderConstantsStartOffsets[shaderIndex] + numShaderConstantsValues[shaderIndex];

		//使用expectedOffset来检测是否有非连续写入
		//如有则结束当前的批次写入
		if (expectedOffset != offset)
		{
			flushShaderConstants<ShaderType>();

			setShaderConstants<ShaderType>(descs, offset);
		}
		else
		{
			for (uint32_t i = 0; i < N; i++)
			{
				graphicsCommandExecuter->pushShaderResourceDesc(ShaderType, descs[i], offset + i);

				graphicsCommandExecuter->pushShaderConstant(ShaderType, descs[i].resourceIndex);
			}

			offset += N;

			numShaderConstantsValues[shaderIndex] += N;
		}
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

			THROWLOG(LOGERROR() << "侦测到写入区间[" << offset << ", " << end
			                    << "]超出单个着色器的根常量上限" << (maxConstants - 1u));
		}

		constexpr uint32_t shaderIndex = static_cast<uint32_t>(ShaderType);

		if (shaderConstantsStartOffsets[shaderIndex] == UINT32_MAX)
		{
			shaderConstantsStartOffsets[shaderIndex] = offset;
		}

		const uint32_t expectedOffset =
			shaderConstantsStartOffsets[shaderIndex] + numShaderConstantsValues[shaderIndex];

		//使用expectedOffset来检测是否有非连续写入
		//如有则结束当前的批次写入
		if (expectedOffset != offset)
		{
			flushShaderConstants<ShaderType>();

			setShaderConstants<ShaderType>(numValues, data, offset);
		}
		else
		{
			graphicsCommandExecuter->pushShaderConstants(
				ShaderType, static_cast<const uint32_t*>(data), numValues);

			offset += numValues;

			numShaderConstantsValues[shaderIndex] += numValues;
		}
	}

	template<D3D12Core::ShaderType ShaderType>
	void GraphicsContext::flushShaderConstants()
	{
		constexpr uint32_t shaderIndex = static_cast<uint32_t>(ShaderType);

		if (numShaderConstantsValues[shaderIndex] == 0)
		{
			shaderConstantsStartOffsets[shaderIndex] = UINT32_MAX;

			return;
		}

		const uint64_t dataPtrOffset = shaderConstantsPtrOffsets[shaderIndex];

		const uint32_t numConstantValues = numShaderConstantsValues[shaderIndex];

		const uint32_t constantWriteOffset = shaderConstantsStartOffsets[shaderIndex];

		const uint64_t descPtrOffset = shaderResourceDescsPtrOffsets[shaderIndex];

		const uint64_t descWriteLocation =
			graphicsCommandExecuter->getShaderResourceDescsWriteLocation(ShaderType);

		const uint32_t descCount = static_cast<uint32_t>(descWriteLocation - descPtrOffset);

		shaderResourceDescsPtrOffsets[shaderIndex] = descWriteLocation;

		//本批写入覆盖的槽位都要先失效
		const uint32_t resetFlags =
			static_cast<uint32_t>(((1ull << numConstantValues) - 1ull) << constantWriteOffset);

		if ((shaderConstantsWrittenMask[shaderIndex] & resetFlags) != 0u)
		{
			constexpr const char* shaderName =
				ShaderType == D3D12Core::ShaderType::VERTEX ? "顶点着色器" :
				ShaderType == D3D12Core::ShaderType::HULL ? "外壳着色器" :
				ShaderType == D3D12Core::ShaderType::DOMAIN ? "域着色器" :
				ShaderType == D3D12Core::ShaderType::GEOMETRY ? "几何着色器" :
				ShaderType == D3D12Core::ShaderType::PIXEL ? "像素着色器" :
				ShaderType == D3D12Core::ShaderType::COMPUTE ? "计算着色器" :
				ShaderType == D3D12Core::ShaderType::AMPLIFICATION ? "放大着色器" :
				ShaderType == D3D12Core::ShaderType::MESH ? "网格着色器" : "未知着色器";

			THROWLOG(LOGERROR() << "侦测到同一批次内重复写入了" << shaderName << "的常量位置！");
		}

		shaderConstantsWrittenMask[shaderIndex] |= resetFlags;

		shaderConstantsPtrOffsets[shaderIndex] =
			graphicsCommandExecuter->getShaderConstantsWriteLocation(ShaderType);

		if constexpr (ShaderType == D3D12Core::ShaderType::VERTEX)
		{
			auto* const command = SetVSConstantsCommand::acquire();

			command->set(dataPtrOffset, numConstantValues, constantWriteOffset, descPtrOffset, descCount, resetFlags);

			setRootParameterCommands.push(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::HULL)
		{
			auto* const command = SetHSConstantsCommand::acquire();

			command->set(dataPtrOffset, numConstantValues, constantWriteOffset, descPtrOffset, descCount, resetFlags);

			setRootParameterCommands.push(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::DOMAIN)
		{
			auto* const command = SetDSConstantsCommand::acquire();

			command->set(dataPtrOffset, numConstantValues, constantWriteOffset, descPtrOffset, descCount, resetFlags);

			setRootParameterCommands.push(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::GEOMETRY)
		{
			auto* const command = SetGSConstantsCommand::acquire();

			command->set(dataPtrOffset, numConstantValues, constantWriteOffset, descPtrOffset, descCount, resetFlags);

			setRootParameterCommands.push(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::PIXEL)
		{
			auto* const command = SetPSConstantsCommand::acquire();

			command->set(dataPtrOffset, numConstantValues, constantWriteOffset, descPtrOffset, descCount, resetFlags);

			setRootParameterCommands.push(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::COMPUTE)
		{
			auto* const command = SetCSConstantsCommand::acquire();

			command->set(dataPtrOffset, numConstantValues, constantWriteOffset, descPtrOffset, descCount, resetFlags);

			setRootParameterCommands.push(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::AMPLIFICATION)
		{
			auto* const command = SetASConstantsCommand::acquire();

			command->set(dataPtrOffset, numConstantValues, constantWriteOffset, descPtrOffset, descCount, resetFlags);

			setRootParameterCommands.push(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::MESH)
		{
			auto* const command = SetMSConstantsCommand::acquire();

			command->set(dataPtrOffset, numConstantValues, constantWriteOffset, descPtrOffset, descCount, resetFlags);

			setRootParameterCommands.push(command);
		}

		shaderConstantsStartOffsets[shaderIndex] = UINT32_MAX;

		numShaderConstantsValues[shaderIndex] = 0;
	}

	template<D3D12Core::ShaderType ShaderType>
	void GraphicsContext::setShaderConstantBuffer(const Resource::ConstantBufferDesc& constantBuffer)
	{
		if constexpr (ShaderType == D3D12Core::ShaderType::VERTEX)
		{
			auto* const command = SetVSConstantBufferCommand::acquire();

			command->set(constantBuffer);

			setRootParameterCommands.push(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::HULL)
		{
			auto* const command = SetHSConstantBufferCommand::acquire();

			command->set(constantBuffer);

			setRootParameterCommands.push(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::DOMAIN)
		{
			auto* const command = SetDSConstantBufferCommand::acquire();

			command->set(constantBuffer);

			setRootParameterCommands.push(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::GEOMETRY)
		{
			auto* const command = SetGSConstantBufferCommand::acquire();

			command->set(constantBuffer);

			setRootParameterCommands.push(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::PIXEL)
		{
			auto* const command = SetPSConstantBufferCommand::acquire();

			command->set(constantBuffer);

			setRootParameterCommands.push(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::COMPUTE)
		{
			auto* const command = SetCSConstantBufferCommand::acquire();

			command->set(constantBuffer);

			setRootParameterCommands.push(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::AMPLIFICATION)
		{
			auto* const command = SetASConstantBufferCommand::acquire();

			command->set(constantBuffer);

			setRootParameterCommands.push(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::MESH)
		{
			auto* const command = SetMSConstantBufferCommand::acquire();

			command->set(constantBuffer);

			setRootParameterCommands.push(command);
		}
	}

	template<D3D12Core::ShaderType ShaderType>
	void GraphicsContext::setShaderConstantBuffer(const Resource::IndexTableDesc& indexTable)
	{
		if (indexTable.updater && !indexTable.updater->getInCheckedList())
		{
			indexTable.updater->setInCheckedList(true);

			indexTableUpdateList.push_back(indexTable);
		}

		if constexpr (ShaderType == D3D12Core::ShaderType::VERTEX)
		{
			auto* const command = SetVSIndexTableCommand::acquire();

			command->set(indexTable);

			setRootParameterCommands.push(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::HULL)
		{
			auto* const command = SetHSIndexTableCommand::acquire();

			command->set(indexTable);

			setRootParameterCommands.push(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::DOMAIN)
		{
			auto* const command = SetDSIndexTableCommand::acquire();

			command->set(indexTable);

			setRootParameterCommands.push(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::GEOMETRY)
		{
			auto* const command = SetGSIndexTableCommand::acquire();

			command->set(indexTable);

			setRootParameterCommands.push(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::PIXEL)
		{
			auto* const command = SetPSIndexTableCommand::acquire();

			command->set(indexTable);

			setRootParameterCommands.push(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::COMPUTE)
		{
			auto* const command = SetCSIndexTableCommand::acquire();

			command->set(indexTable);

			setRootParameterCommands.push(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::AMPLIFICATION)
		{
			auto* const command = SetASIndexTableCommand::acquire();

			command->set(indexTable);

			setRootParameterCommands.push(command);
		}
		else if constexpr (ShaderType == D3D12Core::ShaderType::MESH)
		{
			auto* const command = SetMSIndexTableCommand::acquire();

			command->set(indexTable);

			setRootParameterCommands.push(command);
		}
	}

	template<size_t N>
	inline void GraphicsContext::setRenderTargets(const Resource::RenderTargetDesc (&renderTargets)[N],
	                                              const Resource::DepthStencilDesc& depthStencil)
	{
		if (N > D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT)
		{
			THROWLOG(LOGERROR() << "无法绑定超过" << D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT << "个渲染目标");
		}

		for (uint32_t i = 0; i < N; i++)
		{
			graphicsCommandExecuter->pushRenderTargetDesc(renderTargets[i]);

			graphicsCommandExecuter->pushRenderTargetHandle(renderTargets[i].rtvHandle);

			graphicsCommandExecuter->pushRenderTargetFormat(renderTargets[i].rtvFormat);
		}

		auto* const command = SetRenderTargetsCommand::acquire();

		command->set(renderTargetDescsPtrOffset,
		             renderTargetHandlesPtrOffset,
		             renderTargetFormatsPtrOffset,
		             N,
		             depthStencil);

		pushGraphicsCommand(command);

		renderTargetDescsPtrOffset = graphicsCommandExecuter->getRenderTargetDescsWriteLocation();

		renderTargetHandlesPtrOffset = graphicsCommandExecuter->getRenderTargetHandlesWriteLocation();

		renderTargetFormatsPtrOffset = graphicsCommandExecuter->getRenderTargetFormatsWriteLocation();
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

		for (uint32_t i = 0; i < N; i++)
		{
			graphicsCommandExecuter->pushVertexBufferDesc(vertexBuffers[i]);

			graphicsCommandExecuter->pushVertexBufferView(vertexBuffers[i].vbv);
		}

		auto* const command = SetVertexBuffersCommand::acquire();

		command->set(vertexBufferDescsPtrOffset, vertexBufferViewsPtrOffset, N, startSlot);

		pushGraphicsCommand(command);

		vertexBufferDescsPtrOffset = graphicsCommandExecuter->getVertexBufferDescsWriteLocation();

		vertexBufferViewsPtrOffset = graphicsCommandExecuter->getVertexBufferViewsWriteLocation();
	}
}

#endif // !_GEAR_CORE_GRAPHICSCONTEXT_H_
