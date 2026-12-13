#include <Gear/Resource/IndexTable.h>

namespace Gear::Resource
{
	IndexTable::IndexTable()
	{
	}

	IndexTable::~IndexTable()
	{
	}

	IndexTableDesc IndexTable::getIndexTableDesc()
	{
		const IndexTableDesc indexTableDesc = {
			.transitionDesc = { .cbufferTransitionDesc = { .resource = this, .buffer = getBuffer() },
			                    .resourceTransitionDescs = transitionDescs.data(),
			                    .numResourceTransitionDescs = transitionDescs.getSizePtr(),
			                    .uavDescMask = &uavDescMask },
			.gpuAddress = getGPUAddress(),
			.updater = getBufferUpdater()
		};

		return indexTableDesc;
	}

	IndexTable::operator IndexTableDesc()
	{
		return getIndexTableDesc();
	}

	const ShaderResourceDesc::TransitionDesc* IndexTable::getTransitionDescsData() const
	{
		return transitionDescs.data();
	}

	uint64_t IndexTable::getNumTransitionDescs() const
	{
		return transitionDescs.size();
	}

	uint64_t IndexTable::getUAVDescMask() const
	{
		return uavDescMask;
	}

	IBufferUpdater* IndexTable::getBufferUpdater()
	{
		return nullptr;
	}
}
