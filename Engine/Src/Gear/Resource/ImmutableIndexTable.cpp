#include <Gear/Resource/ImmutableIndexTable.h>

namespace Gear::Resource
{
	ImmutableIndexTable::~ImmutableIndexTable()
	{
	}

	Core::D3D12Resource::Buffer* ImmutableIndexTable::getBuffer() const
	{
		return cbuffer->getBuffer();
	}

	D3D12_GPU_VIRTUAL_ADDRESS ImmutableIndexTable::getGPUAddress() const
	{
		return cbuffer->getGPUAddress();
	}
}
