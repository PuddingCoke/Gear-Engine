#include <Gear/Core/ResourceManager.h>

#include <Gear/Core/D3D12Core/Sample.h>

#include <Gear/Core/Graphics.h>

#include <Gear/Effect/HDRClampEffect.h>

#include <Gear/Effect/LatLongMapToCubeMapEffect.h>

#include <Gear/Utils/Math.h>

#include <Gear/Utils/Random.h>

#include <Gear/Utils/File.h>

#include <DDSTextureLoader/DDSTextureLoader12.h>

#include <WICTextureLoader/WICTextureLoader12.h>

#include <DirectXTex/DirectXTexEXR.h>

#include <DirectXTex/DirectXTex.h>

namespace Gear::Core
{
	namespace
	{
		//D3D12 常量缓冲视图要求字节大小是 256 的倍数，且不能超过 65536 字节
		constexpr uint64_t cBufferAlignment = 256ull;

		constexpr uint64_t cMaxCBufferSize = 65536ull;

		uint32_t sampleLevelToSampleCount(const uint32_t sampleLevel)
		{
			const uint32_t sampleCount = D3D12Core::SAMPLE::getSampleCount(sampleLevel);

			if (sampleCount <= 1u)
			{
				THROWLOG(LOGERROR() << "对于多重采样纹理来说，采样等级必须大于1。非法的多重采样级别：" << sampleLevel);
			}

			return sampleCount;
		}

		uint64_t checkAndGetAlignedCBufferSize(const uint32_t size)
		{
			if (size == 0u)
			{
				THROWLOG(LOGERROR() << "常量缓冲的字节大小不能为 0");
			}

			const uint64_t alignedSize = Utils::Math::align(static_cast<uint64_t>(size), cBufferAlignment);

			if (alignedSize > cMaxCBufferSize)
			{
				THROWLOG(LOGERROR() << "常量缓冲对齐后的字节大小不能超过" << cMaxCBufferSize << "字节，当前为"
				                    << alignedSize << "字节");
			}

			return alignedSize;
		}

		//UpdateSubresources前半段：算footprint并把数据立刻写进上传堆
		std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> writeUploadHeap(
			ID3D12Resource* const destinationResource,
			ID3D12Resource* const intermediateResource,
			const uint64_t intermediateOffset,
			const uint32_t firstSubresource,
			const uint32_t numSubresources,
			const D3D12_SUBRESOURCE_DATA* const srcData)
		{
			const D3D12_RESOURCE_DESC desc = destinationResource->GetDesc();

			std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> layouts(numSubresources);
			std::vector<UINT> numRows(numSubresources);
			std::vector<UINT64> rowSizesInBytes(numSubresources);

			UINT64 requiredSize = 0;
			GraphicsDevice::get()->GetCopyableFootprints(&desc,
			                                             firstSubresource,
			                                             numSubresources,
			                                             intermediateOffset,
			                                             layouts.data(),
			                                             numRows.data(),
			                                             rowSizesInBytes.data(),
			                                             &requiredSize);

			BYTE* data = nullptr;

			CHECKERROR(intermediateResource->Map(0, nullptr, reinterpret_cast<void**>(&data)));

			for (uint32_t i = 0; i < numSubresources; i++)
			{
				const D3D12_MEMCPY_DEST destData = { data + layouts[i].Offset,
					                                 layouts[i].Footprint.RowPitch,
					                                 static_cast<SIZE_T>(layouts[i].Footprint.RowPitch) *
					                                     static_cast<SIZE_T>(numRows[i]) };

				MemcpySubresource(&destData,
				                  &srcData[i],
				                  static_cast<SIZE_T>(rowSizesInBytes[i]),
				                  numRows[i],
				                  layouts[i].Footprint.Depth);
			}

			intermediateResource->Unmap(0, nullptr);

			return layouts;
		}
	}

	ResourceManager::ResourceManager() :
		context(makeUnique<GraphicsContext>()),
		d3d12Resources(makeUnique<std::vector<UniquePtr<D3D12Resource::D3D12ResourceBase>>[]>(
			Graphics::getFrameBufferCount())),
		resources(
			makeUnique<std::vector<UniquePtr<Resource::ResourceBase>>[]>(Graphics::getFrameBufferCount()))
	{
	}

	ResourceManager::~ResourceManager()
	{
	}

	void ResourceManager::deferredRelease(UniquePtr<D3D12Resource::D3D12ResourceBase> d3d12Resource)
	{
		d3d12Resources[Graphics::getFrameBufferIndex()].emplace_back(std::move(d3d12Resource));
	}

	void ResourceManager::deferredRelease(UniquePtr<Resource::ResourceBase> resource)
	{
		resources[Graphics::getFrameBufferIndex()].emplace_back(std::move(resource));
	}

	void ResourceManager::cleanTransientResources()
	{
		d3d12Resources[Graphics::getFrameBufferIndex()].clear();

		resources[Graphics::getFrameBufferIndex()].clear();
	}

	GraphicsContext* ResourceManager::getGraphicsContext() const
	{
		return context.get();
	}

	D3D12Core::CommandList* ResourceManager::getCommandList() const
	{
		return context->getCommandList();
	}

	D3D12Resource::BufferPtr ResourceManager::createBuffer(const void* const data,
	                                                       const uint64_t dataSize,
	                                                       const uint64_t bufferSize,
	                                                       const D3D12_RESOURCE_FLAGS resFlags)
	{
		if (data == nullptr)
		{
			THROWLOG(LOGERROR() << "初始化数据指针不能为 nullptr");
		}

		if (dataSize == 0ull)
		{
			THROWLOG(LOGERROR() << "初始化数据的大小不能为 0");
		}

		if (dataSize > bufferSize)
		{
			THROWLOG(LOGERROR() << "初始化数据的大小不能大于 Buffer 的大小");
		}

		D3D12Resource::BufferPtr buffer = makeUnique<D3D12Resource::Buffer>(bufferSize, true, resFlags);

		UniquePtr<D3D12Resource::UploadHeap> uploadHeap = makeUnique<D3D12Resource::UploadHeap>(dataSize);

		uploadHeap->update(0ull, data, dataSize);

		const Resource::BufferUpdateDesc updateDesc = { .resources = { .buffer = buffer.get(),
			                                                           .uploadHeap = uploadHeap.get() },
			                                            .dstOffset = 0ull,
			                                            .srcOffset = 0ull,
			                                            .numBytes = dataSize };

		context->updateResource(updateDesc);

		deferredRelease(std::move(uploadHeap));

		return buffer;
	}

	D3D12Resource::TexturePtr ResourceManager::createTexture(const Utils::File::Path& filePath,
	                                                         const D3D12_RESOURCE_FLAGS resFlags,
	                                                         bool* const isTextureCube)
	{
		if (!filePath.exist())
		{
			THROWLOG(LOGERROR() << filePath << "指定路径下未找到文件");
		}

		D3D12Resource::TexturePtr texture;

		const std::wstring fileExtension = filePath.extension();

		if (isTextureCube)
		{
			*isTextureCube = false;
		}

		//这里要小心点，因为D3D12资源是由第三方库创建的，所以要注意资源的初始状态
		//我查看了下源码发现资源一开始其实是处于D3D12_RESOURCE_STATE_COMMON状态
		//但是这里有一个叫Implicit State Transitions即隐式状态转变的东西要注意
		//因为我很久以前在调试引擎的时候发现了一个奇怪的报错现象，搜索相关资料后找到了下面这个网站
		//https://learn.microsoft.com/en-us/windows/win32/direct3d12/using-resource-barriers-to-synchronize-resource-states-in-direct3d-12#implicit-state-transitions
		//资源一开始虽然是处于COMMOM状态，但是UpdateSubresources中存在CopyBufferRegion
		//这个操作执行完后，资源的状态实际上会从D3D12_RESOURCE_STATE_COMMON被提升到D3D12_RESOURCE_STATE_COPY_DEST
		//这就是为什么引擎内部追踪的初始状态会被设置为D3D12_RESOURCE_STATE_COPY_DEST
		if (fileExtension == L"bmp" || fileExtension == L"jpg" || fileExtension == L"jpeg" ||
		    fileExtension == L"png" || fileExtension == L"tiff")
		{
			std::unique_ptr<uint8_t[]> decodedData;

			D3D12_SUBRESOURCE_DATA subresource;

			ComPtr<ID3D12Resource> tex;

			CHECKERROR(DirectX::LoadWICTextureFromFileEx(GraphicsDevice::get(),
			                                             filePath.cstr(),
			                                             0,
			                                             resFlags,
			                                             DirectX::WIC_LOADER_DEFAULT,
			                                             &tex,
			                                             decodedData,
			                                             subresource));

			texture = makeUnique<D3D12Resource::Texture>(tex, true, D3D12_RESOURCE_STATE_COPY_DEST);

			const uint64_t uploadHeapSize = GetRequiredIntermediateSize(texture->getResource(), 0, 1);

			UniquePtr<D3D12Resource::UploadHeap> uploadHeap =
				makeUnique<D3D12Resource::UploadHeap>(uploadHeapSize);

			const std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> layouts =
				writeUploadHeap(texture->getResource(), uploadHeap->getResource(), 0, 0, 1, &subresource);

			const Resource::TextureUpdateDesc updateDesc = { .resources = { .texture = texture.get(),
				                                                            .uploadHeap = uploadHeap.get() },
				                                             .firstSubresource = 0,
				                                             .layouts = layouts };

			context->updateResource(updateDesc);

			deferredRelease(std::move(uploadHeap));
		}
		else if (fileExtension == L"dds")
		{
			std::unique_ptr<uint8_t[]> decodedData;

			std::vector<D3D12_SUBRESOURCE_DATA> subresources;

			ComPtr<ID3D12Resource> tex;

			CHECKERROR(DirectX::LoadDDSTextureFromFileEx(GraphicsDevice::get(),
			                                             filePath.cstr(),
			                                             0,
			                                             resFlags,
			                                             DirectX::DDS_LOADER_DEFAULT,
			                                             &tex,
			                                             decodedData,
			                                             subresources,
			                                             nullptr,
			                                             isTextureCube));

			texture = makeUnique<D3D12Resource::Texture>(tex, true, D3D12_RESOURCE_STATE_COPY_DEST);

			const uint64_t uploadHeapSize = GetRequiredIntermediateSize(
				texture->getResource(), 0, static_cast<uint32_t>(subresources.size()));

			UniquePtr<D3D12Resource::UploadHeap> uploadHeap =
				makeUnique<D3D12Resource::UploadHeap>(uploadHeapSize);

			const uint32_t numSubresources = static_cast<uint32_t>(subresources.size());

			const std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> layouts =
				writeUploadHeap(texture->getResource(),
			                    uploadHeap->getResource(),
			                    0,
			                    0,
			                    numSubresources,
			                    subresources.data());

			const Resource::TextureUpdateDesc updateDesc = { .resources = { .texture = texture.get(),
				                                                            .uploadHeap = uploadHeap.get() },
				                                             .firstSubresource = 0,
				                                             .layouts = layouts };

			context->updateResource(updateDesc);

			deferredRelease(std::move(uploadHeap));
		}
		else if (fileExtension == L"hdr" || fileExtension == L"tga" || fileExtension == L"exr")
		{
			DirectX::TexMetadata metadata;

			DirectX::ScratchImage scratchImage;

			if (fileExtension == L"hdr")
			{
				CHECKERROR(DirectX::LoadFromHDRFile(filePath.cstr(), &metadata, scratchImage));
			}
			else if (fileExtension == L"tga")
			{
				CHECKERROR(DirectX::LoadFromTGAFile(filePath.cstr(), &metadata, scratchImage));
			}
			else
			{
				CHECKERROR(DirectX::LoadFromEXRFile(filePath.cstr(), &metadata, scratchImage));
			}

			const DirectX::Image* image = scratchImage.GetImage(0, 0, 0);

			D3D12_SUBRESOURCE_DATA subresource;
			subresource.pData = image->pixels;
			subresource.RowPitch = image->rowPitch;
			subresource.SlicePitch = image->slicePitch;

			ComPtr<ID3D12Resource> tex;

			CHECKERROR(DirectX::CreateTextureEx(
				GraphicsDevice::get(), metadata, resFlags, DirectX::CREATETEX_DEFAULT, &tex));

			texture = makeUnique<D3D12Resource::Texture>(tex, true, D3D12_RESOURCE_STATE_COPY_DEST);

			const uint64_t uploadHeapSize = GetRequiredIntermediateSize(texture->getResource(), 0, 1);

			UniquePtr<D3D12Resource::UploadHeap> uploadHeap =
				makeUnique<D3D12Resource::UploadHeap>(uploadHeapSize);

			const std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> layouts =
				writeUploadHeap(texture->getResource(), uploadHeap->getResource(), 0, 0, 1, &subresource);

			const Resource::TextureUpdateDesc updateDesc = { .resources = { .texture = texture.get(),
				                                                            .uploadHeap = uploadHeap.get() },
				                                             .firstSubresource = 0,
				                                             .layouts = layouts };

			context->updateResource(updateDesc);

			deferredRelease(std::move(uploadHeap));
		}
		else
		{
			THROWLOG(LOGERROR() << fileExtension << "是不被支持的文件扩展名！");
		}

		LOGSUCCESS() << "读取" << filePath;

		return texture;
	}

	D3D12Resource::TexturePtr ResourceManager::createTexture(const uint32_t width,
	                                                         const uint32_t height,
	                                                         const RandomDataType type,
	                                                         const D3D12_RESOURCE_FLAGS resFlags)
	{
		D3D12Resource::TexturePtr texture;

		if (type == RandomDataType::NOISE)
		{
			struct Col
			{
				uint8_t r, g, b, a;
			};

			std::vector<Col> colors(width * height);

			for (uint32_t i = 0; i < width * height; i++)
			{
				colors[i] = { static_cast<uint8_t>(Utils::Random::genUint() % 256u),
					          static_cast<uint8_t>(Utils::Random::genUint() % 256u),
					          static_cast<uint8_t>(Utils::Random::genUint() % 256u),
					          static_cast<uint8_t>(Utils::Random::genUint() % 256u) };
			}

			texture = makeUnique<D3D12Resource::Texture>(width, height, FMT::RGBA8UN, 1, 1, true, resFlags);

			const uint64_t uploadHeapSize = GetRequiredIntermediateSize(texture->getResource(), 0, 1);

			UniquePtr<D3D12Resource::UploadHeap> uploadHeap =
				makeUnique<D3D12Resource::UploadHeap>(uploadHeapSize);

			D3D12_SUBRESOURCE_DATA subresourceData = {};
			subresourceData.pData = colors.data();
			subresourceData.RowPitch = width * 4u;
			subresourceData.SlicePitch = subresourceData.RowPitch * height;

			const std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> layouts =
				writeUploadHeap(texture->getResource(), uploadHeap->getResource(), 0, 0, 1, &subresourceData);

			const Resource::TextureUpdateDesc updateDesc = { .resources = { .texture = texture.get(),
				                                                            .uploadHeap = uploadHeap.get() },
				                                             .firstSubresource = 0,
				                                             .layouts = layouts };

			context->updateResource(updateDesc);

			deferredRelease(std::move(uploadHeap));
		}
		else
		{
			struct HaflColor
			{
				DirectX::PackedVector::HALF r, g, b, a;
			};

			std::vector<HaflColor> colors(width * height);

			for (uint32_t i = 0; i < width * height; i++)
			{
				colors[i] = { DirectX::PackedVector::XMConvertFloatToHalf(Utils::Random::genGauss()),
					          DirectX::PackedVector::XMConvertFloatToHalf(Utils::Random::genGauss()),
					          DirectX::PackedVector::XMConvertFloatToHalf(Utils::Random::genGauss()),
					          DirectX::PackedVector::XMConvertFloatToHalf(Utils::Random::genGauss()) };
			}

			texture = makeUnique<D3D12Resource::Texture>(width, height, FMT::RGBA16F, 1, 1, true, resFlags);

			const uint64_t uploadHeapSize = GetRequiredIntermediateSize(texture->getResource(), 0, 1);

			UniquePtr<D3D12Resource::UploadHeap> uploadHeap =
				makeUnique<D3D12Resource::UploadHeap>(uploadHeapSize);

			D3D12_SUBRESOURCE_DATA subresourceData = {};
			subresourceData.pData = colors.data();
			subresourceData.RowPitch = width * 8u;
			subresourceData.SlicePitch = subresourceData.RowPitch * height;

			const std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> layouts =
				writeUploadHeap(texture->getResource(), uploadHeap->getResource(), 0, 0, 1, &subresourceData);

			const Resource::TextureUpdateDesc updateDesc = { .resources = { .texture = texture.get(),
				                                                            .uploadHeap = uploadHeap.get() },
				                                             .firstSubresource = 0,
				                                             .layouts = layouts };

			context->updateResource(updateDesc);

			deferredRelease(std::move(uploadHeap));
		}

		return texture;
	}

	Resource::ImmutableCBufferPtr ResourceManager::createImmutableCBuffer(const uint32_t size,
	                                                                      const void* const data)
	{
		//常量缓冲的字节大小必须是 256 的倍数，这里自动向上对齐，多出的部分是填充
		const uint64_t alignedSize = checkAndGetAlignedCBufferSize(size);

		D3D12Resource::BufferPtr buffer = createBuffer(data, size, alignedSize, D3D12_RESOURCE_FLAG_NONE);

		context->pushCustomGraphicsCommand(
			makeLambdaCommand([buffer = buffer.get()](GraphicsCommandExecuter& executer)
		{
			D3D12Core::GraphicsCommandList* const commandList = executer.getCommandList();

			commandList->trackAndSetResourceState(buffer, D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);

			commandList->flushResourceBarriers();

			buffer->setStateTracking(false);
		}));

		return makeUnique<Resource::ImmutableCBuffer>(std::move(buffer));
	}

	Resource::DefaultCBufferPtr ResourceManager::createDefaultCBuffer(const uint32_t size,
	                                                                  const void* const data)
	{
		//常量缓冲的字节大小必须是 256 的倍数，这里自动向上对齐，多出的部分是填充
		const uint64_t alignedSize = checkAndGetAlignedCBufferSize(size);

		D3D12Resource::BufferPtr buffer = createBuffer(data, size, alignedSize, D3D12_RESOURCE_FLAG_NONE);

		return makeUnique<Resource::DefaultCBuffer>(std::move(buffer));
	}

	Resource::DefaultCBufferPtr ResourceManager::createDefaultCBuffer(const uint32_t size)
	{
		//常量缓冲的字节大小必须是 256 的倍数，这里自动向上对齐，多出的部分是填充
		const uint64_t alignedSize = checkAndGetAlignedCBufferSize(size);

		D3D12Resource::BufferPtr buffer = makeUnique<D3D12Resource::Buffer>(
			alignedSize, true, D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_COPY_DEST);

		return makeUnique<Resource::DefaultCBuffer>(std::move(buffer));
	}

	UniquePtr<Resource::DynamicCBuffer> ResourceManager::createDynamicCBuffer(const uint32_t size,
	                                                                          const void* const data)
	{
		UniquePtr<Resource::DynamicCBuffer> buffer = makeUnique<Resource::DynamicCBuffer>(size);

		if (data)
		{
			buffer->update(data, size);
		}

		return buffer;
	}

	Resource::BufferViewPtr ResourceManager::createTypedBufferView(const DXGI_FORMAT format,
	                                                               const uint64_t size,
	                                                               const bool createSRV,
	                                                               const bool createUAV,
	                                                               const bool createVBV,
	                                                               const bool createIBV,
	                                                               const bool cpuWritable,
	                                                               const void* const data)
	{
		if (createVBV && createIBV)
		{
			THROWLOG(LOGERROR() << "一个缓冲不能同时被用于顶点缓冲和索引缓冲！");
		}

		D3D12_RESOURCE_FLAGS resFlags = D3D12_RESOURCE_FLAG_NONE;

		if (createUAV)
		{
			resFlags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
		}

		D3D12Resource::BufferPtr buffer = createBuffer(data, size, size, resFlags);

		if (!cpuWritable && !createUAV)
		{
			uint32_t finalState = 0;

			if (createSRV)
			{
				finalState |= D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE;
			}

			if (createVBV)
			{
				finalState |= D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER;
			}

			if (createIBV)
			{
				finalState |= D3D12_RESOURCE_STATE_INDEX_BUFFER;
			}

			context->pushCustomGraphicsCommand(
				makeLambdaCommand([buffer = buffer.get(), finalState](GraphicsCommandExecuter& executer)
			{
				D3D12Core::GraphicsCommandList* const commandList = executer.getCommandList();

				commandList->trackAndSetResourceState(buffer, finalState);

				commandList->flushResourceBarriers();

				buffer->setStateTracking(false);
			}));
		}

		return makeUnique<Resource::BufferView>(
			std::move(buffer), 0, format, createSRV, createUAV, createVBV, createIBV, cpuWritable);
	}

	Resource::BufferViewPtr ResourceManager::createTypedBufferView(const DXGI_FORMAT format,
	                                                               const uint64_t size,
	                                                               const bool createSRV,
	                                                               const bool createUAV,
	                                                               const bool createVBV,
	                                                               const bool createIBV,
	                                                               const bool cpuWritable)
	{
		if (createVBV && createIBV)
		{
			THROWLOG(LOGERROR() << "一个缓冲不能同时被用于顶点缓冲和索引缓冲！");
		}

		D3D12_RESOURCE_FLAGS resFlags = D3D12_RESOURCE_FLAG_NONE;

		if (createUAV)
		{
			resFlags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
		}

		D3D12Resource::BufferPtr buffer = makeUnique<D3D12Resource::Buffer>(size, true, resFlags);

		return makeUnique<Resource::BufferView>(
			std::move(buffer), 0, format, createSRV, createUAV, createVBV, createIBV, cpuWritable);
	}

	Resource::BufferViewPtr ResourceManager::createStructuredBufferView(const uint32_t structureByteStride,
	                                                                    const uint64_t size,
	                                                                    const bool createSRV,
	                                                                    const bool createUAV,
	                                                                    const bool createVBV,
	                                                                    const bool cpuWritable,
	                                                                    const void* const data)
	{
		D3D12_RESOURCE_FLAGS resFlags = D3D12_RESOURCE_FLAG_NONE;

		if (createUAV)
		{
			resFlags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
		}

		D3D12Resource::BufferPtr buffer = createBuffer(data, size, size, resFlags);

		if (!cpuWritable && !createUAV)
		{
			uint32_t finalState = 0;

			if (createSRV)
			{
				finalState |= D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE;
			}

			if (createVBV)
			{
				finalState |= D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER;
			}

			context->pushCustomGraphicsCommand(
				makeLambdaCommand([buffer = buffer.get(), finalState](GraphicsCommandExecuter& executer)
			{
				D3D12Core::GraphicsCommandList* const commandList = executer.getCommandList();

				commandList->trackAndSetResourceState(buffer, finalState);

				commandList->flushResourceBarriers();

				buffer->setStateTracking(false);
			}));
		}

		return makeUnique<Resource::BufferView>(std::move(buffer),
		                                        structureByteStride,
		                                        FMT::UNKNOWN,
		                                        createSRV,
		                                        createUAV,
		                                        createVBV,
		                                        false,
		                                        cpuWritable);
	}

	Resource::BufferViewPtr ResourceManager::createStructuredBufferView(const uint32_t structureByteStride,
	                                                                    const uint64_t size,
	                                                                    const bool createSRV,
	                                                                    const bool createUAV,
	                                                                    const bool createVBV,
	                                                                    const bool cpuWritable)
	{
		D3D12_RESOURCE_FLAGS resFlags = D3D12_RESOURCE_FLAG_NONE;

		if (createUAV)
		{
			resFlags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
		}

		D3D12Resource::BufferPtr buffer = makeUnique<D3D12Resource::Buffer>(size, true, resFlags);

		return makeUnique<Resource::BufferView>(std::move(buffer),
		                                        structureByteStride,
		                                        FMT::UNKNOWN,
		                                        createSRV,
		                                        createUAV,
		                                        createVBV,
		                                        false,
		                                        cpuWritable);
	}

	Resource::BufferViewPtr ResourceManager::createByteAddressBufferView(const uint64_t size,
	                                                                     const bool createSRV,
	                                                                     const bool createUAV,
	                                                                     const bool cpuWritable,
	                                                                     const void* const data)
	{
		D3D12_RESOURCE_FLAGS resFlags = D3D12_RESOURCE_FLAG_NONE;

		if (createUAV)
		{
			resFlags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
		}

		D3D12Resource::BufferPtr buffer = createBuffer(data, size, size, resFlags);

		if (!cpuWritable && !createUAV)
		{
			uint32_t finalState = 0;

			if (createSRV)
			{
				finalState |= D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE;
			}

			context->pushCustomGraphicsCommand(
				makeLambdaCommand([buffer = buffer.get(), finalState](GraphicsCommandExecuter& executer)
			{
				D3D12Core::GraphicsCommandList* const commandList = executer.getCommandList();

				commandList->trackAndSetResourceState(buffer, finalState);

				commandList->flushResourceBarriers();

				buffer->setStateTracking(false);
			}));
		}

		return makeUnique<Resource::BufferView>(
			std::move(buffer), 0, FMT::UNKNOWN, createSRV, createUAV, false, false, cpuWritable);
	}

	Resource::BufferViewPtr ResourceManager::createByteAddressBufferView(const uint64_t size,
	                                                                     const bool createSRV,
	                                                                     const bool createUAV,
	                                                                     const bool cpuWritable)
	{
		D3D12_RESOURCE_FLAGS resFlags = D3D12_RESOURCE_FLAG_NONE;

		if (createUAV)
		{
			resFlags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
		}

		D3D12Resource::BufferPtr buffer = makeUnique<D3D12Resource::Buffer>(size, true, resFlags);

		return makeUnique<Resource::BufferView>(
			std::move(buffer), 0, FMT::UNKNOWN, createSRV, createUAV, false, false, cpuWritable);
	}

	Resource::DepthTextureViewPtr ResourceManager::createDepthTextureView(const uint32_t width,
	                                                                      const uint32_t height,
	                                                                      const DXGI_FORMAT resFormat,
	                                                                      const uint32_t arraySize,
	                                                                      const uint32_t mipLevels,
	                                                                      const bool isTextureCube)
	{
		DXGI_FORMAT clearValueFormat = FMT::UNKNOWN;

		switch (resFormat)
		{
		case FMT::D32F:
		case FMT::R32TL:
			clearValueFormat = FMT::D32F;
			break;
		case FMT::D16UN:
		case FMT::R16TL:
			clearValueFormat = FMT::D16UN;
			break;
		case FMT::D32FS8X24UI:
		case FMT::R32G8X24TL:
			clearValueFormat = FMT::D32FS8X24UI;
			break;
		case FMT::D24UNS8UI:
		case FMT::R24G8TL:
			clearValueFormat = FMT::D24UNS8UI;
			break;
		default:
			THROWLOG(LOGERROR() << "不被支持的深度模板纹理格式！");
			break;
		}

		D3D12_CLEAR_VALUE clearValue = {};
		clearValue.Format = clearValueFormat;
		clearValue.DepthStencil.Depth = 1.f;
		clearValue.DepthStencil.Stencil = 0;

		D3D12Resource::TexturePtr texture =
			makeUnique<D3D12Resource::Texture>(width,
		                                       height,
		                                       resFormat,
		                                       arraySize,
		                                       mipLevels,
		                                       true,
		                                       D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL,
		                                       &clearValue);

		return makeUnique<Resource::DepthTextureView>(std::move(texture), isTextureCube);
	}

	Resource::DepthTextureViewPtr ResourceManager::createMultisampledDepthTextureView(
		const uint32_t width,
		const uint32_t height,
		const DXGI_FORMAT resFormat,
		const uint32_t arraySize,
		const uint32_t sampleLevel,
		const bool isTextureCube,
		const uint32_t sampleQuality)
	{
		const uint32_t sampleCount = sampleLevelToSampleCount(sampleLevel);

		if (!D3D12Core::SAMPLE::isValidSampleQuality(sampleQuality))
		{
			THROWLOG(LOGERROR() << "非法的采样质量" << sampleQuality);
		}

		if (resFormat != FMT::D16UN && resFormat != FMT::D24UNS8UI && resFormat != FMT::D32F &&
		    resFormat != FMT::D32FS8X24UI)
		{
			THROWLOG(LOGERROR() << "多重采样深度模板纹理只支持 D16_UNORM、D24_UNORM_S8_UINT、"
			                       "D32_FLOAT、D32_FLOAT_S8X24_UINT 格式！");
		}

		{
			D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS levels = {};
			levels.Format = resFormat;
			levels.SampleCount = sampleCount;
			levels.Flags = D3D12_MULTISAMPLE_QUALITY_LEVELS_FLAG_NONE;

			CHECKERROR(GraphicsDevice::get()->CheckFeatureSupport(
				D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS, &levels, sizeof(levels)));

			if (levels.NumQualityLevels == 0u || sampleQuality >= levels.NumQualityLevels)
			{
				THROWLOG(LOGERROR() << "设备不支持该深度格式的" << sampleCount << "倍多重采样质量"
				                    << sampleQuality);
			}
		}

		D3D12_CLEAR_VALUE clearValue = {};
		clearValue.Format = resFormat;
		clearValue.DepthStencil.Depth = 1.f;
		clearValue.DepthStencil.Stencil = 0;

		const D3D12_RESOURCE_FLAGS resFlags =
			D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL | D3D12_RESOURCE_FLAG_DENY_SHADER_RESOURCE;

		D3D12Resource::TexturePtr texture = makeUnique<D3D12Resource::Texture>(width,
		                                                                       height,
		                                                                       resFormat,
		                                                                       arraySize,
		                                                                       1u,
		                                                                       true,
		                                                                       resFlags,
		                                                                       &clearValue,
		                                                                       D3D12_RESOURCE_STATE_DEPTH_WRITE,
		                                                                       sampleCount,
		                                                                       sampleQuality);

		return makeUnique<Resource::DepthTextureView>(std::move(texture), isTextureCube);
	}

	Resource::RenderTextureViewPtr ResourceManager::createRenderTextureView(const Utils::File::Path& filePath,
	                                                                        const bool hasUAV,
	                                                                        const bool hasRTV)
	{
		bool stateTracking = true;

		D3D12_RESOURCE_FLAGS resFlags = D3D12_RESOURCE_FLAG_NONE;

		if ((!hasRTV) && (!hasUAV))
		{
			stateTracking = false;
		}
		else
		{
			if (hasRTV)
			{
				resFlags |= D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
			}

			if (hasUAV)
			{
				resFlags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
			}
		}

		bool isTextureCube = false;

		D3D12Resource::TexturePtr texture = createTexture(filePath, resFlags, &isTextureCube);

		if (!stateTracking)
		{
			context->pushCustomGraphicsCommand(
				makeLambdaCommand([texture = texture.get()](GraphicsCommandExecuter& executer)
			{
				D3D12Core::GraphicsCommandList* const commandList = executer.getCommandList();

				commandList->trackAndSetResourceState(texture,
				                                      D3D12Resource::D3D12_TRANSITION_ALL_MIPLEVELS,
				                                      D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE);

				commandList->flushResourceBarriers();

				texture->setStateTracking(false);
			}));
		}

		if (stateTracking)
		{
			return makeUnique<Resource::RenderTextureView>(std::move(texture),
			                                               isTextureCube,
			                                               texture->getFormat(),
			                                               hasUAV ? texture->getFormat() : FMT::UNKNOWN,
			                                               hasRTV ? texture->getFormat() : FMT::UNKNOWN);
		}
		else
		{
			return makeUnique<Resource::RenderTextureView>(
				std::move(texture), isTextureCube, texture->getFormat(), FMT::UNKNOWN, FMT::UNKNOWN);
		}
	}

	Resource::RenderTextureViewPtr ResourceManager::createRenderTextureView(const uint32_t width,
	                                                                        const uint32_t height,
	                                                                        const RandomDataType type,
	                                                                        const DXGI_FORMAT srvFormat,
	                                                                        const DXGI_FORMAT uavFormat,
	                                                                        const DXGI_FORMAT rtvFormat)
	{
		const bool hasRTV = (rtvFormat != FMT::UNKNOWN);

		const bool hasUAV = (uavFormat != FMT::UNKNOWN);

		bool stateTracking = true;

		D3D12_RESOURCE_FLAGS resFlags = D3D12_RESOURCE_FLAG_NONE;

		if ((!hasRTV) && (!hasUAV))
		{
			stateTracking = false;
		}
		else
		{
			if (hasRTV)
			{
				resFlags |= D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
			}

			if (hasUAV)
			{
				resFlags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
			}
		}

		D3D12Resource::TexturePtr texture = createTexture(width, height, type, resFlags);

		if (!stateTracking)
		{
			context->pushCustomGraphicsCommand(
				makeLambdaCommand([texture = texture.get()](GraphicsCommandExecuter& executer)
			{
				D3D12Core::GraphicsCommandList* const commandList = executer.getCommandList();

				commandList->trackAndSetResourceState(texture,
				                                      D3D12Resource::D3D12_TRANSITION_ALL_MIPLEVELS,
				                                      D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE);

				commandList->flushResourceBarriers();

				texture->setStateTracking(false);
			}));
		}

		if (srvFormat == FMT::UNKNOWN)
		{
			return makeUnique<Resource::RenderTextureView>(
				std::move(texture), false, texture->getFormat(), FMT::UNKNOWN, FMT::UNKNOWN);
		}
		else
		{
			return makeUnique<Resource::RenderTextureView>(
				std::move(texture), false, srvFormat, uavFormat, rtvFormat);
		}
	}

	Resource::RenderTextureViewPtr ResourceManager::createRenderTextureView(const uint32_t width,
	                                                                        const uint32_t height,
	                                                                        const DXGI_FORMAT resFormat,
	                                                                        const uint32_t arraySize,
	                                                                        const uint32_t mipLevels,
	                                                                        const bool isTextureCube,
	                                                                        DXGI_FORMAT srvFormat,
	                                                                        DXGI_FORMAT uavFormat,
	                                                                        DXGI_FORMAT rtvFormat,
	                                                                        const float* const color)
	{
		if (srvFormat == FMT::UNKNOWN && uavFormat == FMT::UNKNOWN && rtvFormat == FMT::UNKNOWN)
		{
			srvFormat = resFormat;

			uavFormat = resFormat;

			rtvFormat = resFormat;
		}

		if (srvFormat == FMT::UNKNOWN)
		{
			THROWLOG(LOGERROR() << TOSTRING(srvFormat) << "不能为" << TOSTRING(FMT::UNKNOWN));
		}

		const bool hasUAV = (uavFormat != FMT::UNKNOWN);

		const bool hasRTV = (rtvFormat != FMT::UNKNOWN);

		if (!hasUAV && !hasRTV)
		{
			THROWLOG(LOGERROR() << TOSTRING(uavFormat) << "和" << TOSTRING(rtvFormat)
			                    << "其中一个必须为有效格式！");
		}

		D3D12_RESOURCE_FLAGS resFlags = D3D12_RESOURCE_FLAG_NONE;

		if (hasRTV)
		{
			resFlags |= D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
		}

		if (hasUAV)
		{
			resFlags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
		}

		D3D12Resource::TexturePtr texture;

		if (color)
		{
			D3D12_CLEAR_VALUE clearValue = {};
			clearValue.Format = rtvFormat;
			memcpy(clearValue.Color, color, sizeof(float) * 4);

			texture = makeUnique<D3D12Resource::Texture>(
				width, height, resFormat, arraySize, mipLevels, true, resFlags, &clearValue);
		}
		else
		{
			texture = makeUnique<D3D12Resource::Texture>(
				width, height, resFormat, arraySize, mipLevels, true, resFlags);
		}

		return makeUnique<Resource::RenderTextureView>(
			std::move(texture), isTextureCube, srvFormat, uavFormat, rtvFormat);
	}

	Resource::RenderTextureViewPtr ResourceManager::createMultisampledRenderTextureView(
		const uint32_t width,
		const uint32_t height,
		const DXGI_FORMAT resFormat,
		const uint32_t arraySize,
		const uint32_t sampleLevel,
		const bool isTextureCube,
		const DXGI_FORMAT rtvFormat,
		const uint32_t sampleQuality,
		const float* const color)
	{
		const uint32_t sampleCount = sampleLevelToSampleCount(sampleLevel);

		if (!D3D12Core::SAMPLE::isValidSampleQuality(sampleQuality))
		{
			THROWLOG(LOGERROR() << "非法的采样质量" << sampleQuality);
		}

		if (rtvFormat == FMT::UNKNOWN)
		{
			THROWLOG(LOGERROR() << "RTV格式不能为 UNKNOWN！");
		}

		{
			D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS levels = {};
			levels.Format = rtvFormat;
			levels.SampleCount = sampleCount;
			levels.Flags = D3D12_MULTISAMPLE_QUALITY_LEVELS_FLAG_NONE;

			CHECKERROR(GraphicsDevice::get()->CheckFeatureSupport(
				D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS, &levels, sizeof(levels)));

			if (levels.NumQualityLevels == 0u || sampleQuality >= levels.NumQualityLevels)
			{
				THROWLOG(LOGERROR() << "设备不支持该颜色格式的" << sampleCount << "倍多重采样质量"
				                    << sampleQuality);
			}
		}

		const D3D12_RESOURCE_FLAGS resFlags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;

		D3D12_CLEAR_VALUE clearValue = {};

		if (color)
		{
			clearValue.Format = rtvFormat;
			memcpy(clearValue.Color, color, sizeof(float) * 4);
		}

		D3D12Resource::TexturePtr texture = makeUnique<D3D12Resource::Texture>(width,
		                                                                       height,
		                                                                       resFormat,
		                                                                       arraySize,
		                                                                       1u,
		                                                                       true,
		                                                                       resFlags,
		                                                                       color ? &clearValue : nullptr,
		                                                                       D3D12_RESOURCE_STATE_RENDER_TARGET,
		                                                                       sampleCount,
		                                                                       sampleQuality);

		return makeUnique<Resource::RenderTextureView>(
			std::move(texture), isTextureCube, FMT::UNKNOWN, FMT::UNKNOWN, rtvFormat);
	}

	Resource::RenderTextureViewPtr ResourceManager::createGraphicsTexture(const uint32_t width,
	                                                                      const uint32_t height,
	                                                                      const DXGI_FORMAT resFormat,
	                                                                      const uint32_t arraySize,
	                                                                      const uint32_t mipLevels,
	                                                                      const bool isTextureCube,
	                                                                      const float* const color,
	                                                                      DXGI_FORMAT srvFormat,
	                                                                      DXGI_FORMAT rtvFormat)
	{
		if (srvFormat == FMT::UNKNOWN && rtvFormat == FMT::UNKNOWN)
		{
			srvFormat = resFormat;

			rtvFormat = resFormat;
		}
		else if ((srvFormat == FMT::UNKNOWN && rtvFormat != FMT::UNKNOWN) ||
		         (srvFormat != FMT::UNKNOWN && rtvFormat == FMT::UNKNOWN))
		{
			THROWLOG(LOGERROR() << TOSTRING(srvFormat) << "和" << TOSTRING(rtvFormat) << "要么同时为"
			                    << TOSTRING(FMT::UNKNOWN) << "，要么同时得被设置成有效值！");
		}

		return createRenderTextureView(width,
		                               height,
		                               resFormat,
		                               arraySize,
		                               mipLevels,
		                               isTextureCube,
		                               srvFormat,
		                               FMT::UNKNOWN,
		                               rtvFormat,
		                               color);
	}

	Resource::RenderTextureViewPtr ResourceManager::createComputeTexture(const uint32_t width,
	                                                                     const uint32_t height,
	                                                                     const DXGI_FORMAT resFormat,
	                                                                     const uint32_t arraySize,
	                                                                     const uint32_t mipLevels,
	                                                                     const bool isTextureCube,
	                                                                     DXGI_FORMAT srvFormat,
	                                                                     DXGI_FORMAT uavFormat)
	{
		if (srvFormat == FMT::UNKNOWN && uavFormat == FMT::UNKNOWN)
		{
			srvFormat = resFormat;

			uavFormat = resFormat;
		}
		else if ((srvFormat == FMT::UNKNOWN && uavFormat != FMT::UNKNOWN) ||
		         (srvFormat != FMT::UNKNOWN && uavFormat == FMT::UNKNOWN))
		{
			THROWLOG(LOGERROR() << TOSTRING(srvFormat) << "和" << TOSTRING(uavFormat) << "要么同时为"
			                    << TOSTRING(FMT::UNKNOWN) << "，要么同时得被设置成有效值！");
		}

		return createRenderTextureView(width,
		                               height,
		                               resFormat,
		                               arraySize,
		                               mipLevels,
		                               isTextureCube,
		                               srvFormat,
		                               uavFormat,
		                               FMT::UNKNOWN);
	}

	Resource::RenderTextureViewPtr ResourceManager::createTextureCube(const Utils::File::Path& filePath,
	                                                                  const uint32_t texturecubeResolution,
	                                                                  const bool hasUAV,
	                                                                  const bool hasRTV)
	{
		Resource::RenderTextureView* equirectangularMap = nullptr;

		{
			Resource::RenderTextureViewPtr equirectangularMapRet =
				createRenderTextureView(filePath, true, false);

			equirectangularMap = equirectangularMapRet.get();

			deferredRelease(std::move(equirectangularMapRet));
		}

		Effect::HDRClampEffect::process(*context, *equirectangularMap);

		DXGI_FORMAT resFormat = FMT::UNKNOWN;

		switch (FMT::getByteSize(equirectangularMap->getTexture()->getFormat()))
		{
		case 4:
			resFormat = FMT::RGBA8UN;
			break;
		case 8:
			resFormat = FMT::RGBA16F;
			break;
		case 16:
			resFormat = FMT::RGBA32F;
			break;
		default:
			THROWLOG(LOGERROR() << "不被支持的等距柱状图纹理格式！");
			break;
		}

		Resource::RenderTextureView* cubeMap = nullptr;

		{
			Resource::RenderTextureViewPtr cubeMapRet =
				createGraphicsTexture(texturecubeResolution, texturecubeResolution, resFormat, 6, 1, true);

			cubeMap = cubeMapRet.get();

			deferredRelease(std::move(cubeMapRet));
		}

		Effect::LatLongMapToCubeMapEffect::process(*context, *equirectangularMap, *cubeMap);

		bool stateTracking = true;

		D3D12_RESOURCE_FLAGS resFlags = D3D12_RESOURCE_FLAG_NONE;

		if ((!hasRTV) && (!hasUAV))
		{
			stateTracking = false;
		}
		else
		{
			if (hasRTV)
			{
				resFlags |= D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
			}

			if (hasUAV)
			{
				resFlags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
			}
		}

		D3D12Resource::TexturePtr dstTexture = makeUnique<D3D12Resource::Texture>(
			texturecubeResolution, texturecubeResolution, resFormat, 6, 1, true, resFlags);

		D3D12Resource::Texture* srcTexture = cubeMap->getTexture();

		//立方体贴图的内容依赖前面两个effect的输出，所以拷贝必须等到命令真正执行时再做
		context->pushCustomGraphicsCommand(makeLambdaCommand(
			[dstTexture = dstTexture.get(), srcTexture, stateTracking](GraphicsCommandExecuter& executer)
		{
			D3D12Core::GraphicsCommandList* const commandList = executer.getCommandList();

			commandList->trackAndSetResourceState(
				dstTexture, D3D12Resource::D3D12_TRANSITION_ALL_MIPLEVELS, D3D12_RESOURCE_STATE_COPY_DEST);

			commandList->trackAndSetResourceState(
				srcTexture, D3D12Resource::D3D12_TRANSITION_ALL_MIPLEVELS, D3D12_RESOURCE_STATE_COPY_SOURCE);

			commandList->flushResourceBarriers();

			for (uint32_t i = 0; i < 6; i++)
			{
				const uint32_t dstSubresource =
					D3D12CalcSubresource(0, i, 0, dstTexture->getMipLevels(), dstTexture->getArraySize());

				const uint32_t srcSubresource =
					D3D12CalcSubresource(0, i, 0, srcTexture->getMipLevels(), srcTexture->getArraySize());

				commandList->copyTextureRegion(dstTexture, dstSubresource, srcTexture, srcSubresource);
			}

			if (!stateTracking)
			{
				commandList->trackAndSetResourceState(dstTexture,
				                                      D3D12Resource::D3D12_TRANSITION_ALL_MIPLEVELS,
				                                      D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE);

				commandList->flushResourceBarriers();

				dstTexture->setStateTracking(false);
			}
		}));

		if (stateTracking)
		{
			return makeUnique<Resource::RenderTextureView>(std::move(dstTexture),
			                                               true,
			                                               dstTexture->getFormat(),
			                                               hasUAV ? dstTexture->getFormat() : FMT::UNKNOWN,
			                                               hasRTV ? dstTexture->getFormat() : FMT::UNKNOWN);
		}
		else
		{
			return makeUnique<Resource::RenderTextureView>(
				std::move(dstTexture), true, dstTexture->getFormat(), FMT::UNKNOWN, FMT::UNKNOWN);
		}
	}

	Resource::RenderTextureViewPtr ResourceManager::createTextureCube(
		const std::initializer_list<Utils::File::Path>& texturesPath,
		const DXGI_FORMAT srvFormat,
		const DXGI_FORMAT uavFormat,
		const DXGI_FORMAT rtvFormat)
	{
		D3D12Resource::Texture* srcTextures[6] = {};

		{
			D3D12Resource::TexturePtr srcTexturesRet[6];

			uint32_t index = 0;

			for (const Utils::File::Path& filePath : texturesPath)
			{
				srcTexturesRet[index] = createTexture(filePath, D3D12_RESOURCE_FLAG_NONE, nullptr);

				srcTextures[index] = srcTexturesRet[index].get();

				deferredRelease(std::move(srcTexturesRet[index]));

				index++;
			}
		}

		const bool hasRTV = (rtvFormat != FMT::UNKNOWN);

		const bool hasUAV = (uavFormat != FMT::UNKNOWN);

		bool stateTracking = true;

		D3D12_RESOURCE_FLAGS resFlags = D3D12_RESOURCE_FLAG_NONE;

		if ((!hasRTV) && (!hasUAV))
		{
			stateTracking = false;
		}
		else
		{
			if (hasRTV)
			{
				resFlags |= D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
			}

			if (hasUAV)
			{
				resFlags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
			}
		}

		D3D12Resource::TexturePtr dstTexture = makeUnique<D3D12Resource::Texture>(srcTextures[0]->getWidth(),
		                                                                          srcTextures[0]->getHeight(),
		                                                                          srcTextures[0]->getFormat(),
		                                                                          6,
		                                                                          1,
		                                                                          true,
		                                                                          resFlags);

		//立方体贴图的内容依赖源纹理，所以拷贝必须等到命令真正执行时再做
		context->pushCustomGraphicsCommand(makeLambdaCommand(
			[dstTexture = dstTexture.get(), srcTextures, stateTracking](GraphicsCommandExecuter& executer)
		{
			D3D12Core::GraphicsCommandList* const commandList = executer.getCommandList();

			commandList->trackAndSetResourceState(
				dstTexture, D3D12Resource::D3D12_TRANSITION_ALL_MIPLEVELS, D3D12_RESOURCE_STATE_COPY_DEST);

			for (uint32_t i = 0; i < 6; i++)
			{
				commandList->trackAndSetResourceState(srcTextures[i],
				                                      D3D12Resource::D3D12_TRANSITION_ALL_MIPLEVELS,
				                                      D3D12_RESOURCE_STATE_COPY_SOURCE);
			}

			commandList->flushResourceBarriers();

			for (uint32_t i = 0; i < 6; i++)
			{
				const uint32_t dstSubresource =
					D3D12CalcSubresource(0, i, 0, dstTexture->getMipLevels(), dstTexture->getArraySize());

				const uint32_t srcSubresource = D3D12CalcSubresource(
					0, 0, 0, srcTextures[i]->getMipLevels(), srcTextures[i]->getArraySize());

				commandList->copyTextureRegion(dstTexture, dstSubresource, srcTextures[i], srcSubresource);
			}

			if (!stateTracking)
			{
				commandList->trackAndSetResourceState(dstTexture,
				                                      D3D12Resource::D3D12_TRANSITION_ALL_MIPLEVELS,
				                                      D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE);

				commandList->flushResourceBarriers();

				dstTexture->setStateTracking(false);
			}
		}));

		if (srvFormat == FMT::UNKNOWN)
		{
			return makeUnique<Resource::RenderTextureView>(
				std::move(dstTexture), true, dstTexture->getFormat(), FMT::UNKNOWN, FMT::UNKNOWN);
		}
		else
		{
			return makeUnique<Resource::RenderTextureView>(
				std::move(dstTexture), true, srvFormat, uavFormat, rtvFormat);
		}
	}

	Resource::SwapBufferPtr ResourceManager::createSwapBuffer(
		const std::function<Resource::BufferViewPtr(void)>& readBufferFunc,
		const std::function<Resource::BufferViewPtr(void)>& writeBufferFunc)
	{
		return makeUnique<Resource::SwapBuffer>(readBufferFunc, writeBufferFunc);
	}

	Resource::SwapBufferPtr ResourceManager::createSwapBuffer(
		const std::function<Resource::BufferViewPtr(void)>& bufferFunc)
	{
		return makeUnique<Resource::SwapBuffer>(bufferFunc, bufferFunc);
	}

	Resource::SwapTexturePtr ResourceManager::createSwapTexture(
		const std::function<Resource::RenderTextureViewPtr(void)>& readTextureFunc,
		const std::function<Resource::RenderTextureViewPtr(void)>& writeTextureFunc)
	{
		return makeUnique<Resource::SwapTexture>(readTextureFunc, writeTextureFunc);
	}

	Resource::SwapTexturePtr ResourceManager::createSwapTexture(
		const std::function<Resource::RenderTextureViewPtr(void)>& textureFunc)
	{
		return makeUnique<Resource::SwapTexture>(textureFunc, textureFunc);
	}
}
