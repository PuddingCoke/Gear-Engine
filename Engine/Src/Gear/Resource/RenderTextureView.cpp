#include <Gear/Resource/RenderTextureView.h>

#include <Gear/Core/FMT.h>

namespace Gear::Resource
{
	RenderTextureView::RenderTextureView(D3D12Resource::TexturePtr texturePtr,
	                                     const bool isTextureCube,
	                                     const DXGI_FORMAT srvFormat,
	                                     const DXGI_FORMAT uavFormat,
	                                     const DXGI_FORMAT rtvFormat) :
		srvFormat(srvFormat),
		rtvFormat(rtvFormat),
		uavFormat(uavFormat),
		allSRVIndex(UINT32_MAX),
		srvMipIndices(),
		srvMipGPUHandles(),
		uavMipIndices(),
		rtvMipHandles(),
		viewGPUHandles(),
		viewCPUHandles(),
		texture(std::move(texturePtr))
	{
		resolveFormat = FMT::UNKNOWN;

		if (FMT::isValidResolveFormat(texture->getFormat()))
		{
			resolveFormat = texture->getFormat();
		}
		else if (FMT::isValidResolveFormat(rtvFormat))
		{
			resolveFormat = rtvFormat;
		}
		else if (FMT::isValidResolveFormat(srvFormat))
		{
			resolveFormat = srvFormat;
		}
		else if (FMT::isValidResolveFormat(uavFormat))
		{
			resolveFormat = uavFormat;
		}

		if (texture->isMultisampled())
		{
			if (hasSRV() || hasUAV())
			{
				THROWLOG(LOGERROR() << "多重采样纹理不能创建 SRV 或 UAV！");
			}

			if (!hasRTV())
			{
				THROWLOG(LOGERROR() << "多重采样纹理必须创建 RTV！");
			}
		}
		else if (!hasSRV())
		{
			THROWLOG(LOGERROR() << "非多重采样纹理的 SRV 格式不能为 UNKNOWN！");
		}

		//多重采样纹理没有SRV和UAV，跳过它们的创建
		if (!texture->isMultisampled())
		{
			//单 mip 时 allSRV 与 mip 0 的 SRV 内容完全相同，共用同一个描述符
			const uint32_t numAllSRVs = texture->getMipLevels() > 1u ? 1u : 0u;

			D3D12Core::DescriptorHandle* const descriptorHandle = createResourceDescriptorHandle(
				numAllSRVs + texture->getMipLevels() +
				static_cast<uint32_t>(uavFormat != FMT::UNKNOWN) * texture->getMipLevels());

			//创建访问所有mipslice的SRV
			if (texture->getMipLevels() > 1)
			{
				allSRVIndex = descriptorHandle->getCurrentIndex();

				D3D12_SHADER_RESOURCE_VIEW_DESC desc = {};

				if (isTextureCube)
				{
					const uint32_t cubeNum = texture->getArraySize() / 6;

					if (cubeNum > 1)
					{
						desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
						desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBEARRAY;
						desc.Format = srvFormat;
						desc.TextureCubeArray.First2DArrayFace = 0;
						desc.TextureCubeArray.MipLevels = texture->getMipLevels();
						desc.TextureCubeArray.MostDetailedMip = 0;
						desc.TextureCubeArray.ResourceMinLODClamp = 0.f;
						desc.TextureCubeArray.NumCubes = cubeNum;
					}
					else
					{
						desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
						desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBE;
						desc.Format = srvFormat;
						desc.TextureCube.MipLevels = texture->getMipLevels();
						desc.TextureCube.MostDetailedMip = 0;
						desc.TextureCube.ResourceMinLODClamp = 0.f;
					}
				}
				else
				{
					if (texture->getArraySize() > 1)
					{
						desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
						desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DARRAY;
						desc.Format = srvFormat;
						desc.Texture2DArray.ArraySize = texture->getArraySize();
						desc.Texture2DArray.FirstArraySlice = 0;
						desc.Texture2DArray.MipLevels = texture->getMipLevels();
						desc.Texture2DArray.MostDetailedMip = 0;
						desc.Texture2DArray.PlaneSlice = 0;
						desc.Texture2DArray.ResourceMinLODClamp = 0.f;
					}
					else
					{
						desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
						desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
						desc.Format = srvFormat;
						desc.Texture2D.MipLevels = texture->getMipLevels();
						desc.Texture2D.MostDetailedMip = 0;
						desc.Texture2D.PlaneSlice = 0;
						desc.Texture2D.ResourceMinLODClamp = 0.f;
					}
				}

				GraphicsDevice::get()->CreateShaderResourceView(
					texture->getResource(), &desc, descriptorHandle->getCurrentCPUHandle());

				descriptorHandle->move();
			}

			//创建访问各个mipslice的SRV
			{
				srvMipIndices.resize(texture->getMipLevels());

				srvMipGPUHandles.resize(texture->getMipLevels());

				for (uint32_t i = 0; i < texture->getMipLevels(); i++)
				{
					srvMipIndices[i] = descriptorHandle->getCurrentIndex();

					srvMipGPUHandles[i] = descriptorHandle->getCurrentGPUHandle();

					D3D12_SHADER_RESOURCE_VIEW_DESC desc = {};

					if (isTextureCube)
					{
						const uint32_t cubeNum = texture->getArraySize() / 6;

						if (cubeNum > 1)
						{
							desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
							desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBEARRAY;
							desc.Format = srvFormat;
							desc.TextureCubeArray.First2DArrayFace = 0;
							desc.TextureCubeArray.MipLevels = 1;
							desc.TextureCubeArray.MostDetailedMip = i;
							desc.TextureCubeArray.ResourceMinLODClamp = 0.f;
							desc.TextureCubeArray.NumCubes = cubeNum;
						}
						else
						{
							desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
							desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBE;
							desc.Format = srvFormat;
							desc.TextureCube.MipLevels = 1;
							desc.TextureCube.MostDetailedMip = i;
							desc.TextureCube.ResourceMinLODClamp = 0.f;
						}
					}
					else
					{
						if (texture->getArraySize() > 1)
						{
							desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
							desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DARRAY;
							desc.Format = srvFormat;
							desc.Texture2DArray.ArraySize = texture->getArraySize();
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
							desc.Format = srvFormat;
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
				if (texture->getMipLevels() == 1)
				{
					allSRVIndex = srvMipIndices[0];
				}
			}

			if (hasUAV())
			{
				D3D12Core::DescriptorHandle* const nonShaderVisibleHandle =
					createNonShaderVisibleResourceDescriptorHandle(texture->getMipLevels());

				uavMipIndices.resize(texture->getMipLevels());

				viewGPUHandles.resize(texture->getMipLevels());

				viewCPUHandles.resize(texture->getMipLevels());

				for (uint32_t i = 0; i < texture->getMipLevels(); i++)
				{
					uavMipIndices[i] = descriptorHandle->getCurrentIndex();

					D3D12_UNORDERED_ACCESS_VIEW_DESC desc = {};

					if (texture->getArraySize() > 1)
					{
						desc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2DARRAY;
						desc.Format = uavFormat;
						desc.Texture2DArray.ArraySize = texture->getArraySize();
						desc.Texture2DArray.FirstArraySlice = 0;
						desc.Texture2DArray.MipSlice = i;
						desc.Texture2DArray.PlaneSlice = 0;
					}
					else
					{
						desc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;
						desc.Format = uavFormat;
						desc.Texture2D.MipSlice = i;
						desc.Texture2D.PlaneSlice = 0;
					}

					GraphicsDevice::get()->CreateUnorderedAccessView(
						texture->getResource(), nullptr, &desc, descriptorHandle->getCurrentCPUHandle());

					//同一时间在非着色器可见的资源描述符堆创建UAV
					GraphicsDevice::get()->CreateUnorderedAccessView(
						texture->getResource(),
						nullptr,
						&desc,
						nonShaderVisibleHandle->getCurrentCPUHandle());

					viewGPUHandles[i] = descriptorHandle->getCurrentGPUHandle();

					viewCPUHandles[i] = nonShaderVisibleHandle->getCurrentCPUHandle();

					nonShaderVisibleHandle->move();

					descriptorHandle->move();
				}
			}
		}

		//创建RTV
		if (hasRTV())
		{
			D3D12Core::DescriptorHandle* const descriptorHandle =
				createRenderTargetDescriptorHandle(texture->getMipLevels());

			rtvMipHandles.resize(texture->getMipLevels());

			for (uint32_t i = 0; i < texture->getMipLevels(); i++)
			{
				rtvMipHandles[i] = descriptorHandle->getCurrentCPUHandle();

				D3D12_RENDER_TARGET_VIEW_DESC desc = {};

				desc.Format = rtvFormat;

				if (texture->isMultisampled())
				{
					if (texture->getArraySize() > 1u)
					{
						desc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DMSARRAY;
						desc.Texture2DMSArray.FirstArraySlice = 0;
						desc.Texture2DMSArray.ArraySize = texture->getArraySize();
					}
					else
					{
						desc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DMS;
					}
				}
				else if (texture->getArraySize() > 1u)
				{
					desc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DARRAY;
					desc.Texture2DArray.ArraySize = texture->getArraySize();
					desc.Texture2DArray.FirstArraySlice = 0;
					desc.Texture2DArray.MipSlice = i;
					desc.Texture2DArray.PlaneSlice = 0;
				}
				else
				{
					desc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
					desc.Texture2D.MipSlice = i;
					desc.Texture2D.PlaneSlice = 0;
				}

				GraphicsDevice::get()->CreateRenderTargetView(
					texture->getResource(), &desc, descriptorHandle->getCurrentCPUHandle());

				descriptorHandle->move();
			}
		}
	}

	RenderTextureView::RenderTextureView(const RenderTextureView& rtv) :
		ResourceBase(rtv),
		srvFormat(rtv.srvFormat),
		rtvFormat(rtv.rtvFormat),
		uavFormat(rtv.uavFormat),
		resolveFormat(rtv.resolveFormat),
		allSRVIndex(rtv.allSRVIndex),
		srvMipIndices(rtv.srvMipIndices),
		srvMipGPUHandles(rtv.srvMipGPUHandles),
		uavMipIndices(rtv.uavMipIndices),
		rtvMipHandles(rtv.rtvMipHandles),
		viewGPUHandles(rtv.viewGPUHandles),
		viewCPUHandles(rtv.viewCPUHandles),
		texture(rtv.texture ? makeUnique<D3D12Resource::Texture>(*rtv.texture) : nullptr)
	{
	}

	RenderTextureView::~RenderTextureView()
	{
	}

	ShaderResourceDesc RenderTextureView::getAllSRVIndex()
	{
		const ShaderResourceDesc desc = {
			.transitionDesc = { .type = ShaderResourceDesc::TransitionDesc::TEXTURE,
			                    .state = ShaderResourceDesc::TransitionDesc::SRV,
			                    .textureDesc = { .texture = texture.get(),
			                                     .mipSlice =
			                                         D3D12Resource::D3D12_TRANSITION_ALL_MIPLEVELS } },
			.resourceIndex = allSRVIndex,
		};

		return desc;
	}

	ShaderResourceDesc RenderTextureView::getSRVMipIndex(const uint32_t mipSlice)
	{
		const ShaderResourceDesc desc = {
			.transitionDesc = { .type = ShaderResourceDesc::TransitionDesc::TEXTURE,
			                    .state = ShaderResourceDesc::TransitionDesc::SRV,
			                    .textureDesc = { .texture = texture.get(), .mipSlice = mipSlice } },
			.resourceIndex = srvMipIndices[mipSlice]
		};

		return desc;
	}

	D3D12_GPU_DESCRIPTOR_HANDLE RenderTextureView::getSRVMipGPUHandle(const uint32_t mipSlice) const
	{
		return srvMipGPUHandles[mipSlice];
	}

	ShaderResourceDesc RenderTextureView::getUAVMipIndex(const uint32_t mipSlice)
	{
		const ShaderResourceDesc desc = {
			.transitionDesc = { .type = ShaderResourceDesc::TransitionDesc::TEXTURE,
			                    .state = ShaderResourceDesc::TransitionDesc::UAV,
			                    .textureDesc = { .texture = texture.get(), .mipSlice = mipSlice } },
			.resourceIndex = uavMipIndices[mipSlice]
		};

		return desc;
	}

	RenderTargetDesc RenderTextureView::getRTVMip(const uint32_t mipSlice)
	{
		const RenderTargetDesc desc = { .transitionDesc = { .texture = texture.get(), .mipSlice = mipSlice },
			                            .rtvHandle = rtvMipHandles[mipSlice],
			                            .rtvFormat = getRTVFormat() };

		return desc;
	}

	UnorderedAccessDesc RenderTextureView::getUAVMip(const uint32_t mipSlice)
	{
		const UnorderedAccessDesc desc = {
			.transitionDesc = { .type = UnorderedAccessDesc::TransitionDesc::TEXTURE,
			                    .textureDesc = { .texture = texture.get(), .mipSlice = mipSlice } },
			.viewGPUHandle = viewGPUHandles[mipSlice],
			.viewCPUHandle = viewCPUHandles[mipSlice],
			.resource = texture->getResource()
		};

		return desc;
	}

	ResolveSubresourceDesc RenderTextureView::getResolveDesc(const uint32_t mipSlice) const
	{
		const ResolveSubresourceDesc desc = { .transitionDesc = { .texture = texture.get(),
			                                                      .mipSlice = mipSlice },
			                                  .resolveFormat = resolveFormat };

		return desc;
	}

	D3D12Resource::Texture* RenderTextureView::getTexture() const
	{
		return texture.get();
	}

	DXGI_FORMAT RenderTextureView::getRTVFormat() const
	{
		return rtvFormat;
	}

	DXGI_FORMAT RenderTextureView::getUAVFormat() const
	{
		return uavFormat;
	}

	bool RenderTextureView::hasSRV() const
	{
		return srvFormat != FMT::UNKNOWN;
	}

	bool RenderTextureView::hasRTV() const
	{
		return rtvFormat != FMT::UNKNOWN;
	}

	bool RenderTextureView::hasUAV() const
	{
		return uavFormat != FMT::UNKNOWN;
	}

	DirectX::XMUINT3 RenderTextureView::get3Dimension(const uint32_t mipSlice) const
	{
		const DirectX::XMUINT2 dimension = get2Dimension(mipSlice);

		return DirectX::XMUINT3{ dimension.x, dimension.y, 1u };
	}

	DirectX::XMUINT2 RenderTextureView::get2Dimension(const uint32_t mipSlice) const
	{
#ifdef _DEBUG
		if (mipSlice >= texture->getMipLevels())
		{
			THROWLOG(LOGERROR() << "纹理没有这么多的mipLevel");
		}
#endif // _DEBUG

		return DirectX::XMUINT2{ texture->getWidth() >> mipSlice, texture->getHeight() >> mipSlice };
	}

}
