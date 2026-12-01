#pragma once

#ifndef _GEAR_CORE_RENDERENGINE_H_
#define _GEAR_CORE_RENDERENGINE_H_

#include <directx/d3d12.h>

struct ImFont;

namespace Gear::Core
{
	namespace D3D12Core
	{
		class CommandList;

		class CommandQueue;
	}

	namespace D3D12Resource
	{
		class Texture;
	}

	enum class AdapterVendor
	{
		NVIDIA,
		AMD,
		INTEL,
		UNKNOWN
	};

	namespace RenderEngine
	{
		void submitCommandList(D3D12Core::CommandList* const commandList);

		AdapterVendor getVendor();

		D3D12Resource::Texture* getRenderTexture();

		D3D12_CPU_DESCRIPTOR_HANDLE getBackBufferHandle();

		D3D12Core::CommandQueue* getCommandQueue();

		D3D12_GPU_VIRTUAL_ADDRESS getEngineGlobalCBufferAddress();

		bool getDisplayImGuiSurface();

		void toggleImGuiSurface();

		void toggleEngineImGuiSurface();

		ImFont* getMediumFont();

		ImFont* getLargeFont();

	}
}

#endif // !_GEAR_CORE_RENDERENGINE_H_
