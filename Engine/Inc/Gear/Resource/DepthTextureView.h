#pragma once

#ifndef _GEAR_RESOURCE_DEPTHTEXTUREVIEW_H_
#define _GEAR_RESOURCE_DEPTHTEXTUREVIEW_H_

#include <Gear/Core/D3D12Resource/Texture.h>

#include "ResourceBase.h"

namespace Gear::Resource
{
	CREATESAFETYPE(DepthTextureView);

	class DepthTextureView : public ResourceBase
	{
	public:

		DepthTextureView() = delete;

		//支持的类型
		//R32_TYPELESS
		//R16_TYPELESS
		//R32G8X24_TYPELESS
		//R24G8_TYPELESS
		//多重采样时只支持
		//D16_UNORM
		//D24_UNORM_S8_UINT
		//D32_FLOAT
		//D32_FLOAT_S8X24_UINT
		DepthTextureView(D3D12Resource::TexturePtr texturePtr,
		                 const bool isTextureCube);

		DepthTextureView(const DepthTextureView&);

		~DepthTextureView();

		ShaderResourceDesc getAllDepthIndex();

		ShaderResourceDesc getAllStencilIndex();

		ShaderResourceDesc getDepthMipIndex(const uint32_t mipSlice);

		D3D12_GPU_DESCRIPTOR_HANDLE getDepthMipGPUHandle(const uint32_t mipSlice) const;

		ShaderResourceDesc getStencilMipIndex(const uint32_t mipSlice);

		DepthStencilDesc getDSVMip(const uint32_t mipSlice);

		D3D12Resource::Texture* getTexture() const;

		DXGI_FORMAT getDSVFormat() const;

		bool hasSRV() const;

	private:

		DXGI_FORMAT depthSRVFormat;

		DXGI_FORMAT stencilSRVFormat;

		DXGI_FORMAT dsvFormat;

		uint32_t allDepthSRVIndex;

		uint32_t allStencilSRVIndex;

		std::vector<uint32_t> depthSRVMipIndices;

		std::vector<D3D12_GPU_DESCRIPTOR_HANDLE> depthSRVMipGPUHandles;

		std::vector<uint32_t> stencilSRVMipIndices;

		std::vector<D3D12_CPU_DESCRIPTOR_HANDLE> dsvMipHandles;

		D3D12Resource::TexturePtr texture;
	};
}

#endif // !_GEAR_RESOURCE_DEPTHTEXTUREVIEW_H_
