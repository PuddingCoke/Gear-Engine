#pragma once

#ifndef _GEAR_CORE_CLEARCOMMANDDESC_H_
#define _GEAR_CORE_CLEARCOMMANDDESC_H_

#include <Gear/Resource/PipelineResourceDesc.h>

namespace Gear::Core
{
	struct ClearRenderTargetDesc
	{
		Resource::RenderTargetDesc desc{};

		float clearValue[4]{};
	};

	struct ClearDepthStencilDesc
	{
		Resource::DepthStencilDesc desc{};

		D3D12_CLEAR_FLAGS flags = static_cast<D3D12_CLEAR_FLAGS>(0);

		float depth = 0.f;

		uint8_t stencil = 0;
	};

	struct ClearUnorderedAccessDesc
	{
		Resource::UnorderedAccessDesc desc{};

		bool isFloat = true;

		float floatValues[4]{};

		uint32_t uintValues[4]{};
	};
}

#endif // !_GEAR_CORE_CLEARCOMMANDDESC_H_
