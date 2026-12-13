#pragma once

#ifndef _GEAR_RESOURCE_INDEXTABLE_H_
#define _GEAR_RESOURCE_INDEXTABLE_H_

#include <Gear/Core/D3D12Resource/Buffer.h>

#include <Gear/Core/D3D12Resource/UploadHeap.h>

#include <Gear/Utils/StaticVector.h>

#include <Gear/Utils/Log.h>

#include "ResourceBase.h"

namespace Gear::Resource
{
	/// 索引表只能通过根描述符绑定给着色器，无法通过描述符索引访问
	/// 用户只负责更新shaderResourceDescs，资源状态转变与常量更新由引擎在背后完成
	class IndexTable : public ResourceBase
	{
	public:

		//索引表最多能存储的索引数量，恰好填满一个最小的动态常量缓冲子区域
		//网上调研一圈后发现 64 个够用了，光线追踪需要的是SRV Buffer
		static constexpr uint32_t maxIndexNum = 64u;

		//索引表的字节数
		static constexpr uint32_t byteSize = maxIndexNum * 4u;

		IndexTable(const IndexTable&) = delete;

		void operator=(const IndexTable&) = delete;

		virtual ~IndexTable();

		//动态类型的索引表没有独立的常量缓冲
		virtual Core::D3D12Resource::Buffer* getBuffer() const = 0;

		virtual D3D12_GPU_VIRTUAL_ADDRESS getGPUAddress() const = 0;

		IndexTableDesc getIndexTableDesc();

		operator IndexTableDesc();

		const ShaderResourceDesc::TransitionDesc* getTransitionDescsData() const;

		uint64_t getNumTransitionDescs() const;

		//哪些下标的资源是 UAV，用于 draw / dispatch 前插入 UAV 屏障
		uint64_t getUAVDescMask() const;

	protected:

		IndexTable();

		virtual IBufferUpdater* getBufferUpdater();

		//校验索引表中是否有重复索引的子资源
		template<size_t N>
		void checkDuplicateIndices(const ShaderResourceDesc (&descs)[N]) const;

		//记录资源描述，用于资源状态转变
		template<size_t N>
		void initializeShaderResourceDescs(const ShaderResourceDesc (&descs)[N]);

		Utils::StaticVector<ShaderResourceDesc::TransitionDesc, maxIndexNum> transitionDescs{ TOSTRING(
			transitionDescs) };

		//从低位到高位分别对应 transitionDescs 的下标，为 1 表示该项是 UAV
		uint64_t uavDescMask = 0ull;
	};

	template<size_t N>
	inline void IndexTable::checkDuplicateIndices(const ShaderResourceDesc (&descs)[N]) const
	{
		//每个着色器可见的描述符都有唯一的索引，索引相同必然指向同一个子资源
		for (uint32_t i = 0; i < static_cast<uint32_t>(N); i++)
		{
			for (uint32_t j = i + 1; j < static_cast<uint32_t>(N); j++)
			{
				if (descs[i].resourceIndex == descs[j].resourceIndex)
				{
					THROWLOG(LOGERROR() << "索引表中第" << i << "项与第" << j << "项使用了相同的描述符索引"
					                    << descs[i].resourceIndex << "，索引表内不允许重复索引同一个资源！");
				}
			}
		}
	}

	template<size_t N>
	inline void IndexTable::initializeShaderResourceDescs(const ShaderResourceDesc (&descs)[N])
	{
		//64个索引恰好对应byteSize字节
		static_assert(N <= maxIndexNum);

#ifdef _DEBUG
		checkDuplicateIndices(descs);
#endif

		transitionDescs.clear();

		uavDescMask = 0ull;

		for (uint32_t i = 0; i < static_cast<uint32_t>(N); i++)
		{
			transitionDescs.push(descs[i].transitionDesc);

			if (descs[i].transitionDesc.state == ShaderResourceDesc::TransitionDesc::UAV)
			{
				uavDescMask |= 1ull << i;
			}
		}
	}
}

#endif // !_GEAR_RESOURCE_INDEXTABLE_H_
