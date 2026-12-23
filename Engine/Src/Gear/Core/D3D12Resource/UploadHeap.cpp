#include <Gear/Core/D3D12Resource/UploadHeap.h>

namespace Gear::Core::D3D12Resource
{
	UploadHeap::UploadHeap(const uint64_t sizeParam, const D3D12_HEAP_FLAGS flagsParam) :
		D3D12ResourceBase(CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD),
	                      flagsParam,
	                      CD3DX12_RESOURCE_DESC::Buffer(sizeParam),
	                      false,
	                      D3D12_RESOURCE_STATE_GENERIC_READ,
	                      nullptr),
		size(sizeParam),
		dstPtr(nullptr)
	{
	}

#pragma message("上传堆拷贝可能无意义，目前也没想到什么需要共享上传堆的用途，稍后确认是否要禁止上传堆的拷贝")
	UploadHeap::UploadHeap(UploadHeap& heap) : D3D12ResourceBase(heap), size(heap.size), dstPtr(nullptr)
	{
	}

	UploadHeap::~UploadHeap()
	{
		if (dstPtr)
		{
			unmap();
		}
	}

	uint64_t UploadHeap::getSize() const
	{
		return size;
	}

	bool UploadHeap::getMapped()
	{
		return dstPtr != nullptr;
	}

	void UploadHeap::map()
	{
		if (dstPtr == nullptr)
		{
			const CD3DX12_RANGE readRange(0, 0);

			getResource()->Map(0, &readRange, &dstPtr);
		}
	}

	void UploadHeap::unmap()
	{
		if (dstPtr != nullptr)
		{
			getResource()->Unmap(0, nullptr);

			dstPtr = nullptr;
		}
	}

	void UploadHeap::update(const uint64_t dstOffset, const void* const srcPtr, const uint64_t srcSize)
	{
		if (srcSize == 0)
		{
			return;
		}

		if (dstOffset + srcSize > size)
		{
			THROWLOG(LOGERROR() << "更新末尾(" << (dstOffset + srcSize) << ")超出了上传堆末尾(" << size
			                    << ")");
		}

		if (srcPtr == nullptr)
		{
			THROWLOG(LOGERROR() << "源指针不能为空");
		}

		if (dstPtr == nullptr)
		{
			if (dstOffset != 0)
			{
				THROWLOG(LOGERROR() << "更新未预先映射的上传堆时" << TOSTRING(dstOffset) << "必须为0，当前为"
				                    << dstOffset);
			}

			map();

			memcpy(static_cast<uint8_t*>(dstPtr) + dstOffset, srcPtr, srcSize);

			unmap();
		}
		//对于这种情况来说，外界会管理上传堆的映射状态，因此直接进行拷贝
		else
		{
			memcpy(static_cast<uint8_t*>(dstPtr) + dstOffset, srcPtr, srcSize);
		}
	}
}
