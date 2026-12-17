#include <Gear/Core/D3D12Core/RenderStatePool.h>

#include <Gear/Utils/Log.h>

#include <bit>
#include <initializer_list>

namespace Gear::Core::D3D12Core
{
	namespace
	{
		inline uint64_t splitmix64(uint64_t x)
		{
			x += 0x9e3779b97f4a7c15ull;

			x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ull;

			x = (x ^ (x >> 27)) * 0x94d049bb133111ebull;

			return x ^ (x >> 31);
		}

		inline void hashCombine(uint64_t& hash, const uint64_t value)
		{
			hash ^= value + 0x9e3779b97f4a7c15ull + (hash << 6) + (hash >> 2);
		}

		inline uint64_t hashBool(const BOOL value)
		{
			return value != FALSE ? 1ull : 0ull;
		}

		inline uint64_t hashFloat(const float value)
		{
			return static_cast<uint64_t>(std::bit_cast<uint32_t>(value));
		}

		uint64_t hashBlendDesc(const D3D12_BLEND_DESC& desc)
		{
			uint64_t hash = 0x9e3779b97f4a7c15ull;

			hashCombine(hash, hashBool(desc.AlphaToCoverageEnable));

			hashCombine(hash, hashBool(desc.IndependentBlendEnable));

			for (uint32_t i = 0; i < D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT; ++i)
			{
				const D3D12_RENDER_TARGET_BLEND_DESC& rt = desc.RenderTarget[i];

				hashCombine(hash, hashBool(rt.BlendEnable));

				hashCombine(hash, hashBool(rt.LogicOpEnable));

				hashCombine(hash, static_cast<uint64_t>(rt.SrcBlend));

				hashCombine(hash, static_cast<uint64_t>(rt.DestBlend));

				hashCombine(hash, static_cast<uint64_t>(rt.BlendOp));

				hashCombine(hash, static_cast<uint64_t>(rt.SrcBlendAlpha));

				hashCombine(hash, static_cast<uint64_t>(rt.DestBlendAlpha));

				hashCombine(hash, static_cast<uint64_t>(rt.BlendOpAlpha));

				hashCombine(hash, static_cast<uint64_t>(rt.LogicOp));

				hashCombine(hash, static_cast<uint64_t>(rt.RenderTargetWriteMask));
			}

			return splitmix64(hash);
		}

		bool equalBlendDesc(const D3D12_BLEND_DESC& a, const D3D12_BLEND_DESC& b)
		{
			if ((a.AlphaToCoverageEnable != FALSE) != (b.AlphaToCoverageEnable != FALSE) ||
			    (a.IndependentBlendEnable != FALSE) != (b.IndependentBlendEnable != FALSE))
			{
				return false;
			}

			for (uint32_t i = 0; i < D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT; ++i)
			{
				const D3D12_RENDER_TARGET_BLEND_DESC& ra = a.RenderTarget[i];

				const D3D12_RENDER_TARGET_BLEND_DESC& rb = b.RenderTarget[i];

				if ((ra.BlendEnable != FALSE) != (rb.BlendEnable != FALSE) ||
				    (ra.LogicOpEnable != FALSE) != (rb.LogicOpEnable != FALSE) ||
				    ra.SrcBlend != rb.SrcBlend || ra.DestBlend != rb.DestBlend ||
				    ra.BlendOp != rb.BlendOp || ra.SrcBlendAlpha != rb.SrcBlendAlpha ||
				    ra.DestBlendAlpha != rb.DestBlendAlpha || ra.BlendOpAlpha != rb.BlendOpAlpha ||
				    ra.LogicOp != rb.LogicOp || ra.RenderTargetWriteMask != rb.RenderTargetWriteMask)
				{
					return false;
				}
			}

			return true;
		}

		uint64_t hashRasterizerDesc(const D3D12_RASTERIZER_DESC& desc)
		{
			uint64_t hash = 0x9e3779b97f4a7c15ull;

			hashCombine(hash, static_cast<uint64_t>(desc.FillMode));

			hashCombine(hash, static_cast<uint64_t>(desc.CullMode));

			hashCombine(hash, hashBool(desc.FrontCounterClockwise));

			hashCombine(hash, static_cast<uint64_t>(static_cast<uint32_t>(desc.DepthBias)));

			hashCombine(hash, hashFloat(desc.DepthBiasClamp));

			hashCombine(hash, hashFloat(desc.SlopeScaledDepthBias));

			hashCombine(hash, hashBool(desc.DepthClipEnable));

			hashCombine(hash, hashBool(desc.MultisampleEnable));

			hashCombine(hash, hashBool(desc.AntialiasedLineEnable));

			hashCombine(hash, static_cast<uint64_t>(desc.ForcedSampleCount));

			hashCombine(hash, static_cast<uint64_t>(desc.ConservativeRaster));

			return splitmix64(hash);
		}

		bool equalRasterizerDesc(const D3D12_RASTERIZER_DESC& a, const D3D12_RASTERIZER_DESC& b)
		{
			return a.FillMode == b.FillMode && a.CullMode == b.CullMode &&
			       (a.FrontCounterClockwise != FALSE) == (b.FrontCounterClockwise != FALSE) &&
			       a.DepthBias == b.DepthBias &&
			       std::bit_cast<uint32_t>(a.DepthBiasClamp) == std::bit_cast<uint32_t>(b.DepthBiasClamp) &&
			       std::bit_cast<uint32_t>(a.SlopeScaledDepthBias) ==
			           std::bit_cast<uint32_t>(b.SlopeScaledDepthBias) &&
			       (a.DepthClipEnable != FALSE) == (b.DepthClipEnable != FALSE) &&
			       (a.MultisampleEnable != FALSE) == (b.MultisampleEnable != FALSE) &&
			       (a.AntialiasedLineEnable != FALSE) == (b.AntialiasedLineEnable != FALSE) &&
			       a.ForcedSampleCount == b.ForcedSampleCount && a.ConservativeRaster == b.ConservativeRaster;
		}

		uint64_t hashDepthStencilDesc(const D3D12_DEPTH_STENCIL_DESC& desc)
		{
			uint64_t hash = 0x9e3779b97f4a7c15ull;

			hashCombine(hash, hashBool(desc.DepthEnable));

			hashCombine(hash, static_cast<uint64_t>(desc.DepthWriteMask));

			hashCombine(hash, static_cast<uint64_t>(desc.DepthFunc));

			hashCombine(hash, hashBool(desc.StencilEnable));

			hashCombine(hash, static_cast<uint64_t>(desc.StencilReadMask));

			hashCombine(hash, static_cast<uint64_t>(desc.StencilWriteMask));

			for (const D3D12_DEPTH_STENCILOP_DESC* face : { &desc.FrontFace, &desc.BackFace })
			{
				hashCombine(hash, static_cast<uint64_t>(face->StencilFailOp));

				hashCombine(hash, static_cast<uint64_t>(face->StencilDepthFailOp));

				hashCombine(hash, static_cast<uint64_t>(face->StencilPassOp));

				hashCombine(hash, static_cast<uint64_t>(face->StencilFunc));
			}

			return splitmix64(hash);
		}

		bool equalDepthStencilOpDesc(const D3D12_DEPTH_STENCILOP_DESC& a, const D3D12_DEPTH_STENCILOP_DESC& b)
		{
			return a.StencilFailOp == b.StencilFailOp && a.StencilDepthFailOp == b.StencilDepthFailOp &&
			       a.StencilPassOp == b.StencilPassOp && a.StencilFunc == b.StencilFunc;
		}

		bool equalDepthStencilDesc(const D3D12_DEPTH_STENCIL_DESC& a, const D3D12_DEPTH_STENCIL_DESC& b)
		{
			return (a.DepthEnable != FALSE) == (b.DepthEnable != FALSE) &&
			       a.DepthWriteMask == b.DepthWriteMask && a.DepthFunc == b.DepthFunc &&
			       (a.StencilEnable != FALSE) == (b.StencilEnable != FALSE) &&
			       a.StencilReadMask == b.StencilReadMask && a.StencilWriteMask == b.StencilWriteMask &&
			       equalDepthStencilOpDesc(a.FrontFace, b.FrontFace) &&
			       equalDepthStencilOpDesc(a.BackFace, b.BackFace);
		}

		template<typename Desc, typename HashFunc, typename EqualFunc>
		uint32_t internState(std::vector<Desc>& states,
		                     std::unordered_map<uint64_t, std::vector<uint32_t>>& buckets,
		                     const Desc& desc,
		                     const HashFunc hashFunc,
		                     const EqualFunc equalFunc)
		{
			const uint64_t hash = hashFunc(desc);

			std::vector<uint32_t>& candidates = buckets[hash];

			for (const uint32_t id : candidates)
			{
				if (equalFunc(states[id], desc))
				{
					return id;
				}
			}

			if (states.size() >= INVALID_STATE_ID)
			{
				THROWLOG(LOGERROR() << "渲染状态池已满");
			}

			const uint32_t id = static_cast<uint32_t>(states.size());

			states.push_back(desc);

			candidates.push_back(id);

			return id;
		}
	}

	uint32_t RenderStatePools::internBlendState(const D3D12_BLEND_DESC& desc)
	{
		return internState(blendStates, blendBuckets, desc, hashBlendDesc, equalBlendDesc);
	}

	const D3D12_BLEND_DESC& RenderStatePools::getBlendState(const uint32_t id) const
	{
		if (id >= blendStates.size())
		{
			THROWLOG(LOGERROR() << "非法的混合状态ID：" << id);
		}

		return blendStates[id];
	}

	uint32_t RenderStatePools::internRasterizerState(const D3D12_RASTERIZER_DESC& desc)
	{
		return internState(
			rasterizerStates, rasterizerBuckets, desc, hashRasterizerDesc, equalRasterizerDesc);
	}

	const D3D12_RASTERIZER_DESC& RenderStatePools::getRasterizerState(const uint32_t id) const
	{
		if (id >= rasterizerStates.size())
		{
			THROWLOG(LOGERROR() << "非法的光栅化状态ID：" << id);
		}

		return rasterizerStates[id];
	}

	uint32_t RenderStatePools::internDepthStencilState(const D3D12_DEPTH_STENCIL_DESC& desc)
	{
		return internState(depthStencilStates,
		                   depthStencilBuckets,
		                   desc,
		                   hashDepthStencilDesc,
		                   equalDepthStencilDesc);
	}

	const D3D12_DEPTH_STENCIL_DESC& RenderStatePools::getDepthStencilState(const uint32_t id) const
	{
		if (id >= depthStencilStates.size())
		{
			THROWLOG(LOGERROR() << "非法的深度模板状态ID：" << id);
		}

		return depthStencilStates[id];
	}

	RenderStatePools& getRenderStatePools()
	{
		thread_local RenderStatePools pools;

		return pools;
	}
}
