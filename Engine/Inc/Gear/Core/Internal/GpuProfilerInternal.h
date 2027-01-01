#pragma once

#ifndef _GEAR_CORE_GPUPROFILER_INTERNAL_H_
#define _GEAR_CORE_GPUPROFILER_INTERNAL_H_

#include <directx/d3d12.h>

#include <cstdint>

namespace Gear::Core::D3D12Core
{
	class GraphicsCommandList;
}

namespace Gear::Core::GpuProfiler::Internal
{
	// 在 RenderEngineImpl 创建图形命令队列之后调用
	void initialize(ID3D12CommandQueue* const commandQueue);

	// 在 RenderEngineImpl 析构时调用
	void release();

	// 在 RenderEngineImpl::beginFrame 开头调用：
	// 读取上一轮已完成的 GPU 时间戳结果并更新统计，然后重置当前帧的录制状态
	void beginFrame();

	// 在 RenderEngineImpl::endFrame 中向最后执行的命令列表录制一次 ResolveQueryData
	void resolveFrame(const D3D12Core::GraphicsCommandList* const commandList);

	// 由 GraphicsCommandList::beginEvent/endEvent 调用（仅 PROFILE 编译）
	// name必须为字符串字面量（由 GraphicsCommandList::beginEvent的模板约束保证）
	void beginEvent(const D3D12Core::GraphicsCommandList* const commandList, const char* const name);

	void endEvent(const D3D12Core::GraphicsCommandList* const commandList);

	// 命令列表打开/关闭时清空该命令列表未配对的事件栈
	void resetEvents(const D3D12Core::GraphicsCommandList* const commandList);
}

#endif // !_GEAR_CORE_GPUPROFILER_INTERNAL_H_
