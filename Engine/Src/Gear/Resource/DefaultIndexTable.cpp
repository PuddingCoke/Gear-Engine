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

	UpdateStruct DefaultIndexTable::getUpdateStruct() const
	{
		const UpdateSubStruct updateSubStruct = cbuffer->getUpdateSubStruct();

		updateSubStruct.uploadHeap->update(0, shadowIndices, byteSize);

		const UpdateStruct updateStruct = {
			.subStruct = updateSubStruct, .dstOffset = 0, .srcOffset = 0, .numBytes = byteSize
		};

		return updateStruct;
	}

	void DefaultIndexTable::updateIndices()
	{
		//影子数据已在更新资源描述时写好，这里只负责消费更新标记
		setNeedUpdate(false);
	}
}
