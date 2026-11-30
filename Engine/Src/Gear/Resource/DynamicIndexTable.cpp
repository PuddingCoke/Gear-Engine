#include <Gear/Resource/DynamicIndexTable.h>

namespace Gear::Resource
{
	DynamicIndexTable::~DynamicIndexTable()
	{
	}

	Core::D3D12Resource::Buffer* DynamicIndexTable::getBuffer() const
	{
		//动态类型的索引表没有独立的常量缓冲
		return nullptr;
	}

	D3D12_GPU_VIRTUAL_ADDRESS DynamicIndexTable::getGPUAddress() const
	{
		return cbuffer->getGPUAddress();
	}

	IndexTable::UpdateStruct DynamicIndexTable::getUpdateStruct() const
	{
		THROWLOG(LOGERROR() << "动态类型的索引表不需要更新缓冲区！");
	}

	void DynamicIndexTable::updateIndices()
	{
		//影子数据已在更新资源描述时写好，DynamicCBufferManager每帧会把已占用的子区域拷贝到GPU
	}
}
