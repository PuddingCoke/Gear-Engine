#include <Gear/Core/FMT.h>

#include <Gear/Core/GraphicsDevice.h>

#include <Gear/Utils/Math.h>

namespace Gear::Core::FMT
{
	PlaneCountType planeCountTable[formatTableLength] = {};

	bool isTypeLessFormatTable[formatTableLength] = {};

	bool isValidResolveFormatTable[formatTableLength] = {};

	FormatIndexType rtvFormatIndexTable[formatTableLength] = {};

	FormatIndexType dsvFormatIndexTable[formatTableLength] = {};

	uint32_t rtvFormatBits = 0u;

	uint32_t dsvFormatBits = 0u;

	namespace Internal
	{
		void initialize()
		{
			CD3DX12FeatureSupport featureSupport;

			featureSupport.Init(GraphicsDevice::get());

			//获取格式的平面个数
			for (FormatIndexType i = 0; i < formatTableLength; i++)
			{
				const DXGI_FORMAT format = static_cast<DXGI_FORMAT>(i);

				featureSupport.FormatInfo(format, planeCountTable[i]);
			}

			//初始化真正的typeless资源格式表
			{
				isTypeLessFormatTable[static_cast<uint32_t>(DXGI_FORMAT_R32G32B32A32_TYPELESS)] = true;
				isTypeLessFormatTable[static_cast<uint32_t>(DXGI_FORMAT_R32G32B32_TYPELESS)] = true;
				isTypeLessFormatTable[static_cast<uint32_t>(DXGI_FORMAT_R16G16B16A16_TYPELESS)] = true;
				isTypeLessFormatTable[static_cast<uint32_t>(DXGI_FORMAT_R32G32_TYPELESS)] = true;
				isTypeLessFormatTable[static_cast<uint32_t>(DXGI_FORMAT_R32G8X24_TYPELESS)] = true;
				isTypeLessFormatTable[static_cast<uint32_t>(DXGI_FORMAT_R10G10B10A2_TYPELESS)] = true;
				isTypeLessFormatTable[static_cast<uint32_t>(DXGI_FORMAT_R8G8B8A8_TYPELESS)] = true;
				isTypeLessFormatTable[static_cast<uint32_t>(DXGI_FORMAT_R16G16_TYPELESS)] = true;
				isTypeLessFormatTable[static_cast<uint32_t>(DXGI_FORMAT_R32_TYPELESS)] = true;
				isTypeLessFormatTable[static_cast<uint32_t>(DXGI_FORMAT_R24G8_TYPELESS)] = true;
				isTypeLessFormatTable[static_cast<uint32_t>(DXGI_FORMAT_R8G8_TYPELESS)] = true;
				isTypeLessFormatTable[static_cast<uint32_t>(DXGI_FORMAT_R16_TYPELESS)] = true;
				isTypeLessFormatTable[static_cast<uint32_t>(DXGI_FORMAT_R8_TYPELESS)] = true;
				isTypeLessFormatTable[static_cast<uint32_t>(DXGI_FORMAT_BC1_TYPELESS)] = true;
				isTypeLessFormatTable[static_cast<uint32_t>(DXGI_FORMAT_BC2_TYPELESS)] = true;
				isTypeLessFormatTable[static_cast<uint32_t>(DXGI_FORMAT_BC3_TYPELESS)] = true;
				isTypeLessFormatTable[static_cast<uint32_t>(DXGI_FORMAT_BC4_TYPELESS)] = true;
				isTypeLessFormatTable[static_cast<uint32_t>(DXGI_FORMAT_BC5_TYPELESS)] = true;
				isTypeLessFormatTable[static_cast<uint32_t>(DXGI_FORMAT_B8G8R8A8_TYPELESS)] = true;
				isTypeLessFormatTable[static_cast<uint32_t>(DXGI_FORMAT_B8G8R8X8_TYPELESS)] = true;
				isTypeLessFormatTable[static_cast<uint32_t>(DXGI_FORMAT_BC6H_TYPELESS)] = true;
				isTypeLessFormatTable[static_cast<uint32_t>(DXGI_FORMAT_BC7_TYPELESS)] = true;
			}

			//获取支持MSAA解析的格式表
			for (FormatIndexType i = 0; i < formatTableLength; i++)
			{
				const DXGI_FORMAT format = static_cast<DXGI_FORMAT>(i);

				D3D12_FORMAT_SUPPORT1 support1 = {};

				D3D12_FORMAT_SUPPORT2 support2 = {};

				if (SUCCEEDED(featureSupport.FormatSupport(format, support1, support2)))
				{
					isValidResolveFormatTable[i] =
						(support1 & D3D12_FORMAT_SUPPORT1_MULTISAMPLE_RESOLVE) != 0;
				}
			}

			//获取RTV索引
			{
				FormatIndexType rtvFormatIndex = 1u;

				for (FormatIndexType i = 0; i < formatTableLength; i++)
				{
					const DXGI_FORMAT format = static_cast<DXGI_FORMAT>(i);

					D3D12_FORMAT_SUPPORT1 support1;

					D3D12_FORMAT_SUPPORT2 support2;

					featureSupport.FormatSupport(format, support1, support2);

					//0保留给不能作为RTV的格式（包括UNKNOWN），这类格式作为渲染目标会在创建RTV视图时失败，
					//不会进入正常渲染路径；可用格式从1开始分配，避免与未使用槽位的0产生UID冲突
					rtvFormatIndexTable[i] =
						(support1 & D3D12_FORMAT_SUPPORT1_RENDER_TARGET) ? rtvFormatIndex++ : 0u;
				}

				const uint32_t index =
					Utils::Math::bitScanReverse(static_cast<uint32_t>(rtvFormatIndex) - 1u);

				if (index == UINT32_MAX)
				{
					THROWLOG(LOGERROR() << "无法计算" << COLORIZEVAR(rtvFormatBits));
				}

				rtvFormatBits = index + 1u;
			}

			//获取DSV索引
			{
				FormatIndexType dsvFormatIndex = 1u;

				for (FormatIndexType i = 0; i < formatTableLength; i++)
				{
					const DXGI_FORMAT format = static_cast<DXGI_FORMAT>(i);

					D3D12_FORMAT_SUPPORT1 support1;

					D3D12_FORMAT_SUPPORT2 support2;

					featureSupport.FormatSupport(format, support1, support2);

					//0保留给不能作为DSV的格式（包括表示无深度模板的UNKNOWN），这类格式作为深度模板会在创建DSV视图时失败，
					//不会进入正常渲染路径；可用格式从1开始分配，避免无DSV状态与首个可用格式产生UID冲突
					dsvFormatIndexTable[i] =
						(support1 & D3D12_FORMAT_SUPPORT1_DEPTH_STENCIL) ? dsvFormatIndex++ : 0u;
				}

				const uint32_t index =
					Utils::Math::bitScanReverse(static_cast<uint32_t>(dsvFormatIndex) - 1u);

				if (index == UINT32_MAX)
				{
					THROWLOG(LOGERROR() << "无法计算" << COLORIZEVAR(dsvFormatBits));
				}

				dsvFormatBits = index + 1u;
			}
		}
	}

	PlaneCountType getPlaneCount(const DXGI_FORMAT format)
	{
		return planeCountTable[static_cast<uint32_t>(format)];
	}

	bool isTypeLessFormat(const DXGI_FORMAT format)
	{
		const uint32_t index = static_cast<uint32_t>(format);

		return index < formatTableLength && isTypeLessFormatTable[index];
	}

	bool isValidResolveFormat(const DXGI_FORMAT format)
	{
		const uint32_t index = static_cast<uint32_t>(format);

		return index < formatTableLength && isValidResolveFormatTable[index];
	}

	FormatIndexType getRTVFormatIndex(const DXGI_FORMAT format)
	{
		return rtvFormatIndexTable[static_cast<uint32_t>(format)];
	}

	FormatIndexType getDSVFormatIndex(const DXGI_FORMAT format)
	{
		return dsvFormatIndexTable[static_cast<uint32_t>(format)];
	}

	uint32_t getRTVFormatBits()
	{
		return rtvFormatBits;
	}

	uint32_t getDSVFormatBits()
	{
		return dsvFormatBits;
	}
}
