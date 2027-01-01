#pragma once

#ifndef _GEAR_CORE_GRAPHICSCONTEXT_H_
#define _GEAR_CORE_GRAPHICSCONTEXT_H_

#include "GraphicsCommand/GraphicsCommandExecuter.h"

#include <Gear/Core/GraphicsCommand/ClearCommandDesc.h>

#include <Gear/Core/GraphicsCommand/GraphicsCommand.h>

#include <Gear/Core/GraphicsCommand/GpuEventCommand.h>

#include <Gear/Core/GraphicsCommand/LambdaCommand.h>

#include <Gear/Core/GraphicsCommand/SetRenderTargetsCommandBase.h>

#include <Gear/Core/GraphicsCommand/SetShaderConstantBufferCommand.h>

#include <Gear/Core/GraphicsCommand/SetShaderConstantsCommand.h>

#include <Gear/Core/GraphicsCommand/SetShaderResourcesCommand.h>

#include <Gear/Core/GraphicsCommand/SetShaderIndexTableCommand.h>

#include <Gear/Core/GraphicsCommand/SetVertexBuffersCommand.h>

#include <Gear/Utils/BitmaskArray.h>

//创建一个作用域，内置默认值为 0 的临时偏移 co
//每个着色器的常量设置对应一个 SETCONSTS 宏
#define SETCONSTS(...) \
	{ \
		uint32_t co = 0u; \
		__VA_ARGS__ \
	}

namespace Gear::Core::D3D12Resource
{
	class ShaderBindingInfo;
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
	/// 图形上下文负责在 begin() 与 end() 之间录制一帧的渲染命令，命令会在 end() 中按顺序真正提交给底层命令列表。
	/// 大多数 set* 方法只是把状态记录为“待提交”，会在下一次合法 draw/dispatch（或清屏命令）时才会生成实际命令并执行：
	/// - 图形状态（渲染目标、顶点/索引缓冲、拓扑、视口、剪刀矩形、图形着色器常量等）在下一个合法 draw()/drawIndexed() 时提交；
	/// - 计算状态（计算着色器常量与根常量缓冲）在下一个合法 dispatch*() 时提交；
	/// - clearRenderTarget/clearDepthStencil/clearUnorderedAccess 会在下一个合法 draw/dispatch 前提交；若直到帧尾都没有后续 draw/dispatch，则会在 end() 中提交并执行；
	/// - clearDefRenderTarget 以及 pushCustomGraphicsCommand 会立即入队，按入队顺序在 end() 中执行。
	/// 同一批次内重复设置同一状态通常是“后写覆盖先写”，Debug 下会对部分操作输出警告；未被任何合法 draw/dispatch 提交的 pending 渲染状态会在 end()/begin() 时被丢弃，但延迟清理请求会在帧尾 end() 中执行。
	/// 每个 PASS 必须先调用 setPipelineState()，再设置该 PASS 的着色器常量/根常量缓冲/描述符等状态；否则这些设置可能被 setPipelineState() 丢弃。
	/// 注意：禁止将 UAV 用于只读用途，否则引擎会插入不必要的 UAV 屏障
	/// </summary>
	class GraphicsContext
	{
	public:

		GraphicsContext(const GraphicsContext&) = delete;

		void operator=(const GraphicsContext&) = delete;

		//创建一个空的图形上下文；录制一帧前必须先调用 begin()，录制结束后必须调用 end()
		GraphicsContext();

		~GraphicsContext();

		//将 data 拷贝到 updateResources.uploadHeap 的开头，并安排一次上传堆到目标缓冲的拷贝命令
		//调用顺序：需在 begin()/end() 之间调用；真正的 GPU 拷贝命令会与其他 updateResource 一起被重排到 end() 最前面执行
		//重复/异常：size 为 0 或大于上传堆容量时跳过（Debug 警告）；同一帧内重复使用同一个 uploadHeap 时，后写入的 CPU 数据会覆盖先写入的数据，所有拷贝命令都会读到最后一次写入的内容
		void updateBuffer(const Resource::BufferUpdateResources& updateResources,
		                  const void* const data,
		                  const uint32_t size);

		//安排一次从上传堆到目标缓冲的拷贝命令
		//调用顺序：在 begin()/end() 之间调用；会在 end() 中最先执行，早于本帧所有 draw/dispatch，因此不要依赖本帧前序渲染结果
		//重复/异常：多次调用都会保留并按调用顺序执行，底层资源状态会在执行时自动追踪
		void updateResource(const Resource::BufferUpdateDesc& updateDesc);

		//安排一次从上传堆到目标纹理的拷贝命令
		//调用顺序：在 begin()/end() 之间调用；会在 end() 中最先执行，早于本帧所有 draw/dispatch
		//重复/异常：多次调用都会保留并按调用顺序执行，目标纹理的具体子资源范围由 updateDesc 决定
		void updateResource(const Resource::TextureUpdateDesc& updateDesc);

		//以下的方法用于设置每个着色器独享的根常量（对应 HLSL 中的 PER_INVOKE_CONSTANTS 根常量缓冲）

		//把 N 个资源描述符索引写入顶点着色器待提交根常量的 [offset, offset+N) 位置，并把 offset 前进 N
		//调用顺序：必须在 setPipelineState(GraphicsState) 之后、下一次合法 draw()/drawIndexed() 之前调用；会在 draw 时随图形状态一并提交
		//重复/重叠：同一批次内重复写入相同常量位置时后写覆盖先写（Debug 警告）；写入区间溢出 32 个常量时整次跳过（Debug 警告）
		template<size_t N>
		void setVSConstants(const Resource::ShaderResourceDesc (&descs)[N], uint32_t& offset);

		//写入外壳着色器待提交根常量并前进 offset；调用顺序、重复/溢出规则与 setVSConstants 相同，在下一个合法 draw()/drawIndexed() 时提交
		template<size_t N>
		void setHSConstants(const Resource::ShaderResourceDesc (&descs)[N], uint32_t& offset);

		//写入域着色器待提交根常量并前进 offset；调用顺序、重复/溢出规则与 setVSConstants 相同，在下一个合法 draw()/drawIndexed() 时提交
		template<size_t N>
		void setDSConstants(const Resource::ShaderResourceDesc (&descs)[N], uint32_t& offset);

		//写入几何着色器待提交根常量并前进 offset；调用顺序、重复/溢出规则与 setVSConstants 相同，在下一个合法 draw()/drawIndexed() 时提交
		template<size_t N>
		void setGSConstants(const Resource::ShaderResourceDesc (&descs)[N], uint32_t& offset);

		//写入像素着色器待提交根常量并前进 offset；调用顺序、重复/溢出规则与 setVSConstants 相同，在下一个合法 draw()/drawIndexed() 时提交
		template<size_t N>
		void setPSConstants(const Resource::ShaderResourceDesc (&descs)[N], uint32_t& offset);

		//写入计算着色器待提交根常量并前进 offset；调用顺序、重复/溢出规则与 setVSConstants 相同，在下一个合法 dispatch*() 时提交
		template<size_t N>
		void setCSConstants(const Resource::ShaderResourceDesc (&descs)[N], uint32_t& offset);

		//把 structVal 的原始字节按 32 位字写入顶点着色器待提交根常量，并把 offset 前进 sizeof(StructType)/4
		//调用顺序：必须在 setPipelineState(GraphicsState) 之后、下一次合法 draw()/drawIndexed() 之前；结构体布局必须与 HLSL 侧完全一致（按 4 字节字逐个写入，不做额外对齐转换）
		//重复/重叠：同一批次内重叠位置后写覆盖先写（Debug 警告）；写入区间溢出 32 个常量时跳过
		template<typename StructType>
			requires std::is_class_v<StructType>
		void setVSConstants(const StructType& structVal, uint32_t& offset);

		//写入外壳着色器待提交根常量并前进 sizeof(StructType)/4；布局与调用顺序规则同 setVSConstants，在下一个合法 draw()/drawIndexed() 时提交
		template<typename StructType>
			requires std::is_class_v<StructType>
		void setHSConstants(const StructType& structVal, uint32_t& offset);

		//写入域着色器待提交根常量并前进 sizeof(StructType)/4；布局与调用顺序规则同 setVSConstants，在下一个合法 draw()/drawIndexed() 时提交
		template<typename StructType>
			requires std::is_class_v<StructType>
		void setDSConstants(const StructType& structVal, uint32_t& offset);

		//写入几何着色器待提交根常量并前进 sizeof(StructType)/4；布局与调用顺序规则同 setVSConstants，在下一个合法 draw()/drawIndexed() 时提交
		template<typename StructType>
			requires std::is_class_v<StructType>
		void setGSConstants(const StructType& structVal, uint32_t& offset);

		//写入像素着色器待提交根常量并前进 sizeof(StructType)/4；布局与调用顺序规则同 setVSConstants，在下一个合法 draw()/drawIndexed() 时提交
		template<typename StructType>
			requires std::is_class_v<StructType>
		void setPSConstants(const StructType& structVal, uint32_t& offset);

		//写入计算着色器待提交根常量并前进 sizeof(StructType)/4；布局与调用顺序规则同 setVSConstants，在下一个合法 dispatch*() 时提交
		template<typename StructType>
			requires std::is_class_v<StructType>
		void setCSConstants(const StructType& structVal, uint32_t& offset);

		//把 data 指向的 numValues 个 32 位字写入顶点着色器待提交根常量 [offset, offset+numValues)，并把 offset 前进 numValues
		//调用顺序：必须在 setPipelineState(GraphicsState) 之后、下一次合法 draw()/drawIndexed() 之前；会在 draw 时提交
		//重复/重叠：覆盖该区间内之前待提交的常量与描述符（Debug 警告）；numValues 为 0、data 为空或区间溢出 32 个常量时跳过（Debug 警告）
		void setVSConstants(const uint32_t numValues, const void* const data, uint32_t& offset);

		//写入外壳着色器待提交根常量并前进 offset；规则与 setVSConstants(numValues,...) 相同，在下一个合法 draw()/drawIndexed() 时提交
		void setHSConstants(const uint32_t numValues, const void* const data, uint32_t& offset);

		//写入域着色器待提交根常量并前进 offset；规则与 setVSConstants(numValues,...) 相同，在下一个合法 draw()/drawIndexed() 时提交
		void setDSConstants(const uint32_t numValues, const void* const data, uint32_t& offset);

		//写入几何着色器待提交根常量并前进 offset；规则与 setVSConstants(numValues,...) 相同，在下一个合法 draw()/drawIndexed() 时提交
		void setGSConstants(const uint32_t numValues, const void* const data, uint32_t& offset);

		//写入像素着色器待提交根常量并前进 offset；规则与 setVSConstants(numValues,...) 相同，在下一个合法 draw()/drawIndexed() 时提交
		void setPSConstants(const uint32_t numValues, const void* const data, uint32_t& offset);

		//写入计算着色器待提交根常量并前进 offset；规则与 setVSConstants(numValues,...) 相同，在下一个合法 dispatch*() 时提交
		void setCSConstants(const uint32_t numValues, const void* const data, uint32_t& offset);

		//设置顶点着色器的根常量缓冲（HLSL 中的 PER_INVOKE_CBUFFER）
		//调用顺序：在 setPipelineState(GraphicsState) 之后、下一次合法 draw()/drawIndexed() 之前；实际绑定在 draw 前的收尾阶段完成
		//重复/异常：同一批次重复设置后写覆盖先写（Debug 警告提示丢弃前一次设置）；每个着色器阶段只有一个根常量缓冲槽位
		void setVSConstantBuffer(const Resource::ConstantBufferDesc& constantBuffer);

		//设置外壳着色器的根常量缓冲；调用顺序、重复规则与 setVSConstantBuffer 相同，在下一个合法 draw()/drawIndexed() 时提交
		void setHSConstantBuffer(const Resource::ConstantBufferDesc& constantBuffer);

		//设置域着色器的根常量缓冲；调用顺序、重复规则与 setVSConstantBuffer 相同，在下一个合法 draw()/drawIndexed() 时提交
		void setDSConstantBuffer(const Resource::ConstantBufferDesc& constantBuffer);

		//设置几何着色器的根常量缓冲；调用顺序、重复规则与 setVSConstantBuffer 相同，在下一个合法 draw()/drawIndexed() 时提交
		void setGSConstantBuffer(const Resource::ConstantBufferDesc& constantBuffer);

		//设置像素着色器的根常量缓冲；调用顺序、重复规则与 setVSConstantBuffer 相同，在下一个合法 draw()/drawIndexed() 时提交
		void setPSConstantBuffer(const Resource::ConstantBufferDesc& constantBuffer);

		//设置计算着色器的根常量缓冲；调用顺序、重复规则同 setVSConstantBuffer，在下一个合法 dispatch*() 时提交
		void setCSConstantBuffer(const Resource::ConstantBufferDesc& constantBuffer);

		//使用索引表设置顶点着色器的根常量缓冲；索引表绑定在下一个合法 draw()/drawIndexed() 时提交
		//调用顺序与重复规则同 setVSConstantBuffer；若索引表带自动 updater，会在 end() 执行渲染命令前先更新其 GPU 内容
		void setVSConstantBuffer(const Resource::IndexTableDesc& indexTable);

		//使用索引表设置外壳着色器的根常量缓冲；规则同 setVSConstantBuffer(indexTable)，在下一个合法 draw()/drawIndexed() 时提交
		void setHSConstantBuffer(const Resource::IndexTableDesc& indexTable);

		//使用索引表设置域着色器的根常量缓冲；规则同 setVSConstantBuffer(indexTable)，在下一个合法 draw()/drawIndexed() 时提交
		void setDSConstantBuffer(const Resource::IndexTableDesc& indexTable);

		//使用索引表设置几何着色器的根常量缓冲；规则同 setVSConstantBuffer(indexTable)，在下一个合法 draw()/drawIndexed() 时提交
		void setGSConstantBuffer(const Resource::IndexTableDesc& indexTable);

		//使用索引表设置像素着色器的根常量缓冲；规则同 setVSConstantBuffer(indexTable)，在下一个合法 draw()/drawIndexed() 时提交
		void setPSConstantBuffer(const Resource::IndexTableDesc& indexTable);

		//使用索引表设置计算着色器的根常量缓冲；规则同 setVSConstantBuffer(indexTable)，在下一个合法 dispatch*() 时提交
		void setCSConstantBuffer(const Resource::IndexTableDesc& indexTable);

		//开始一个新的图形 PASS，设置该 PASS 使用的图形管线状态
		//调用顺序：必须放在新 PASS 的最前面，之后才能设置本 PASS 的着色器常量/根常量缓冲/描述符及 draw；会在下一次合法 draw()/drawIndexed() 时才真正切换 D3D12 管线状态
		//重复/覆盖：再次调用会丢弃尚未提交的图形/计算管线状态、所有待提交的着色器常量/根常量缓冲/描述符设置以及 blend/rasterizer/depth 动态覆盖（Debug 警告），但不会清空渲染目标、顶点/索引缓冲、拓扑、视口、剪刀矩形等待提交状态
		void setPipelineState(D3D12Core::GraphicsState& graphicsPipelineState);

		//开始一个新的计算 PASS，设置该 PASS 使用的计算管线状态
		//调用顺序：必须放在新 PASS 的最前面，之后才能设置计算着色器常量/根常量缓冲及 dispatch；会在下一次合法 dispatch*() 时才真正切换 D3D12 计算管线状态
		//重复/覆盖：再次调用会丢弃尚未提交的管线状态、所有待提交的着色器常量/根常量缓冲/描述符设置以及动态渲染状态（Debug 警告）
		void setPipelineState(D3D12Core::ComputeState& computePipelineState);

		//动态覆盖当前图形管线状态的混合状态（不修改 GraphicsState 本身）
		//调用顺序：在 setPipelineState(GraphicsState) 之后、下一次合法 draw()/drawIndexed() 之前；会随图形状态批处理在下一次 draw 时提交并参与管线状态缓存
		//重复：同一批次内后写覆盖先写，绘制完成后清空 pending 标记（底层命令列表保留已提交的状态）
		void setBlendState(const D3D12_BLEND_DESC& blendState);

		//动态覆盖当前图形管线状态的光栅化状态（不修改 GraphicsState 本身）
		//调用顺序：在 setPipelineState(GraphicsState) 之后、下一次合法 draw()/drawIndexed() 之前；在下一个合法 draw 时提交
		//重复：同一批次内后写覆盖先写；切换到计算 PASS 或新 PASS 时未提交的覆盖会被丢弃
		void setRasterizerState(const D3D12_RASTERIZER_DESC& rasterizerState);

		//动态覆盖当前图形管线状态的深度模板状态（不修改 GraphicsState 本身）
		//调用顺序：在 setPipelineState(GraphicsState) 之后、下一次合法 draw()/drawIndexed() 之前；在下一个合法 draw 时提交
		//重复：同一批次内后写覆盖先写；切换到计算 PASS 或新 PASS 时未提交的覆盖会被丢弃
		void setDepthStencilState(const D3D12_DEPTH_STENCIL_DESC& depthStencilState);

		//以下的方法用于设置渲染目标

		//设置本 PASS 的渲染目标与可选深度模板目标
		//调用顺序：在 setPipelineState(GraphicsState) 之后、下一次合法 draw()/drawIndexed() 之前；会在下一个合法 draw 时连同视口/拓扑一起提交；dispatch 不会消费该设置
		//重复/覆盖：同一批次内重复设置时后写完全覆盖先写（Debug 警告）；若直到 end()/下一次 begin() 都没有合法 draw 消费，会被丢弃并警告
		template<size_t N>
		void setRenderTargets(const Resource::RenderTargetDesc (&renderTargets)[N],
		                      const Resource::DepthStencilDesc& depthStencil = {});

		//只设置深度模板目标（不设置颜色渲染目标）
		//调用顺序与重复/覆盖规则同 setRenderTargets(renderTargets,...)：在下一个合法 draw()/drawIndexed() 之前设置，后写覆盖先写，未被合法 draw 消费则丢弃
		void setRenderTargets(const Resource::DepthStencilDesc& depthStencil);

		//将交换链后备缓冲设置为渲染目标（不设置深度模板目标）
		//调用顺序：在下一个合法 draw()/drawIndexed() 之前；重复设置时后写覆盖先写（Debug 警告），会在下一次合法 draw 时提交
		void setDefRenderTarget();

		//立即入队一条后备缓冲清理命令，不进入延迟清理队列
		//调用顺序：在 begin()/end() 之间调用；按入队顺序在 end() 中执行（会早于之后 flush 出来的 draw 状态命令），重复调用会依次执行多条清理命令
		void clearDefRenderTarget(const float clearValue[4]);

		//将多重采样源纹理解析到单采样目标纹理
		//调用顺序：在 begin()/end() 之间调用，建议紧跟在对应绘制PASS的draw之后；会立即入队，在end()中按入队顺序执行
		//生成命令前会校验源/目标mip尺寸、格式等；异常时不生成命令，Debug模式下会输出警告并说明原因
		void resolveSubresource(const Resource::ResolveSubresourceDesc& dstDesc,
		                        const Resource::ResolveSubresourceDesc& srcDesc);

		//请求清理一个渲染目标视图，延迟到下一个合法 draw()/drawIndexed()/dispatch*() 前执行
		//调用顺序：在 begin()/end() 之间调用即可；实际会在 end() 中、对应 draw/dispatch 之前执行；若帧内没有后续 draw/dispatch，则在 end() 帧尾执行；若同一批次重复请求清理同一资源，后写覆盖先写（Debug 警告）
		//异常/冲突：若资源同时被用作深度模板或 UAV，该清理请求会被丢弃（Debug 警告）
		void clearRenderTarget(const Resource::RenderTargetDesc& desc, const float clearValue[4]);

		//请求清理一个深度模板视图，延迟到下一个合法 draw()/drawIndexed()/dispatch*() 前执行
		//调用顺序与重复/覆盖规则同 clearRenderTarget；flags 为 0 时直接忽略，若资源同时被用作 RTV/UAV 会被丢弃（Debug 警告）
		void clearDepthStencil(const Resource::DepthStencilDesc& desc,
		                       const D3D12_CLEAR_FLAGS flags,
		                       const float depth,
		                       const uint8_t stencil);

		//请求清理一个无序访问视图（浮点值），延迟到下一个合法 draw()/drawIndexed()/dispatch*() 前执行
		//调用顺序与重复/覆盖规则同 clearRenderTarget；若资源同时被用作 RTV/DSV 会被丢弃（Debug 警告）；若帧内没有后续 draw/dispatch，则在 end() 帧尾执行
		void clearUnorderedAccess(const Resource::UnorderedAccessDesc& desc, const float values[4]);

		//请求清理一个无序访问视图（无符号整数值），延迟到下一个合法 draw()/drawIndexed()/dispatch*() 前执行
		//调用顺序与重复/覆盖规则同上；重复请求同一资源时后写覆盖先写（Debug 警告）
		void clearUnorderedAccess(const Resource::UnorderedAccessDesc& desc, const uint32_t values[4]);

		//设置从 startSlot 开始的 N 个顶点缓冲槽位
		//调用顺序：在 setPipelineState(GraphicsState) 之后、下一个合法 draw()/drawIndexed() 之前；会在下一个合法 draw 时以 SetVertexBuffers 提交
		//重复/异常：同一批次内重复设置相同槽位时后写覆盖先写（Debug 警告）；startSlot+N 超过 16 时整次跳过（Debug 警告）；未在合法 draw 前消费的设置会在下一次 begin() 被丢弃
		template<size_t N>
		void setVertexBuffers(const Resource::VertexBufferDesc (&vertexBuffers)[N], const uint32_t startSlot);

		//设置当前 PASS 的索引缓冲
		//调用顺序：在 setPipelineState(GraphicsState) 之后、下一个合法 drawIndexed() 之前；会在下一个合法 draw 时提交
		//重复/异常：同一批次内重复设置后写覆盖先写（Debug 警告）；未在合法 draw 前消费会在下一次 begin() 被丢弃；drawIndexed 前未设置时执行器会解绑旧索引缓冲
		void setIndexBuffer(const Resource::IndexBufferDesc& indexBuffers);

		//设置图元拓扑，会影响图形管线状态 UID（拓扑类型参与管线状态缓存）
		//调用顺序：在 setPipelineState(GraphicsState) 之后、下一个合法 draw()/drawIndexed() 之前；会在下一个合法 draw 时提交
		//重复：同一批次内重复设置后写覆盖先写（Debug 警告）；未在合法 draw 前消费会在下一次 begin() 被丢弃
		void setPrimitiveTopology(const D3D12_PRIMITIVE_TOPOLOGY topology);

		//设置一组视口（最多 D3D12_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE 个）
		//调用顺序：在下一个合法 draw()/drawIndexed() 之前；会复制数据到 pending 缓存并在 draw 时一次性提交
		//重复/异常：viewports 为空或数量为 0/超上限时跳过（Debug 警告）；同一批次重复设置时后写覆盖先写（Debug 警告）；未在合法 draw 前消费会在下一次 begin() 被丢弃
		void setViewports(const D3D12_VIEWPORT* const viewports, const uint32_t numViewports);

		//设置一组视口（数组重载），规则同 setViewports(viewports, numViewports)
		template<size_t N>
		void setViewports(const D3D12_VIEWPORT (&viewports)[N])
		{
			setViewports(viewports, static_cast<uint32_t>(N));
		}

		//设置单个视口（按引用传入），等价于 setViewports(&viewport, 1)
		//调用顺序/重复规则同 setViewports(const D3D12_VIEWPORT*, uint32_t)
		void setViewport(const D3D12_VIEWPORT& viewport);

		//以宽度和高度设置单个视口，起点为 (0,0)，深度范围 [0,1]
		//调用顺序/重复规则同 setViewport(const D3D12_VIEWPORT&)
		void setViewport(const float width, const float height);

		//以宽度和高度设置单个视口，起点为 (0,0)，深度范围 [0,1]
		//调用顺序/重复规则同 setViewport(const D3D12_VIEWPORT&)
		void setViewport(const uint32_t width, const uint32_t height);

		//以二维尺寸设置单个视口，起点为 (0,0)，深度范围 [0,1]
		//调用顺序/重复规则同 setViewport(const D3D12_VIEWPORT&)
		void setViewport(const DirectX::XMUINT2 dimension);

		//设置一组剪刀矩形（最多 D3D12_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE 个）
		//调用顺序：在下一个合法 draw()/drawIndexed() 之前；会复制数据到 pending 缓存并在 draw 时一次性提交
		//重复/异常：指针为空或数量为 0/超上限时跳过（Debug 警告）；同一批次重复设置时后写覆盖先写（Debug 警告）；未在合法 draw 前消费会在下一次 begin() 被丢弃
		void setScissorRects(const D3D12_RECT* const scissorRects, const uint32_t numScissorRects);

		//设置一组剪刀矩形（数组重载），规则同 setScissorRects(scissorRects, numScissorRects)
		template<size_t N>
		void setScissorRects(const D3D12_RECT (&scissorRects)[N])
		{
			setScissorRects(scissorRects, static_cast<uint32_t>(N));
		}

		//设置单个剪刀矩形（按引用传入），等价于 setScissorRects(&scissorRect, 1)
		//调用顺序/重复规则同 setScissorRects(const D3D12_RECT*, uint32_t)
		void setScissorRect(const D3D12_RECT& scissorRect);

		//以整数边界设置单个剪刀矩形，等价于 setScissorRect(const D3D12_RECT&)
		//调用顺序/重复规则同 setScissorRects(const D3D12_RECT*, uint32_t)
		void setScissorRect(const int32_t left, const int32_t top, const int32_t right, const int32_t bottom);

		//以浮点边界设置单个剪刀矩形（转换为整数边界后提交）
		//调用顺序/重复规则同 setScissorRects(const D3D12_RECT*, uint32_t)
		void setScissorRect(const float left, const float top, const float right, const float bottom);

		//以下是帮手方法，同时设置视口和剪刀矩形

		//将视口设为 (0,0,width,height)，并把剪刀矩形设为 (0,0,width,height) 的整屏范围
		//调用顺序/重复规则同 setViewport(...) 与 setScissorRect(...)；两个状态都延迟到下一个合法 draw()/drawIndexed() 时提交
		void setViewportSimple(const float width, const float height);

		//将视口和剪刀矩形设为给定 uint32 尺寸的整屏范围，规则同 setViewportSimple(float, float)
		void setViewportSimple(const uint32_t width, const uint32_t height);

		//将视口和剪刀矩形设为给定二维尺寸的整屏范围，规则同 setViewportSimple(float, float)
		void setViewportSimple(const DirectX::XMUINT2 dimension);

		//绘制顶点/实例
		//调用顺序：每个 PASS 先调用 setPipelineState(GraphicsState)，再设置本 PASS 状态，最后调用 draw()；调用时会把当前 pending 的图形状态 flush 成命令并追加 DrawCommand，底层 D3D12 绘制在 end() 中按命令顺序执行
		//非法/重复：若当前为计算管线或管线类型未知（含互斥与 UNKNOWN），绘制会被忽略，同时丢弃图形阶段非法根常量/根常量缓冲设置（Debug 警告区分互斥/UNKNOWN）；数量为 0 时跳过并丢弃未提交的着色器/渲染状态
		void draw(const uint32_t vertexCountPerInstance,
		          const uint32_t instanceCount,
		          const uint32_t startVertexLocation,
		          const uint32_t startInstanceLocation);

		//绘制一个全屏三角形（等价于 draw(3, 1, 0, 0)）
		//调用顺序/非法处理同 draw(...)
		void drawQuad();

		//绘制索引化顶点/实例
		//调用顺序：在 setPipelineState(GraphicsState) 并设置索引缓冲等状态之后调用；会 flush pending 图形状态并追加 DrawIndexedCommand，底层绘制在 end() 中执行
		//非法/重复：管线类型不匹配或未知时忽略并清理图形阶段非法根常量/根常量缓冲设置（Debug 警告区分互斥/UNKNOWN）；索引/实例数量为 0 时跳过并丢弃未提交的着色器/渲染状态
		void drawIndexed(const uint32_t indexCountPerInstance,
		                 const uint32_t instanceCount,
		                 const uint32_t startIndexLocation,
		                 const int32_t baseVertexLocation,
		                 const uint32_t startInstanceLocation);

		//分发计算线程组（直接指定线程组维度）
		//调用顺序：每个计算 PASS 先调用 setPipelineState(ComputeState)，再设置计算着色器常量/根常量缓冲，最后调用 dispatch；调用时会 flush compute 状态并追加 DispatchGrpCommand，底层 D3D12 分发在 end() 中执行
		//非法/重复：当前为图形管线或管线类型未知（互斥/UNKNOWN）时忽略并清理计算阶段非法根常量/根常量缓冲设置（Debug 警告区分互斥/UNKNOWN）；任一数量为 0 时跳过并丢弃未提交的着色器/渲染状态
		void dispatchGrp(const uint32_t threadGroupCountX,
		                 const uint32_t threadGroupCountY,
		                 const uint32_t threadGroupCountZ);

		//分发计算线程（按计算着色器的线程组维度换算线程数量）
		//调用顺序/非法处理同 dispatchGrp(...)；调用时会 flush compute 状态并追加 DispatchDimCommand，底层分发在 end() 中执行
		void dispatchDim(const uint32_t dispatchThreadCountX,
		                 const uint32_t dispatchThreadCountY,
		                 const uint32_t dispatchThreadCountZ);

		//使用三维线程数量分发计算线程，等价于 dispatchDim(x, y, z)
		//调用顺序/非法处理同 dispatchDim(uint32_t, uint32_t, uint32_t)
		void dispatchDim(const DirectX::XMUINT3 dispatchThreadCount);

		//以下的方法用于标记GPU事件（PIX命名区间与单点标记）
		//调用顺序：必须在 begin()/end() 之间调用；beginEvent与endEvent必须配对（可嵌套）
		//name只接受字符串字面量；PROFILE下同一帧内同名事件的GPU耗时会累加为该帧的一个样本
		//注意：beginEvent如果要统计一个PASS的GPU开销（包含setPipelineState引起的管线状态切换），需要放在setPipelineState之前
		//注意：endEvent必须放在对应的draw/dispatch（真正提交命令的调用）之后！
		//setRenderTargets、setViewports、set*SConstants、set*SConstantBuffer等状态设置只是记录待提交状态，
		//会在下一次合法draw/dispatch时才真正生成命令，因此把endEvent放在这些调用之后（而尚未draw/dispatch）是无效的

		//开始一个GPU事件区间，会随命令入队，在 end() 中按顺序执行
		template<size_t N>
		void beginEvent(const char (&name)[N])
		{
			pushGpuEventCommand(GpuEventCommand::Type::BEGIN, name, 0u);
		}

		//结束最近一次beginEvent开始的GPU事件区间
		void endEvent();

		//在命令流当前位置插入一个GPU单点标记（不参与事件区间与GPU耗时统计）
		template<size_t N>
		void setMarker(const char (&name)[N])
		{
			pushGpuEventCommand(GpuEventCommand::Type::MARKER, name, 0u);
		}

		//推送一条自定义图形命令（会在 end() 中按入队顺序与其他图形命令一起执行）
		//调用顺序：通常用于第三方库或直接操作 D3D12 命令列表的场景；应立即在 begin()/end() 之间调用，命令对象生命周期必须覆盖到 end() 执行完毕
		//副作用：会把最近一次管线状态类型置为 UNKNOWN，之后必须重新 setPipelineState() 才能继续合法 draw/dispatch，否则会被忽略并清理冲突着色器状态；若自定义命令改变了底层绑定，应按需调用执行器的 resetThirdPartyStates() 同步状态
		void pushCustomGraphicsCommand(GraphicsCommand* command);

		//开始一帧录制，由 RenderTask 自动调用
		//行为：重置底层命令列表并清理上一帧残留的未提交状态与命令（Debug 警告），重置管线状态追踪为 UNKNOWN，丢弃未提交的渲染目标/清除/顶点缓冲/索引缓冲/拓扑/视口/剪刀矩形设置并重置命令对象池
		//调用顺序：必须先调用 begin()，再调用其他录制方法，最后调用 end()；不要在 begin() 之前调用本上下文的其他方法
		void begin();

		//结束一帧录制，由 RenderTask/RenderThread 自动调用
		//行为：丢弃仍未提交的管线/着色器/渲染状态；把帧尾残留的延迟清理请求转成清理命令追加到图形命令末尾；先处理动态索引表自动更新，再按顺序执行所有上传堆拷贝命令，最后按入队顺序执行图形命令
		//调用顺序：必须在所有 draw/dispatch 与 set* 调用之后调用；end() 之后到下一次 begin() 之前不要继续录制命令
		void end();

		//返回底层 D3D12 命令列表封装（用于特殊扩展/第三方库直接操作）
		//注意：直接使用它不会更新本上下文的 pending 状态和管线状态追踪；若改变了管线/根签名/绑定状态，调用方需要自行同步（如 pushCustomGraphicsCommand + 执行器 resetThirdPartyStates），返回指针在上下文存活期间有效
		D3D12Core::GraphicsCommandList* getCommandList() const;

	private:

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

		struct PendingClear
		{
			enum class Type : uint8_t
			{
				RTV,
				DSV,
				UAV
			};

			Type type = Type::RTV;

			ClearRenderTargetDesc renderTarget{};

			ClearDepthStencilDesc depthStencil{};

			ClearUnorderedAccessDesc unorderedAccess{};

			D3D12Resource::ShaderBindingInfo* bindingInfo = nullptr;
		};

		struct PendingShaderState
		{
			Utils::BitmaskArray<uint32_t, D3D12Core::RootSignature::maxPerShaderConstants> constants{
				TOSTRING(constants)
			};

			Utils::BitmaskArray<Resource::ShaderResourceDesc::TransitionDesc,
			                    D3D12Core::RootSignature::maxPerShaderConstants>
				descriptors{ TOSTRING(descriptors) };

			PendingRootCBV pendingRootCBV;
		};

		//预留给引擎内部使用的命令推送接口，不会改变管线状态跟踪
		void pushGraphicsCommand(GraphicsCommand* command);

		//推送一条GPU事件/标记命令（不会影响D3D12管线状态跟踪）
		void pushGpuEventCommand(const GpuEventCommand::Type type,
		                         const char* const name,
		                         const uint32_t color);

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

		template<bool IsIllegal>
		bool discardPendingShaderState(const uint32_t shaderIndex);

		bool discardPendingShaderStates();

		bool discardPendingRenderStates();

		bool discardPendingGraphicsPipelineState();

		bool discardPendingComputePipelineState();

		void discardPendingDrawStates();

		void discardPendingPassStates();

		//丢弃除计算着色器外全部图形阶段的非法根常量与根常量缓冲设置
		void discardInvalidGraphicsShaderStates();

		//校验当前管线状态类型是否允许绘制，不允许时警告并清理非法的图形阶段相关设置
		bool validateDrawPipelineState(const bool isIndexed);

		//校验当前管线状态类型是否允许分发，不允许时警告并清理非法的计算阶段相关设置
		bool validateDispatchPipelineState();

		void resetPendingWindowStates();

		D3D12Resource::ShaderBindingInfo* getClearBindingInfo(
			const Resource::RenderTargetDesc& desc) const;

		D3D12Resource::ShaderBindingInfo* getClearBindingInfo(
			const Resource::DepthStencilDesc& desc) const;

		D3D12Resource::ShaderBindingInfo* getClearBindingInfo(
			const Resource::UnorderedAccessDesc& desc) const;

		PendingClear& acquirePendingClear(D3D12Resource::ShaderBindingInfo* const bindingInfo);

		void clearPendingClears();

		void flushPendingClears();

		void flushPendingRenderStates();

		void flushPendingVertexBuffers();

		void flushPendingIndexBuffer();

		void flushPendingPrimitiveTopology();

		void flushPendingViewports();

		void flushPendingScissorRects();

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

		Utils::BitmaskArray<Resource::VertexBufferDesc, D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT>
			pendingVertexBuffers{ TOSTRING(pendingVertexBuffers) };

		Resource::IndexBufferDesc pendingIndexBuffer{};

		bool indexBufferDirty = false;

		D3D12_PRIMITIVE_TOPOLOGY pendingPrimitiveTopology = D3D_PRIMITIVE_TOPOLOGY_UNDEFINED;

		bool primitiveTopologyDirty = false;

		Utils::StaticVector<D3D12_VIEWPORT, D3D12_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE>
			pendingViewports{ TOSTRING(pendingViewports) };

		bool viewportsDirty = false;

		Utils::StaticVector<D3D12_RECT, D3D12_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE>
			pendingScissorRects{ TOSTRING(pendingScissorRects) };

		bool scissorRectsDirty = false;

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

		std::vector<PendingClear> pendingClears;

		//三态设置延迟到 draw 提交
		uint32_t pendingBlendStateId;

		uint32_t pendingRasterizerStateId;

		uint32_t pendingDepthStencilStateId;

		bool blendStateDirty;

		bool rasterizerStateDirty;

		bool depthStencilStateDirty;

		enum class LastPipelineStateType : uint8_t
		{
			UNKNOWN,
			GRAPHICS,
			COMPUTE
		};

		//待提交的管线状态，在第一个有效的 draw/dispatch 时才生成命令
		D3D12Core::GraphicsState* pendingGraphicsState;

		D3D12Core::ComputeState* pendingComputeState;

		//最近一次实际提交到命令流的管线状态类型，经自定义图形命令后失效
		LastPipelineStateType lastPipelineStateType;
	};

	template<bool IsIllegal>
	bool GraphicsContext::discardPendingShaderState(const uint32_t shaderIndex)
	{
		PendingShaderState& shaderState = pendingShaderStates[shaderIndex];

		const bool hasConstants = !shaderState.constants.empty() || !shaderState.descriptors.empty();

		const bool hasRootCBV = shaderState.pendingRootCBV.kind != PendingRootCBV::Kind::NONE;

		if (!hasConstants && !hasRootCBV)
		{
			shaderState.constants.clear();

			shaderState.descriptors.clear();

			return false;
		}

#ifdef _DEBUG
		const D3D12Core::ShaderType shaderType = static_cast<D3D12Core::ShaderType>(shaderIndex);

		if (hasConstants)
		{
			if constexpr (IsIllegal)
			{
				LOGWARNING() << "侦测到非法的" << D3D12Core::getShaderTypeName(shaderType)
							 << "常量设置，已丢弃";
			}
			else
			{
				LOGWARNING() << "侦测到未提交的" << D3D12Core::getShaderTypeName(shaderType)
							 << "常量设置，已丢弃";
			}
		}

		if (hasRootCBV)
		{
			if constexpr (IsIllegal)
			{
				LOGWARNING() << "侦测到非法的" << D3D12Core::getShaderTypeName(shaderType)
							 << "根常量缓冲设置，已丢弃";
			}
			else
			{
				LOGWARNING() << "侦测到未提交的" << D3D12Core::getShaderTypeName(shaderType)
							 << "根常量缓冲设置，已丢弃";
			}
		}
#endif

		shaderState.pendingRootCBV.kind = PendingRootCBV::Kind::NONE;

		shaderState.constants.clear();

		shaderState.descriptors.clear();

		return true;
	}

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
		if constexpr (N == 0)
		{
#ifdef _DEBUG
			LOGWARNING() << "不可写入" << 0 << "个常量，已跳过本次常量设置";
#endif
			return;
		}

		constexpr uint32_t maxConstants = D3D12Core::RootSignature::maxPerShaderConstants;

		if (offset > maxConstants || static_cast<uint32_t>(N) > maxConstants - offset)
		{
#ifdef _DEBUG
			const uint64_t end = static_cast<uint64_t>(offset) + N - 1u;

			LOGWARNING() << "侦测到写入区间[" << offset << ", " << end
						 << "]写入溢出临时缓冲区，上限" << (maxConstants - 1u)
						 << "，已跳过本次常量设置";
#endif
			return;
		}

		constexpr uint32_t shaderIndex = static_cast<uint32_t>(ShaderType);

		PendingShaderState& shaderState = pendingShaderStates[shaderIndex];

#ifdef _DEBUG
		if (shaderState.constants.hasAnyInRange(offset, N))
		{
			LOGWARNING() << "侦测到同一批次内重复写入了" << D3D12Core::getShaderTypeName(ShaderType)
						 << "的常量位置，后写设置将覆盖先写设置";
		}
#endif

		for (uint32_t i = 0; i < static_cast<uint32_t>(N); i++)
		{
			const uint32_t slot = offset + i;

			shaderState.constants.set(slot, descs[i].resourceIndex);

			shaderState.descriptors.set(slot, descs[i].transitionDesc);
		}

		offset += static_cast<uint32_t>(N);
	}

	template<D3D12Core::ShaderType ShaderType>
	void GraphicsContext::setShaderConstants(const uint32_t numValues,
	                                         const void* const data,
	                                         uint32_t& offset)
	{
		if (numValues == 0)
		{
#ifdef _DEBUG
			LOGWARNING() << "不可写入" << 0 << "个常量，已跳过本次常量设置";
#endif
			return;
		}

		if (data == nullptr)
		{
#ifdef _DEBUG
			LOGWARNING() << "传入的根常量数据指针不能为 nullptr，已跳过本次常量设置";
#endif
			return;
		}

		constexpr uint32_t maxConstants = D3D12Core::RootSignature::maxPerShaderConstants;

		if (offset > maxConstants || numValues > maxConstants - offset)
		{
#ifdef _DEBUG
			const uint64_t end = static_cast<uint64_t>(offset) + numValues - 1u;

			LOGWARNING() << "侦测到写入区间[" << offset << ", " << end
						 << "]写入溢出临时缓冲区，上限" << (maxConstants - 1u)
						 << "，已跳过本次常量设置";
#endif
			return;
		}

		constexpr uint32_t shaderIndex = static_cast<uint32_t>(ShaderType);

		PendingShaderState& shaderState = pendingShaderStates[shaderIndex];

#ifdef _DEBUG
		if (shaderState.constants.hasAnyInRange(offset, numValues))
		{
			LOGWARNING() << "侦测到同一批次内重复写入了" << D3D12Core::getShaderTypeName(ShaderType)
						 << "的常量位置，后写设置将覆盖先写设置";
		}
#endif

		const uint32_t* const values = static_cast<const uint32_t*>(data);

		shaderState.constants.setRange(offset, values, numValues);

		shaderState.descriptors.eraseRange(offset, numValues);

		offset += numValues;
	}

	template<D3D12Core::ShaderType ShaderType>
	inline void GraphicsContext::pushShaderConstantsCommand(const uint64_t dataPtrOffset,
	                                                        const uint32_t numConstantValues,
	                                                        const uint32_t constantWriteOffset,
	                                                        const uint32_t resetFlags)
	{
		auto* const command = SetShaderConstantsCommand<ShaderType>::acquire();

		command->set(dataPtrOffset, numConstantValues, constantWriteOffset, resetFlags);

		pushGraphicsCommand(command);
	}

	template<D3D12Core::ShaderType ShaderType>
	inline void GraphicsContext::pushShaderResourcesCommand(const uint64_t descPtrOffset,
	                                                        const uint32_t descCount,
	                                                        const uint32_t descWriteOffset)
	{
		auto* const command = SetShaderResourcesCommand<ShaderType>::acquire();

		command->set(descPtrOffset, descCount, descWriteOffset);

		pushGraphicsCommand(command);
	}

	template<D3D12Core::ShaderType ShaderType>
	void GraphicsContext::flushShaderConstants()
	{
		constexpr uint32_t shaderIndex = static_cast<uint32_t>(ShaderType);

		constexpr uint32_t maxConstants = D3D12Core::RootSignature::maxPerShaderConstants;

		PendingShaderState& shaderState = pendingShaderStates[shaderIndex];

		shaderState.constants.forEachRun(
			[this, &shaderState](const uint32_t startSlot, const uint32_t numConstantValues)
		{
			const uint32_t resetFlags = numConstantValues == maxConstants ?
			                                0xFFFFFFFFu :
			                                (((1u << numConstantValues) - 1u) << startSlot);

			const uint64_t dataOffset = graphicsCommandExecuter->getShaderConstantsWriteLocation(ShaderType);

			graphicsCommandExecuter->pushShaderConstants(
				ShaderType, &shaderState.constants[startSlot], numConstantValues);

			pushShaderConstantsCommand<ShaderType>(dataOffset, numConstantValues, startSlot, resetFlags);
		});

		const uint64_t descBaseOffset =
			graphicsCommandExecuter->getShaderResourceDescsWriteLocation(ShaderType);

		uint32_t descIndex = 0u;

		shaderState.descriptors.forEachRun([this, &shaderState, &descIndex, descBaseOffset](
											   const uint32_t descStartSlot, const uint32_t descCount)
		{
			graphicsCommandExecuter->pushShaderResourceDescs(
				ShaderType, &shaderState.descriptors[descStartSlot], descCount);

			pushShaderResourcesCommand<ShaderType>(descBaseOffset + descIndex, descCount, descStartSlot);

			descIndex += descCount;
		});

		shaderState.constants.clear();

		shaderState.descriptors.clear();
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
			auto* const command = SetShaderConstantBufferCommand<ShaderType>::acquire();

			command->set(pendingRootCBV.constantBuffer);

			pushGraphicsCommand(command);
		}
		else if (pendingRootCBV.kind == PendingRootCBV::Kind::INDEX_TABLE)
		{
			if (pendingRootCBV.indexTable.updater && !pendingRootCBV.indexTable.updater->getInCheckedList())
			{
				pendingRootCBV.indexTable.updater->setInCheckedList(true);

				indexTableUpdateList.push_back(pendingRootCBV.indexTable);
			}

			auto* const command = SetShaderIndexTableCommand<ShaderType>::acquire();

			command->set(pendingRootCBV.indexTable);

			pushGraphicsCommand(command);
		}

		pendingRootCBV.kind = PendingRootCBV::Kind::NONE;
	}

	template<size_t N>
	inline void GraphicsContext::setRenderTargets(const Resource::RenderTargetDesc (&renderTargets)[N],
	                                              const Resource::DepthStencilDesc& depthStencil)
	{
		if (N > D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT)
		{
#ifdef _DEBUG
			LOGWARNING() << "无法绑定超过" << D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT
						 << "个渲染目标，已跳过本次渲染目标设置";
#endif
			return;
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
#ifdef _DEBUG
			LOGWARNING() << "无法绑定超过" << D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT
						 << "个顶点缓冲，已跳过本次顶点缓冲设置";
#endif
			return;
		}

#ifdef _DEBUG
		if (pendingVertexBuffers.hasAnyInRange(startSlot, N))
		{
			LOGWARNING() << "侦测到同一批次内重复设置了顶点缓冲槽位，后写设置将覆盖先写设置";
		}
#endif

		pendingVertexBuffers.setRange(startSlot, vertexBuffers);
	}
}

#endif // !_GEAR_CORE_GRAPHICSCONTEXT_H_
