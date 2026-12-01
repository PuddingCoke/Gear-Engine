#include <Gear/Resource/DefaultCBuffer.h>

#include <Gear/Core/Graphics.h>

namespace Gear::Resource
{
	DefaultCBuffer::DefaultCBuffer(D3D12Resource::BufferPtr bufferPtr) :
		ImmutableCBuffer(std::move(bufferPtr)),
		uploadHeaps(makeUnique<UniquePtr<D3D12Resource::UploadHeap>[]>(Graphics::getFrameBufferCount()))
	{
		for (uint32_t i = 0; i < Graphics::getFrameBufferCount(); i++)
		{
			uploadHeaps[i] = makeUnique<D3D12Resource::UploadHeap>(buffer->getSize());

			uploadHeaps[i]->map();
		}
	}

#pragma message("TODO: DefaultCBuffer 的拷贝构造尚未完成（uploadHeaps 为 nullptr）")
	DefaultCBuffer::DefaultCBuffer(const DefaultCBuffer& scb) :
		ImmutableCBuffer(scb), uploadHeaps(nullptr)
	{
	}

	DefaultCBuffer::~DefaultCBuffer()
	{
		if (uploadHeaps)
		{
			for (uint32_t i = 0; i < Graphics::getFrameBufferCount(); i++)
			{
				if (uploadHeaps[i])
				{
					uploadHeaps[i]->unmap();
				}
			}
		}
	}

	BufferUpdateSource DefaultCBuffer::getBufferUpdateSource() const
	{
		if (!uploadHeaps)
		{
			THROWLOG(LOGERROR() << "上传堆未初始化");
		}

		if (!uploadHeaps[Graphics::getFrameBufferIndex()])
		{
			THROWLOG(LOGERROR() << "上传堆未初始化");
		}

		const BufferUpdateSource updateStruct = { .buffer = buffer.get(),
			                                   .uploadHeap =
			                                       uploadHeaps[Graphics::getFrameBufferIndex()].get() };

		return updateStruct;
	}

	DefaultCBuffer::operator BufferUpdateSource() const
	{
		return getBufferUpdateSource();
	}
}
