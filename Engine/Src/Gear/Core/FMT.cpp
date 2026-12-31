#include <Gear/Core/FMT.h>

#include <Gear/Core/GraphicsDevice.h>

#include <Gear/Utils/Math.h>

namespace Gear::Core::FMT
{
	constexpr const char* formatNameTable[formatTableLength] = {
		"UNKNOWN",
		"R32G32B32A32_TYPELESS",
		"R32G32B32A32_FLOAT",
		"R32G32B32A32_UINT",
		"R32G32B32A32_SINT",
		"R32G32B32_TYPELESS",
		"R32G32B32_FLOAT",
		"R32G32B32_UINT",
		"R32G32B32_SINT",
		"R16G16B16A16_TYPELESS",
		"R16G16B16A16_FLOAT",
		"R16G16B16A16_UNORM",
		"R16G16B16A16_UINT",
		"R16G16B16A16_SNORM",
		"R16G16B16A16_SINT",
		"R32G32_TYPELESS",
		"R32G32_FLOAT",
		"R32G32_UINT",
		"R32G32_SINT",
		"R32G8X24_TYPELESS",
		"D32_FLOAT_S8X24_UINT",
		"R32_FLOAT_X8X24_TYPELESS",
		"X32_TYPELESS_G8X24_UINT",
		"R10G10B10A2_TYPELESS",
		"R10G10B10A2_UNORM",
		"R10G10B10A2_UINT",
		"R11G11B10_FLOAT",
		"R8G8B8A8_TYPELESS",
		"R8G8B8A8_UNORM",
		"R8G8B8A8_UNORM_SRGB",
		"R8G8B8A8_UINT",
		"R8G8B8A8_SNORM",
		"R8G8B8A8_SINT",
		"R16G16_TYPELESS",
		"R16G16_FLOAT",
		"R16G16_UNORM",
		"R16G16_UINT",
		"R16G16_SNORM",
		"R16G16_SINT",
		"R32_TYPELESS",
		"D32_FLOAT",
		"R32_FLOAT",
		"R32_UINT",
		"R32_SINT",
		"R24G8_TYPELESS",
		"D24_UNORM_S8_UINT",
		"R24_UNORM_X8_TYPELESS",
		"X24_TYPELESS_G8_UINT",
		"R8G8_TYPELESS",
		"R8G8_UNORM",
		"R8G8_UINT",
		"R8G8_SNORM",
		"R8G8_SINT",
		"R16_TYPELESS",
		"R16_FLOAT",
		"D16_UNORM",
		"R16_UNORM",
		"R16_UINT",
		"R16_SNORM",
		"R16_SINT",
		"R8_TYPELESS",
		"R8_UNORM",
		"R8_UINT",
		"R8_SNORM",
		"R8_SINT",
		"A8_UNORM",
		"R1_UNORM",
		"R9G9B9E5_SHAREDEXP",
		"R8G8_B8G8_UNORM",
		"G8R8_G8B8_UNORM",
		"BC1_TYPELESS",
		"BC1_UNORM",
		"BC1_UNORM_SRGB",
		"BC2_TYPELESS",
		"BC2_UNORM",
		"BC2_UNORM_SRGB",
		"BC3_TYPELESS",
		"BC3_UNORM",
		"BC3_UNORM_SRGB",
		"BC4_TYPELESS",
		"BC4_UNORM",
		"BC4_SNORM",
		"BC5_TYPELESS",
		"BC5_UNORM",
		"BC5_SNORM",
		"B5G6R5_UNORM",
		"B5G5R5A1_UNORM",
		"B8G8R8A8_UNORM",
		"B8G8R8X8_UNORM",
		"R10G10B10_XR_BIAS_A2_UNORM",
		"B8G8R8A8_TYPELESS",
		"B8G8R8A8_UNORM_SRGB",
		"B8G8R8X8_TYPELESS",
		"B8G8R8X8_UNORM_SRGB",
		"BC6H_TYPELESS",
		"BC6H_UF16",
		"BC6H_SF16",
		"BC7_TYPELESS",
		"BC7_UNORM",
		"BC7_UNORM_SRGB",
		"AYUV",
		"Y410",
		"Y416",
		"NV12",
		"P010",
		"P016",
		"420_OPAQUE",
		"YUY2",
		"Y210",
		"Y216",
		"NV11",
		"AI44",
		"IA44",
		"P8",
		"A8P8",
		"B4G4R4A4_UNORM",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"P208",
		"V208",
		"V408",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"INVALID_FORMAT",
		"SAMPLER_FEEDBACK_MIN_MIP_OPAQUE",
		"SAMPLER_FEEDBACK_MIP_REGION_USED_OPAQUE",
		"A4B4G4R4_UNORM",
	};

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

	const char* getFormatName(const DXGI_FORMAT format)
	{
		const uint32_t index = static_cast<uint32_t>(format);

		if (index >= formatTableLength)
		{
			return "INVALID_FORMAT";
		}

		return formatNameTable[index];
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
