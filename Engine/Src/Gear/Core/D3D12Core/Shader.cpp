#include <Gear/Core/D3D12Core/Shader.h>

#include <Gear/Core/D3D12Core/DXCCompiler.h>

namespace Gear::Core::D3D12Core
{
	namespace
	{
		std::wstring toLowerCopy(std::wstring str)
		{
			for (wchar_t& c : str)
			{
				if (c >= L'A' && c <= L'Z')
				{
					c = static_cast<wchar_t>(c - L'A' + L'a');
				}
			}

			return str;
		}

		ShaderType parseShaderTypeFromFileName(const std::wstring& filePath)
		{
			const size_t slashIndex = filePath.find_last_of(L"\\/");

			const std::wstring fileName =
				slashIndex == std::wstring::npos ? filePath : filePath.substr(slashIndex + 1ull);

			const size_t extIndex = fileName.find_last_of(L'.');

			if (extIndex == std::wstring::npos)
			{
				THROWLOG(LOGERROR() << filePath
				                    << "文件名必须符合 name.type.hlsl 格式，type 可为 "
				                       "vs/hs/ds/gs/ps/cs/as/ms/lib");
			}

			const std::wstring stem = fileName.substr(0, extIndex);

			const size_t typeIndex = stem.find_last_of(L'.');

			if (typeIndex == std::wstring::npos || typeIndex == 0u)
			{
				THROWLOG(LOGERROR() << filePath
				                    << "文件名必须符合 name.type.hlsl 格式，type 可为 "
				                       "vs/hs/ds/gs/ps/cs/as/ms/lib");
			}

			const std::wstring rawType = stem.substr(typeIndex + 1ull);

			const std::wstring typeStr = toLowerCopy(rawType);

			if (typeStr != rawType)
			{
				LOGWARNING() << filePath
				             << (L"的类型后缀 \"" + rawType + L"\" 不是全小写，建议使用 \"." + typeStr +
				                 L".hlsl\"");
			}

			if (typeStr == L"vs")
			{
				return ShaderType::VERTEX;
			}
			else if (typeStr == L"hs")
			{
				return ShaderType::HULL;
			}
			else if (typeStr == L"ds")
			{
				return ShaderType::DOMAIN;
			}
			else if (typeStr == L"gs")
			{
				return ShaderType::GEOMETRY;
			}
			else if (typeStr == L"ps")
			{
				return ShaderType::PIXEL;
			}
			else if (typeStr == L"cs")
			{
				return ShaderType::COMPUTE;
			}
			else if (typeStr == L"as")
			{
				return ShaderType::AMPLIFICATION;
			}
			else if (typeStr == L"ms")
			{
				return ShaderType::MESH;
			}
			else if (typeStr == L"lib")
			{
				return ShaderType::LIBRARY;
			}

			THROWLOG(LOGERROR() << filePath
			                    << (L"无法识别着色器类型后缀 \"" + rawType +
			                        L"\"，type 可为 vs/hs/ds/gs/ps/cs/as/ms/lib"));
		}
	}

	ShaderPtr Shader::create(const uint8_t* const bytes, const size_t byteSize)
	{
		return makeUnique<Shader>(bytes, byteSize);
	}

	ShaderPtr Shader::create(const std::wstring& filePath)
	{
		const std::wstring rawExtension = Utils::File::getExtension(filePath);

		const std::wstring extension = toLowerCopy(rawExtension);

		if (extension != rawExtension)
		{
			LOGWARNING() << filePath
			             << (L"的扩展名 \"." + rawExtension + L"\" 不是全小写，建议使用 \"." +
			                 extension + L"\"");
		}

		if (extension == L"cso")
		{
			return makeUnique<Shader>(Utils::File::CompiledShaderPath(filePath));
		}

		if (extension == L"hlsl")
		{
			const ShaderType type = parseShaderTypeFromFileName(filePath);

			return makeUnique<Shader>(Utils::File::ShaderPath(filePath), type);
		}

		THROWLOG(LOGERROR() << filePath << "的扩展名必须为 .cso 或 .hlsl");
	}

	Shader::Shader(const uint8_t* const bytes, const size_t byteSize)
	{
		shaderBlob = DXCCompiler::load(bytes, byteSize);

		shaderReflection = DXCCompiler::getReflectionBlob(shaderBlob);
	}

	Shader::Shader(const Utils::File::CompiledShaderPath& filePath)
	{
		if (!filePath.exist())
		{
			THROWLOG(LOGERROR() << filePath << "指定路径下未找到文件");
		}

		if (toLowerCopy(filePath.extension()) == L"cso")
		{
			shaderBlob = DXCCompiler::read(filePath);

			LOGSUCCESS() << "读取" << filePath;
		}
		else
		{
			THROWLOG(LOGERROR() << "文件的扩展名必须为.cso");
		}

		shaderReflection = DXCCompiler::getReflectionBlob(shaderBlob);
	}

	Shader::Shader(const Utils::File::ShaderPath& filePath, const ShaderType type)
	{
		if (!filePath.exist())
		{
			THROWLOG(LOGERROR() << filePath << "指定路径下未找到文件");
		}

		if (toLowerCopy(filePath.extension()) == L"hlsl")
		{
			shaderBlob = DXCCompiler::compile(filePath, type);

			LOGSUCCESS() << "编译" << filePath;
		}
		else
		{
			THROWLOG(LOGERROR() << "文件的扩展名必须为.hlsl");
		}

		shaderReflection = DXCCompiler::getReflectionBlob(shaderBlob);
	}

	D3D12_SHADER_BYTECODE Shader::getByteCode() const
	{
		return D3D12_SHADER_BYTECODE{ shaderBlob->GetBufferPointer(), shaderBlob->GetBufferSize() };
	}

	ComPtr<ID3D12ShaderReflection> Shader::getReflection() const
	{
		return shaderReflection;
	}
}
