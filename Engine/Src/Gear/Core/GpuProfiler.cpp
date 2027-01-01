#include <Gear/Core/GpuProfiler.h>

#include <Gear/Core/Internal/GpuProfilerInternal.h>

#include <Gear/Core/D3D12Core/GraphicsCommandList.h>

#include <Gear/Core/D3D12Resource/ReadbackHeap.h>

#include <Gear/Core/Graphics.h>

#include <Gear/Core/GraphicsDevice.h>

#include <Gear/Utils/Memory.h>

#include <algorithm>

#include <deque>

#include <mutex>

#include <string>

#include <unordered_map>

#include <unordered_set>

#include <vector>

namespace Gear::Core::GpuProfiler
{
	namespace
	{
		constexpr uint32_t minAverageSampleCount = 1u;

		constexpr uint32_t maxAverageSampleCount = 120u;

		constexpr uint32_t defaultAverageSampleCount = 30u;

#ifdef PROFILE

		// 每帧最多可计时的GPU事件数量（每个事件占用2个时间戳查询槽位）
		constexpr uint32_t maxEventsPerFrame = 1024u;

		constexpr uint32_t timestampsPerEvent = 2u;

		constexpr uint32_t maxTimestampsPerFrame = maxEventsPerFrame * timestampsPerEvent;

		struct EventSampleStats
		{
			std::string name;

			std::deque<float> samples;

			float sum = 0.f;

			float last = 0.f;
		};

		struct ActiveEvent
		{
			uint32_t nameId = 0u;

			uint32_t frameIndex = 0u;

			uint32_t startRel = 0u;

			uint32_t endRel = 0u;

			// 配额用尽时压入的占位项，仅用于保持begin/end的嵌套层次对应
			bool skipped = false;
		};

		struct FrameRecord
		{
			uint32_t nameId = 0u;

			uint32_t startRel = 0u;

			uint32_t endRel = 0u;
		};

		struct FrameState
		{
			D3D12Resource::ReadbackHeapPtr readback;

			std::vector<FrameRecord> records;

			// 本帧已开始计时的GPU事件名字id，用于拒绝同帧同名事件
			std::unordered_set<uint32_t> usedNameIds;

			// 本帧已警告过的同名事件名字id，避免重复位置刷警告
			std::unordered_set<uint32_t> duplicateWarnedNameIds;

			// 本帧已分配的时间戳查询数量
			uint32_t cursor = 0u;

			// 上一轮录制并已resolve的查询数量，大于0表示下一轮beginFrame时可以读取结果
			uint32_t resolvedCount = 0u;

			bool quotaWarned = false;
		};

		struct GpuProfilerImpl
		{
			bool initialized = false;

			uint32_t frameBufferCount = 0u;

			uint64_t timestampFrequency = 0ull;

			uint32_t averageSampleCount = defaultAverageSampleCount;

			ComPtr<ID3D12QueryHeap> queryHeap;

			UniquePtr<FrameState[]> frames;

			std::unordered_map<std::string, uint32_t> nameIds;

			std::vector<EventSampleStats> stats;

			std::unordered_map<const void*, std::vector<ActiveEvent>> activeEvents;

			std::mutex mutex;
		};

		GpuProfilerImpl impl;

		uint32_t registerNameLocked(const char* const name)
		{
			std::string key = name ? name : "";

			const auto iter = impl.nameIds.find(key);

			if (iter != impl.nameIds.end())
			{
				return iter->second;
			}

			const uint32_t nameId = static_cast<uint32_t>(impl.stats.size());

			impl.nameIds.emplace(key, nameId);

			EventSampleStats eventStats;

			eventStats.name = key;

			impl.stats.push_back(std::move(eventStats));

			return nameId;
		}

		void pushSampleLocked(const uint32_t nameId, const float durationMs)
		{
			if (nameId >= impl.stats.size())
			{
				return;
			}

			EventSampleStats& eventStats = impl.stats[nameId];

			eventStats.samples.push_back(durationMs);

			eventStats.sum += durationMs;

			eventStats.last = durationMs;

			while (eventStats.samples.size() > impl.averageSampleCount)
			{
				eventStats.sum -= eventStats.samples.front();

				eventStats.samples.pop_front();
			}
		}

#else

		uint32_t averageSampleCount = defaultAverageSampleCount;

#endif // PROFILE
	}

#ifdef PROFILE

	void setAverageSampleCount(const uint32_t sampleCount)
	{
		std::lock_guard lock(impl.mutex);

		impl.averageSampleCount = std::clamp(sampleCount, minAverageSampleCount, maxAverageSampleCount);

		for (EventSampleStats& eventStats : impl.stats)
		{
			while (eventStats.samples.size() > impl.averageSampleCount)
			{
				eventStats.sum -= eventStats.samples.front();

				eventStats.samples.pop_front();
			}
		}
	}

	uint32_t getAverageSampleCount()
	{
		std::lock_guard lock(impl.mutex);

		return impl.averageSampleCount;
	}

	float getAverageGpuTimeMs(const char* const name)
	{
		std::lock_guard lock(impl.mutex);

		if (name == nullptr)
		{
			return 0.f;
		}

		const auto iter = impl.nameIds.find(name);

		if (iter == impl.nameIds.end())
		{
			return 0.f;
		}

		const EventSampleStats& eventStats = impl.stats[iter->second];

		if (eventStats.samples.empty())
		{
			return 0.f;
		}

		return eventStats.sum / static_cast<float>(eventStats.samples.size());
	}

	void getEventStats(std::vector<EventStat>& outStats)
	{
		std::lock_guard lock(impl.mutex);

		outStats.clear();

		for (const EventSampleStats& eventStats : impl.stats)
		{
			if (eventStats.samples.empty())
			{
				continue;
			}

			EventStat stat;

			stat.name = eventStats.name;

			stat.sampleCount = static_cast<uint32_t>(eventStats.samples.size());

			stat.averageMs = eventStats.sum / static_cast<float>(stat.sampleCount);

			stat.lastMs = eventStats.last;

			stat.minMs = eventStats.samples.front();

			stat.maxMs = eventStats.samples.front();

			for (const float sample : eventStats.samples)
			{
				stat.minMs = std::min(stat.minMs, sample);

				stat.maxMs = std::max(stat.maxMs, sample);
			}

			outStats.push_back(std::move(stat));
		}
	}

#else

	void setAverageSampleCount(const uint32_t sampleCount)
	{
		averageSampleCount = std::clamp(sampleCount, minAverageSampleCount, maxAverageSampleCount);
	}

	uint32_t getAverageSampleCount()
	{
		return averageSampleCount;
	}

	float getAverageGpuTimeMs(const char* const)
	{
		return 0.f;
	}

	void getEventStats(std::vector<EventStat>& outStats)
	{
		outStats.clear();
	}

#endif // PROFILE
}

namespace Gear::Core::GpuProfiler::Internal
{
#ifdef PROFILE

	void initialize(ID3D12CommandQueue* const commandQueue)
	{
		std::lock_guard lock(impl.mutex);

		if (impl.initialized || commandQueue == nullptr)
		{
			return;
		}

		const uint32_t frameBufferCount = Graphics::getFrameBufferCount();

		if (frameBufferCount == 0u)
		{
			return;
		}

		UINT64 frequency = 0ull;

		if (FAILED(commandQueue->GetTimestampFrequency(&frequency)) || frequency == 0ull)
		{
			LOGWARNING() << "获取GPU时间戳频率失败，GPU耗时统计已禁用";

			return;
		}

		D3D12_QUERY_HEAP_DESC queryHeapDesc = {};
		queryHeapDesc.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP;
		queryHeapDesc.Count = maxTimestampsPerFrame * frameBufferCount;
		queryHeapDesc.NodeMask = 0u;

		if (FAILED(GraphicsDevice::get()->CreateQueryHeap(&queryHeapDesc, IID_PPV_ARGS(&impl.queryHeap))))
		{
			LOGWARNING() << "创建GPU时间戳查询堆失败，GPU耗时统计已禁用";

			return;
		}

		impl.frames = makeUnique<FrameState[]>(frameBufferCount);

		for (uint32_t i = 0u; i < frameBufferCount; i++)
		{
			impl.frames[i].readback = makeUnique<D3D12Resource::ReadbackHeap>(
				static_cast<uint64_t>(maxTimestampsPerFrame) * sizeof(uint64_t));
		}

		impl.frameBufferCount = frameBufferCount;

		impl.timestampFrequency = frequency;

		impl.nameIds.clear();

		impl.stats.clear();

		impl.activeEvents.clear();

		impl.initialized = true;
	}

	void release()
	{
		std::lock_guard lock(impl.mutex);

		impl.initialized = false;

		impl.queryHeap.Reset();

		impl.frames.reset();

		impl.nameIds.clear();

		impl.stats.clear();

		impl.activeEvents.clear();

		impl.frameBufferCount = 0u;

		impl.timestampFrequency = 0ull;
	}

	void beginFrame()
	{
		std::lock_guard lock(impl.mutex);

		if (!impl.initialized)
		{
			return;
		}

		const uint32_t frameIndex = Graphics::getFrameBufferIndex();

		if (frameIndex >= impl.frameBufferCount)
		{
			return;
		}

		FrameState& frame = impl.frames[frameIndex];

		if (frame.resolvedCount > 0u)
		{
			const void* const mapped = frame.readback->map();

			if (mapped != nullptr)
			{
				const uint64_t* const timestamps = static_cast<const uint64_t*>(mapped);

				for (const FrameRecord& record : frame.records)
				{
					if (record.startRel >= frame.resolvedCount || record.endRel >= frame.resolvedCount)
					{
						continue;
					}

					const uint64_t startTimestamp = timestamps[record.startRel];

					const uint64_t endTimestamp = timestamps[record.endRel];

					if (endTimestamp > startTimestamp)
					{
						const float durationMs =
							static_cast<float>(static_cast<double>(endTimestamp - startTimestamp) * 1000.0 /
							                   static_cast<double>(impl.timestampFrequency));

						pushSampleLocked(record.nameId, durationMs);
					}
				}

				frame.readback->unmap();
			}
		}

		frame.records.clear();

		frame.usedNameIds.clear();

		frame.duplicateWarnedNameIds.clear();

		frame.cursor = 0u;

		frame.resolvedCount = 0u;

		frame.quotaWarned = false;
	}

	void resolveFrame(const D3D12Core::GraphicsCommandList* const commandList)
	{
		std::lock_guard lock(impl.mutex);

		if (!impl.initialized || commandList == nullptr)
		{
			return;
		}

		const uint32_t frameIndex = Graphics::getFrameBufferIndex();

		if (frameIndex >= impl.frameBufferCount)
		{
			return;
		}

		FrameState& frame = impl.frames[frameIndex];

		if (frame.cursor == 0u)
		{
			return;
		}

		commandList->resolveQueryData(impl.queryHeap.Get(),
		                              D3D12_QUERY_TYPE_TIMESTAMP,
		                              frameIndex * maxTimestampsPerFrame,
		                              frame.cursor,
		                              frame.readback->getResource(),
		                              0ull);

		frame.resolvedCount = frame.cursor;
	}

	void beginEvent(const D3D12Core::GraphicsCommandList* const commandList, const char* const name)
	{
		std::lock_guard lock(impl.mutex);

		if (!impl.initialized || commandList == nullptr)
		{
			return;
		}

		const uint32_t frameIndex = Graphics::getFrameBufferIndex();

		if (frameIndex >= impl.frameBufferCount)
		{
			return;
		}

		FrameState& frame = impl.frames[frameIndex];

		if (frame.cursor + timestampsPerEvent > maxTimestampsPerFrame)
		{
			if (!frame.quotaWarned)
			{
				frame.quotaWarned = true;

				LOGWARNING() << "本帧GPU事件数量超过上限" << maxEventsPerFrame
							 << "，超出部分事件的GPU耗时已跳过";
			}

			//仍然压入占位项，保证后续endEvent与beginEvent的嵌套层次一一对应
			ActiveEvent skippedEvent;

			skippedEvent.frameIndex = frameIndex;

			skippedEvent.skipped = true;

			impl.activeEvents[commandList].push_back(skippedEvent);

			return;
		}

		const uint32_t nameId = registerNameLocked(name);

		if (frame.usedNameIds.find(nameId) != frame.usedNameIds.end())
		{
			if (frame.duplicateWarnedNameIds.insert(nameId).second)
			{
				LOGWARNING() << "同一帧内出现同名GPU事件" << (name ? name : "")
							 << "，重复事件的GPU耗时已跳过";
			}

			//仍然压入占位项，保证后续endEvent与beginEvent的嵌套层次一一对应
			ActiveEvent skippedEvent;

			skippedEvent.frameIndex = frameIndex;

			skippedEvent.skipped = true;

			impl.activeEvents[commandList].push_back(skippedEvent);

			return;
		}

		frame.usedNameIds.insert(nameId);

		const uint32_t startRel = frame.cursor;

		const uint32_t endRel = frame.cursor + 1u;

		frame.cursor += timestampsPerEvent;

		commandList->writeTimestamp(impl.queryHeap.Get(), frameIndex * maxTimestampsPerFrame + startRel);

		impl.activeEvents[commandList].push_back(ActiveEvent{ nameId, frameIndex, startRel, endRel, false });
	}

	void endEvent(const D3D12Core::GraphicsCommandList* const commandList)
	{
		std::lock_guard lock(impl.mutex);

		if (!impl.initialized || commandList == nullptr)
		{
			return;
		}

		const auto iter = impl.activeEvents.find(commandList);

		if (iter == impl.activeEvents.end() || iter->second.empty())
		{
			return;
		}

		const ActiveEvent active = iter->second.back();

		iter->second.pop_back();

		if (active.skipped)
		{
			return;
		}

		if (active.frameIndex >= impl.frameBufferCount)
		{
			return;
		}

		FrameState& frame = impl.frames[active.frameIndex];

		commandList->writeTimestamp(impl.queryHeap.Get(),
		                            active.frameIndex * maxTimestampsPerFrame + active.endRel);

		frame.records.push_back(FrameRecord{ active.nameId, active.startRel, active.endRel });
	}

	void resetEvents(const D3D12Core::GraphicsCommandList* const commandList)
	{
		std::lock_guard lock(impl.mutex);

		const auto iter = impl.activeEvents.find(commandList);

		if (iter == impl.activeEvents.end())
		{
			return;
		}

		if (!iter->second.empty())
		{
			LOGWARNING() << "命令列表关闭时仍存在未配对的GPU事件，已丢弃其GPU耗时统计";
		}

		impl.activeEvents.erase(iter);
	}

#else

	void initialize(ID3D12CommandQueue* const)
	{
	}

	void release()
	{
	}

	void beginFrame()
	{
	}

	void resolveFrame(const D3D12Core::GraphicsCommandList* const)
	{
	}

	void beginEvent(const D3D12Core::GraphicsCommandList* const, const char* const)
	{
	}

	void endEvent(const D3D12Core::GraphicsCommandList* const)
	{
	}

	void resetEvents(const D3D12Core::GraphicsCommandList* const)
	{
	}

#endif // PROFILE
}
