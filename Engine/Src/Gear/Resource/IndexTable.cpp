#include <Gear/Resource/IndexTable.h>

namespace Gear::Resource
{
	IndexTable::IndexTable() :
		bindingState{ .binding = IndexTableBindingState::Binding::NONE,
		              .inBindingList = false,
		              .inCheckedList = false }
	{
	}

	IndexTable::~IndexTable()
	{
	}

	IndexTableDesc IndexTable::getIndexTableDesc()
	{
		const IndexTableDesc indexTableDesc = { .constantBufferDesc = { .transitionDesc = { .buffer =
			                                                                                    getBuffer() },
			                                                            .gpuAddress = getGPUAddress() },
			                                    .transitionDescs = transitionDescs.data(),
			                                    .numTransitionDescs = transitionDescs.getSizePtr(),
			                                    .bindingState = &bindingState,
			                                    .updater = nullptr };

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
}
