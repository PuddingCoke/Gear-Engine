#pragma once

#ifndef _GEAR_RESOURCE_DEFAULTCBUFFER_H_
#define _GEAR_RESOURCE_DEFAULTCBUFFER_H_

#include <Gear/Core/D3D12Resource/UploadHeap.h>

#include "ImmutableCBuffer.h"

namespace Gear::Resource
{
	CREATESAFETYPE(DefaultCBuffer);

	//可以在任意位置调用更新API
	class DefaultCBuffer : public ImmutableCBuffer
	{
	public:

		DefaultCBuffer(D3D12Resource::BufferPtr bufferPtr);

		DefaultCBuffer(const DefaultCBuffer&);

		~DefaultCBuffer();

		BufferUpdateResources getBufferUpdateResources() const;

		operator BufferUpdateResources() const;

	private:

		UniquePtr<UniquePtr<D3D12Resource::UploadHeap>[]> uploadHeaps;
	};
}

#endif // !_GEAR_RESOURCE_DEFAULTCBUFFER_H_
