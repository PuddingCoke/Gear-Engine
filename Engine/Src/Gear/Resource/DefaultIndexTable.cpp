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

	BufferUpdateDesc DefaultIndexTable::getUpdateDesc() const
	{
		const BufferUpdateSource updateSubStruct = cbuffer->getBufferUpdateSource();

		updateSubStruct.uploadHeap->update(0, shadowIndices, byteSize);

		const BufferUpdateDesc updateDesc = {
			.source = updateSubStruct, .dstOffset = 0, .srcOffset = 0, .numBytes = byteSize
		};

		return updateDesc;
	}

	void DefaultIndexTable::updateIndices()
	{
		//影子数据已在更新资源描述时写好，这里只负责消费更新标记
		setNeedUpdate(false);
	}
}
