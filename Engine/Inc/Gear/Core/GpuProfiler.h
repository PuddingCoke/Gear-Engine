#pragma once

#ifndef _GEAR_CORE_GPUPROFILER_H_
#define _GEAR_CORE_GPUPROFILER_H_

#include <cstdint>

#include <string>

#include <vector>

namespace Gear::Core::GpuProfiler
{
	// 设置平均窗口的样本数量（帧数），默认 30，范围 1~120
	void setAverageSampleCount(const uint32_t sampleCount);

	uint32_t getAverageSampleCount();

	// 返回指定事件最近窗口内的平均 GPU 耗时（毫秒）；不存在或暂无数据时返回 0
	float getAverageGpuTimeMs(const char* const name);

	struct EventStat
	{
		std::string name;

		float averageMs = 0.f;

		float lastMs = 0.f;

		float minMs = 0.f;

		float maxMs = 0.f;

		uint32_t sampleCount = 0u;
	};

	// 输出所有已有样本的事件的统计快照（线程安全）
	void getEventStats(std::vector<EventStat>& outStats);
}

#endif // !_GEAR_CORE_GPUPROFILER_H_
