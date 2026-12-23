#pragma once

#ifndef _GEAR_CORE_D3D12RESOURCE_UPLOADHEAP_H_
#define _GEAR_CORE_D3D12RESOURCE_UPLOADHEAP_H_

#include "D3D12ResourceBase.h"

namespace Gear::Core::D3D12Resource
{
	CREATESAFETYPE(UploadHeap);

	class UploadHeap : public D3D12ResourceBase
	{
	public:

		UploadHeap() = delete;

		UploadHeap(const UploadHeap&) = delete;

		void operator=(const UploadHeap&) = delete;

		UploadHeap(const uint64_t sizeParam, const D3D12_HEAP_FLAGS flagsParam = D3D12_HEAP_FLAG_NONE);

		UploadHeap(UploadHeap&);

		virtual ~UploadHeap();

		uint64_t getSize() const;

		bool getMapped();

		void map();

		void unmap();

		void update(const uint64_t dstOffset, const void* const srcPtr, const uint64_t srcSize);

	private:

		const uint64_t size;

		void* dstPtr;
	};
}

#endif // !_GEAR_CORE_D3D12RESOURCE_UPLOADHEAP_H_
