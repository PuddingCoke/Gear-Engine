#include <Gear/Resource/DefaultIndexTable.h>

namespace Gear::Resource
{
	DefaultIndexTable::~DefaultIndexTable()
	{
	}

	bool DefaultIndexTable::getNeedUpdate() const
	{
		return needUpdate;
	}

	bool DefaultIndexTable::getInCheckedList() const
	{
		return inCheckedList;
	}

	void DefaultIndexTable::setInCheckedList(const bool value)
	{
		inCheckedList = value;
	}

	Core::D3D12Resource::Buffer* DefaultIndexTable::getBuffer() const
	{
		return cbuffer->getBuffer();
	}

	D3D12_GPU_VIRTUAL_ADDRESS DefaultIndexTable::getGPUAddress() const
	{
		return cbuffer->getGPUAddress();
	}

	IndexTableDesc DefaultIndexTable::getIndexTableDesc()
	{
		const IndexTableDesc indexTableDesc = {
			.transitionDesc = { .cbufferTransitionDesc = { .buffer = getBuffer() },
			                    .resourceTransitionDescs = transitionDescs.data(),
			                    .numResourceTransitionDescs = transitionDescs.getSizePtr(),
			                    .uavDescMask = &uavDescMask },
			.gpuAddress = getGPUAddress(),
			.updater = this };

		return indexTableDesc;
	}

	BufferUpdateDesc DefaultIndexTable::consumeUpdate()
	{
		needUpdate = false;

		const BufferUpdateResources updateResources = cbuffer->getBufferUpdateResources();

		const uint64_t updateSize = getNumTransitionDescs() * sizeof(uint32_t);

		updateResources.uploadHeap->update(0, shadowIndices, updateSize);

		const BufferUpdateDesc updateDesc = {
			.resources = updateResources, .dstOffset = 0, .srcOffset = 0, .numBytes = updateSize
		};

		return updateDesc;
	}
}
