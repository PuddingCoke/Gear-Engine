#include <Gear/Resource/DefaultIndexTable.h>

namespace Gear::Resource
{
	DefaultIndexTable::~DefaultIndexTable()
	{
	}

	Core::D3D12Resource::Buffer* DefaultIndexTable::getBuffer() const
	{
		return cbuffer->getBuffer();
	}

	D3D12_GPU_VIRTUAL_ADDRESS DefaultIndexTable::getGPUAddress() const
	{
		return cbuffer->getGPUAddress();
	}

	IndexTable::UpdateStruct DefaultIndexTable::getUpdateStruct() const
	{
		const DefaultCBuffer::UpdateStruct updateStruct =
			cbuffer->getUpdateStruct(shadowIndices, byteSize);

		return { updateStruct.buffer, updateStruct.uploadHeap, byteSize };
	}

	void DefaultIndexTable::updateIndices()
	{
		//影子数据已在更新资源描述时写好，这里只负责消费更新标记
		setNeedUpdate(false);
	}
}
