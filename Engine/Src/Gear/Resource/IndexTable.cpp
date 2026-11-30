#include <Gear/Resource/IndexTable.h>

namespace Gear::Resource
{
	IndexTable::IndexTable() :
		needUpdate(false),
		inCheckedList(false),
		inBindingList(false),
		bindingState(BindingState::NONE)
	{
	}

	IndexTable::~IndexTable()
	{
	}

	bool IndexTable::getNeedUpdate() const
	{
		return needUpdate;
	}

	void IndexTable::setNeedUpdate(const bool needUpdateParam)
	{
		needUpdate = needUpdateParam;
	}

	const ShaderResourceDesc::TransitionDesc* IndexTable::getTransitionDescsData() const
	{
		return transitionDescs.data();
	}

	uint64_t IndexTable::getNumTransitionDescs() const
	{
		return transitionDescs.size();
	}

	bool IndexTable::getInCheckedList() const
	{
		return inCheckedList;
	}

	void IndexTable::pushToCheckedList()
	{
		inCheckedList = true;
	}

	void IndexTable::popFromCheckedList()
	{
		inCheckedList = false;
	}

	bool IndexTable::getInBindingList() const
	{
		return inBindingList;
	}

	void IndexTable::pushToBindingList()
	{
		inBindingList = true;
	}

	void IndexTable::popFromBindingList()
	{
		inBindingList = false;
	}

	IndexTable::BindingState IndexTable::getBindingState() const
	{
		return bindingState;
	}

	void IndexTable::setBindingState(const BindingState bindingStateParam)
	{
		bindingState = bindingStateParam;
	}
}
