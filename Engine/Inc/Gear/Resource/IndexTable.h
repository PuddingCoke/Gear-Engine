#pragma once

#ifndef _GEAR_RESOURCE_INDEXTABLE_H_
#define _GEAR_RESOURCE_INDEXTABLE_H_

#include <Gear/Core/D3D12Resource/Buffer.h>

#include <Gear/Core/D3D12Resource/UploadHeap.h>

#include <Gear/Utils/StaticVector.h>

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

		bool getNeedUpdate() const;

		//动态类型的索引表没有独立的常量缓冲
		virtual Core::D3D12Resource::Buffer* getBuffer() const = 0;

		virtual D3D12_GPU_VIRTUAL_ADDRESS getGPUAddress() const = 0;

		struct UpdateStruct
		{
			Core::D3D12Resource::Buffer* const buffer;

			Core::D3D12Resource::UploadHeap* const uploadHeap;

			const uint64_t size;
		};

		//只有 needUpdate 为真且 updateIndices 被调用后才能调用，仅默认类型的索引表有效
		virtual UpdateStruct getUpdateStruct() const = 0;

		//刷新索引，并重置 needUpdate
		virtual void updateIndices() = 0;

		const ShaderResourceDesc::TransitionDesc* getTransitionDescsData() const;

		uint64_t getNumTransitionDescs() const;

		bool getInCheckedList() const;

		void pushToCheckedList();

		void popFromCheckedList();

		bool getInBindingList() const;

		void pushToBindingList();

		void popFromBindingList();

		enum class BindingState
		{
			NONE,
			PIXEL,
			NONPIXEL,
			ALL,
		};

		BindingState getBindingState() const;

		void setBindingState(const BindingState bindingStateParam);

	protected:

		IndexTable();

		void setNeedUpdate(const bool needUpdateParam);

		//记录资源描述，用于资源状态转变
		template<size_t N>
		void initializeShaderResourceDescs(const ShaderResourceDesc (&descs)[N]);

	private:

		Utils::StaticVector<ShaderResourceDesc::TransitionDesc, maxIndexNum> transitionDescs{
			TOSTRING(transitionDescs) };

		bool needUpdate;

		bool inCheckedList;

		bool inBindingList;

		BindingState bindingState;
	};

	template<size_t N>
	inline void IndexTable::initializeShaderResourceDescs(const ShaderResourceDesc (&descs)[N])
	{
		//64个索引恰好对应byteSize字节
		static_assert(N <= maxIndexNum);

		transitionDescs.clear();

		for (uint32_t i = 0; i < N; i++)
		{
			transitionDescs.push(descs[i].transitionDesc);
		}
	}
}

#endif // !_GEAR_RESOURCE_INDEXTABLE_H_
