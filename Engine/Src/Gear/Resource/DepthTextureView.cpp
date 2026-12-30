#include <Gear/Resource/DepthTextureView.h>

#include <Gear/Core/FMT.h>

namespace Gear::Resource
{
	DepthTextureView::DepthTextureView(D3D12Resource::TexturePtr texturePtr, const bool isTextureCube) :
		depthSRVFormat(FMT::UNKNOWN),
		stencilSRVFormat(FMT::UNKNOWN),
		dsvFormat(FMT::UNKNOWN),
		allDepthSRVIndex(UINT32_MAX),
		allStencilSRVIndex(UINT32_MAX),
		depthSRVMipIndices(),
		depthSRVMipGPUHandles(),
		stencilSRVMipIndices(),
		dsvMipHandles(),
		texture(std::move(texturePtr))
	{
		const uint32_t mipLevels = texture->getMipLevels();

		const uint32_t arraySize = texture->getArraySize();

		const bool isMultisampled = texture->isMultisampled();

		if (isMultisampled)
		{
			const DXGI_FORMAT format = texture->getFormat();

			if (format != FMT::D16UN && format != FMT::D24UNS8UI && format != FMT::D32F &&
			    format != FMT::D32FS8X24UI)
			{
				THROWLOG(LOGERROR() << "多重采样深度模板纹理的格式只能为 D16_UNORM、D24_UNORM_S8_UINT、"
				                       "D32_FLOAT 或 D32_FLOAT_S8X24_UINT！");
			}
		}

		switch (texture->getFormat())
		{
		case FMT::D32F:
		case FMT::D16UN:
		case FMT::D32FS8X24UI:
		case FMT::D24UNS8UI:
			dsvFormat = texture->getFormat();
			break;
		case FMT::R32TL:
			depthSRVFormat = FMT::R32F;
			dsvFormat = FMT::D32F;
			break;
		case FMT::R16TL:
			depthSRVFormat = FMT::R16UN;
			dsvFormat = FMT::D16UN;
			break;
		case FMT::R32G8X24TL:
			depthSRVFormat = FMT::R32FX8X24TL;
			stencilSRVFormat = FMT::X32TLG8X24UI;
			dsvFormat = FMT::D32FS8X24UI;
			break;
		case FMT::R24G8TL:
			depthSRVFormat = FMT::R24UNX8TL;
			stencilSRVFormat = FMT::X24TLG8UI;
			dsvFormat = FMT::D24UNS8UI;
			break;
		default:
			THROWLOG(LOGERROR() << "不支持的深度模板纹理格式！");
			break;
		}

		const bool hasDepthSRV = (!isMultisampled) && (depthSRVFormat != FMT::UNKNOWN);

		const bool hasStencilSRV = (!isMultisampled) && (stencilSRVFormat != FMT::UNKNOWN);

		//创建DSV
		{
			D3D12Core::DescriptorHandle* descriptorHandle = createDepthStencilDescriptorHandle(mipLevels);

			dsvMipHandles.resize(mipLevels);

			for (uint32_t i = 0; i < mipLevels; i++)
			{
				dsvMipHandles[i] = descriptorHandle->getCurrentCPUHandle();

				D3D12_DEPTH_STENCIL_VIEW_DESC desc = {};

				desc.Format = dsvFormat;

				if (isMultisampled)
				{
					if (arraySize > 1u)
					{
						desc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DMSARRAY;
						desc.Texture2DMSArray.FirstArraySlice = 0;
						desc.Texture2DMSArray.ArraySize = arraySize;
					}
					else
					{
						desc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DMS;
					}
				}
				else if (arraySize > 1u)
				{
					desc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DARRAY;
					desc.Texture2DArray.ArraySize = arraySize;
					desc.Texture2DArray.FirstArraySlice = 0;
					desc.Texture2DArray.MipSlice = i;
				}
				else
				{
					desc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
					desc.Texture2D.MipSlice = i;
				}

				GraphicsDevice::get()->CreateDepthStencilView(
					texture->getResource(), &desc, descriptorHandle->getCurrentCPUHandle());

				descriptorHandle->move();
			}
		}

		{
			//单 mip 时 allSRV 与 mip 0 的 SRV 内容完全相同，共用同一个描述符
			const uint32_t numAllSRVs = mipLevels > 1u ? 1u : 0u;

			D3D12Core::DescriptorHandle* const descriptorHandle = createResourceDescriptorHandle(
				(static_cast<uint32_t>(hasDepthSRV) + static_cast<uint32_t>(hasStencilSRV)) *
				(numAllSRVs + mipLevels));

			if (descriptorHandle)
			{
				if (hasDepthSRV)
				{
					//创建能访问所有mipslice的SRV
					if (mipLevels > 1)
					{
						allDepthSRVIndex = descriptorHandle->getCurrentIndex();

						D3D12_SHADER_RESOURCE_VIEW_DESC desc = {};

						if (isTextureCube)
						{
							const uint32_t numCube = arraySize / 6;

							if (numCube > 1)
							{
								desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
								desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBEARRAY;
								desc.Format = depthSRVFormat;
								desc.TextureCubeArray.First2DArrayFace = 0;
								desc.TextureCubeArray.MipLevels = mipLevels;
								desc.TextureCubeArray.MostDetailedMip = 0;
								desc.TextureCubeArray.NumCubes = numCube;
								desc.TextureCubeArray.ResourceMinLODClamp = 0.f;
							}
							else
							{
								desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
								desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBE;
								desc.Format = depthSRVFormat;
								desc.TextureCube.MipLevels = mipLevels;
								desc.TextureCube.MostDetailedMip = 0;
								desc.TextureCube.ResourceMinLODClamp = 0.f;
							}
						}
						else
						{
							if (arraySize > 1)
							{
								desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
								desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DARRAY;
								desc.Format = depthSRVFormat;
								desc.Texture2DArray.ArraySize = arraySize;
								desc.Texture2DArray.FirstArraySlice = 0;
								desc.Texture2DArray.MipLevels = mipLevels;
								desc.Texture2DArray.MostDetailedMip = 0;
								desc.Texture2DArray.PlaneSlice = 0;
								desc.Texture2DArray.ResourceMinLODClamp = 0.f;
							}
							else
							{
								desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
								desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
								desc.Format = depthSRVFormat;
								desc.Texture2D.MipLevels = mipLevels;
								desc.Texture2D.MostDetailedMip = 0;
								desc.Texture2D.PlaneSlice = 0;
								desc.Texture2D.ResourceMinLODClamp = 0.f;
							}
						}

						GraphicsDevice::get()->CreateShaderResourceView(
							texture->getResource(), &desc, descriptorHandle->getCurrentCPUHandle());

						descriptorHandle->move();
					}

					depthSRVMipIndices.resize(mipLevels);

					depthSRVMipGPUHandles.resize(mipLevels);

					for (uint32_t i = 0; i < texture->getMipLevels(); i++)
					{
						depthSRVMipIndices[i] = descriptorHandle->getCurrentIndex();

						depthSRVMipGPUHandles[i] = descriptorHandle->getCurrentGPUHandle();

						D3D12_SHADER_RESOURCE_VIEW_DESC desc = {};

						if (isTextureCube)
						{
							const uint32_t numCube = arraySize / 6;

							if (numCube > 1)
							{
								desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
								desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBEARRAY;
								desc.Format = depthSRVFormat;
								desc.TextureCubeArray.First2DArrayFace = 0;
								desc.TextureCubeArray.MipLevels = 1;
								desc.TextureCubeArray.MostDetailedMip = i;
								desc.TextureCubeArray.NumCubes = numCube;
								desc.TextureCubeArray.ResourceMinLODClamp = 0.f;
							}
							else
							{
								desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
								desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBE;
								desc.Format = depthSRVFormat;
								desc.TextureCube.MipLevels = 1;
								desc.TextureCube.MostDetailedMip = i;
								desc.TextureCube.ResourceMinLODClamp = 0.f;
							}
						}
						else
						{
							if (arraySize > 1)
							{
								desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
								desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DARRAY;
								desc.Format = depthSRVFormat;
								desc.Texture2DArray.ArraySize = arraySize;
								desc.Texture2DArray.FirstArraySlice = 0;
								desc.Texture2DArray.MipLevels = 1;
								desc.Texture2DArray.MostDetailedMip = i;
								desc.Texture2DArray.PlaneSlice = 0;
								desc.Texture2DArray.ResourceMinLODClamp = 0.f;
							}
							else
							{
								desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
								desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
								desc.Format = depthSRVFormat;
								desc.Texture2D.MipLevels = 1;
								desc.Texture2D.MostDetailedMip = i;
								desc.Texture2D.PlaneSlice = 0;
								desc.Texture2D.ResourceMinLODClamp = 0.f;
							}
						}

						GraphicsDevice::get()->CreateShaderResourceView(
							texture->getResource(), &desc, descriptorHandle->getCurrentCPUHandle());

						descriptorHandle->move();
					}

					//单 mip 时 allSRV 与 mip 0 的 SRV 内容完全相同，借用同一个描述符
					if (mipLevels == 1)
					{
						allDepthSRVIndex = depthSRVMipIndices[0];
					}
				}

				if (hasStencilSRV)
				{
					//创建能访问所有mipslice的SRV
					if (mipLevels > 1)
					{
						allStencilSRVIndex = descriptorHandle->getCurrentIndex();

						D3D12_SHADER_RESOURCE_VIEW_DESC desc = {};

						if (isTextureCube)
						{
							const uint32_t numCube = arraySize / 6;

							if (numCube > 1)
							{
								desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
								desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBEARRAY;
								desc.Format = stencilSRVFormat;
								desc.TextureCubeArray.First2DArrayFace = 0;
								desc.TextureCubeArray.MipLevels = mipLevels;
								desc.TextureCubeArray.MostDetailedMip = 0;
								desc.TextureCubeArray.NumCubes = numCube;
								desc.TextureCubeArray.ResourceMinLODClamp = 0.f;
							}
							else
							{
								desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
								desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBE;
								desc.Format = stencilSRVFormat;
								desc.TextureCube.MipLevels = mipLevels;
								desc.TextureCube.MostDetailedMip = 0;
								desc.TextureCube.ResourceMinLODClamp = 0.f;
							}
						}
						else
						{
							if (arraySize > 1)
							{
								desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
								desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DARRAY;
								desc.Format = stencilSRVFormat;
								desc.Texture2DArray.ArraySize = arraySize;
								desc.Texture2DArray.FirstArraySlice = 0;
								desc.Texture2DArray.MipLevels = mipLevels;
								desc.Texture2DArray.MostDetailedMip = 0;
								desc.Texture2DArray.PlaneSlice = 0;
								desc.Texture2DArray.ResourceMinLODClamp = 0.f;
							}
							else
							{
								desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
								desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
								desc.Format = stencilSRVFormat;
								desc.Texture2D.MipLevels = mipLevels;
								desc.Texture2D.MostDetailedMip = 0;
								desc.Texture2D.PlaneSlice = 0;
								desc.Texture2D.ResourceMinLODClamp = 0.f;
							}
						}

						GraphicsDevice::get()->CreateShaderResourceView(
							texture->getResource(), &desc, descriptorHandle->getCurrentCPUHandle());

						descriptorHandle->move();
					}

					stencilSRVMipIndices.resize(mipLevels);

					for (uint32_t i = 0; i < texture->getMipLevels(); i++)
					{
						stencilSRVMipIndices[i] = descriptorHandle->getCurrentIndex();

						D3D12_SHADER_RESOURCE_VIEW_DESC desc = {};

						if (isTextureCube)
						{
							const uint32_t numCube = arraySize / 6;

							if (numCube > 1)
							{
								desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
								desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBEARRAY;
								desc.Format = stencilSRVFormat;
								desc.TextureCubeArray.First2DArrayFace = 0;
								desc.TextureCubeArray.MipLevels = 1;
								desc.TextureCubeArray.MostDetailedMip = i;
								desc.TextureCubeArray.NumCubes = numCube;
								desc.TextureCubeArray.ResourceMinLODClamp = 0.f;
							}
							else
							{
								desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
								desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBE;
								desc.Format = stencilSRVFormat;
								desc.TextureCube.MipLevels = 1;
								desc.TextureCube.MostDetailedMip = i;
								desc.TextureCube.ResourceMinLODClamp = 0.f;
							}
						}
						else
						{
							if (arraySize > 1)
							{
								desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
								desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DARRAY;
								desc.Format = stencilSRVFormat;
								desc.Texture2DArray.ArraySize = arraySize;
								desc.Texture2DArray.FirstArraySlice = 0;
								desc.Texture2DArray.MipLevels = 1;
								desc.Texture2DArray.MostDetailedMip = i;
								desc.Texture2DArray.PlaneSlice = 0;
								desc.Texture2DArray.ResourceMinLODClamp = 0.f;
							}
							else
							{
								desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
								desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
								desc.Format = stencilSRVFormat;
								desc.Texture2D.MipLevels = 1;
								desc.Texture2D.MostDetailedMip = i;
								desc.Texture2D.PlaneSlice = 0;
								desc.Texture2D.ResourceMinLODClamp = 0.f;
							}
						}

						GraphicsDevice::get()->CreateShaderResourceView(
							texture->getResource(), &desc, descriptorHandle->getCurrentCPUHandle());

						descriptorHandle->move();
					}

					//单 mip 时 allSRV 与 mip 0 的 SRV 内容完全相同，借用同一个描述符
					if (mipLevels == 1)
					{
						allStencilSRVIndex = stencilSRVMipIndices[0];
					}
				}
			}
		}
	}

	DepthTextureView::DepthTextureView(const DepthTextureView& dtv) :
		ResourceBase(dtv),
		depthSRVFormat(dtv.depthSRVFormat),
		stencilSRVFormat(dtv.stencilSRVFormat),
		dsvFormat(dtv.dsvFormat),
		allDepthSRVIndex(dtv.allDepthSRVIndex),
		allStencilSRVIndex(dtv.allStencilSRVIndex),
		depthSRVMipIndices(dtv.depthSRVMipIndices),
		depthSRVMipGPUHandles(dtv.depthSRVMipGPUHandles),
		stencilSRVMipIndices(dtv.stencilSRVMipIndices),
		dsvMipHandles(dtv.dsvMipHandles),
		texture(dtv.texture ? makeUnique<D3D12Resource::Texture>(*dtv.texture) : nullptr)
	{
	}

	DepthTextureView::~DepthTextureView()
	{
	}

	ShaderResourceDesc DepthTextureView::getAllDepthIndex()
	{
		const ShaderResourceDesc desc = {
			.transitionDesc = { .type = ShaderResourceDesc::TransitionDesc::TEXTURE,
			                    .state = ShaderResourceDesc::TransitionDesc::SRV,
			                    .textureDesc = { .texture = texture.get(),
			                                     .mipSlice =
			                                         D3D12Resource::D3D12_TRANSITION_ALL_MIPLEVELS } },
			.resourceIndex = allDepthSRVIndex,
		};

		return desc;
	}

	ShaderResourceDesc DepthTextureView::getAllStencilIndex()
	{
		const ShaderResourceDesc desc = {
			.transitionDesc = { .type = ShaderResourceDesc::TransitionDesc::TEXTURE,
			                    .state = ShaderResourceDesc::TransitionDesc::SRV,
			                    .textureDesc = { .texture = texture.get(),
			                                     .mipSlice =
			                                         D3D12Resource::D3D12_TRANSITION_ALL_MIPLEVELS } },
			.resourceIndex = allStencilSRVIndex,
		};

		return desc;
	}

	ShaderResourceDesc DepthTextureView::getDepthMipIndex(const uint32_t mipSlice)
	{
		const ShaderResourceDesc desc = {
			.transitionDesc = { .type = ShaderResourceDesc::TransitionDesc::TEXTURE,
			                    .state = ShaderResourceDesc::TransitionDesc::SRV,
			                    .textureDesc = { .texture = texture.get(), .mipSlice = mipSlice } },
			.resourceIndex = depthSRVMipIndices[mipSlice],
		};

		return desc;
	}

	D3D12_GPU_DESCRIPTOR_HANDLE DepthTextureView::getDepthMipGPUHandle(const uint32_t mipSlice) const
	{
		return depthSRVMipGPUHandles[mipSlice];
	}

	ShaderResourceDesc DepthTextureView::getStencilMipIndex(const uint32_t mipSlice)
	{
		const ShaderResourceDesc desc = {
			.transitionDesc = { .type = ShaderResourceDesc::TransitionDesc::TEXTURE,
			                    .state = ShaderResourceDesc::TransitionDesc::SRV,
			                    .textureDesc = { .texture = texture.get(), .mipSlice = mipSlice } },
			.resourceIndex = stencilSRVMipIndices[mipSlice]
		};

		return desc;
	}

	DepthStencilDesc DepthTextureView::getDSVMip(const uint32_t mipSlice)
	{
		const DepthStencilDesc desc = { .transitionDesc = { .texture = texture.get(), .mipSlice = mipSlice },
			                            .dsvHandle = dsvMipHandles[mipSlice],
			                            .dsvFormat = getDSVFormat() };

		return desc;
	}

	D3D12Resource::Texture* DepthTextureView::getTexture() const
	{
		return texture.get();
	}

	DXGI_FORMAT DepthTextureView::getDSVFormat() const
	{
		return dsvFormat;
	}

	bool DepthTextureView::hasSRV() const
	{
		return !depthSRVMipIndices.empty() || !stencilSRVMipIndices.empty();
	}
}
