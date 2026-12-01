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
}
