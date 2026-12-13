#pragma once

#ifndef _GEAR_RESOURCE_DEFAULTINDEXTABLE_H_
#define _GEAR_RESOURCE_DEFAULTINDEXTABLE_H_

#include "IndexTable.h"

#include "DefaultCBuffer.h"

namespace Gear::Resource
{
	CREATESAFETYPE(DefaultIndexTable);

	//由用户指定是否需要更新，影子数据保存着索引表的权威内容
	class DefaultIndexTable : public IndexTable, public IBufferUpdater
	{
	public:

		template<size_t N>
		DefaultIndexTable(DefaultCBufferPtr cbufferPtr, const ShaderResourceDesc (&descs)[N]);

		DefaultIndexTable(const DefaultIndexTable&) = delete;

		void operator=(const DefaultIndexTable&) = delete;

		~DefaultIndexTable();

		bool getNeedUpdate() const override;

		bool getInCheckedList() const override;

		void setInCheckedList(const bool value) override;

		BufferUpdateDesc consumeUpdate() override;

		//更新资源描述，是否需要刷新缓冲区由 needUpdate 决定
		template<size_t N>
		void updateShaderResourceDescs(const ShaderResourceDesc (&descs)[N]);

		Core::D3D12Resource::Buffer* getBuffer() const override;

		D3D12_GPU_VIRTUAL_ADDRESS getGPUAddress() const override;

	protected:

		IBufferUpdater* getBufferUpdater() override;

	private:

		DefaultCBufferPtr cbuffer;

		bool needUpdate = false;

		//是否已经被加入 GraphicsContext 的待更新列表
		bool inCheckedList = false;

		//索引表的影子数据，同时也是判断索引是否真的变了的依据
		uint32_t shadowIndices[maxIndexNum];
	};

	template<size_t N>
	inline DefaultIndexTable::DefaultIndexTable(DefaultCBufferPtr cbufferPtr,
	                                            const ShaderResourceDesc (&descs)[N]) :
		cbuffer(std::move(cbufferPtr))
	{
		if (!cbuffer)
		{
			THROWLOG(LOGERROR() << "默认类型的索引表必须持有一个常量缓冲！");
		}

		if (cbuffer->getBuffer()->getSize() != byteSize)
		{
			THROWLOG(LOGERROR() << "索引表的常量缓冲大小必须为" << byteSize << "字节！");
		}

		for (uint32_t i = 0; i < maxIndexNum; i++)
		{
			shadowIndices[i] = UINT32_MAX;
		}

		initializeShaderResourceDescs(descs);

		//影子数据保存着索引表的权威内容
		for (uint32_t i = 0; i < N; i++)
		{
			shadowIndices[i] = descs[i].resourceIndex;
		}

		//缓冲区的内容此时是未定义的，因此第一次使用前必须上传一次
		needUpdate = true;
	}

	template<size_t N>
	inline void DefaultIndexTable::updateShaderResourceDescs(const ShaderResourceDesc (&descs)[N])
	{
		initializeShaderResourceDescs(descs);

		for (uint32_t i = 0; i < N; i++)
		{
			if (shadowIndices[i] != descs[i].resourceIndex)
			{
				shadowIndices[i] = descs[i].resourceIndex;

				needUpdate = true;
			}
		}
	}
}

#endif // !_GEAR_RESOURCE_DEFAULTINDEXTABLE_H_
