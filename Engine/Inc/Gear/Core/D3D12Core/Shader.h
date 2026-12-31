#pragma once

#ifndef _GEAR_CORE_D3D12CORE_SHADER_H_
#define _GEAR_CORE_D3D12CORE_SHADER_H_

#include <Gear/Core/GraphicsDevice.h>

#include <Gear/Utils/File.h>

#include "ShaderType.h"

#include <dxccompiler/dxcapi.h>

#include <directx/d3d12shader.h>

namespace Gear::Core::D3D12Core
{
	CREATESAFETYPE(Shader);

	class Shader
	{
	public:

		Shader() = delete;

		Shader(const Shader&) = delete;

		void operator=(const Shader&) = delete;

		static ShaderPtr create(const uint8_t* const bytes, const size_t byteSize);

		//根据文件扩展名创建着色器：
		//.cso  从 Assets/Shaders/CompiledShaders/ 读取已编译字节码
		//.hlsl 从 Assets/Shaders/ 读取源码，并按 name.type.hlsl 文件名推导类型后编译
		static ShaderPtr create(const std::wstring& filePath);

		//bytes
		//注意：字节的生命周期必须大于等于着色器的生命周期
		Shader(const uint8_t* const bytes, const size_t byteSize);

		//cso
		Shader(const Utils::File::CompiledShaderPath& filePath);

		//hlsl
		Shader(const Utils::File::ShaderPath& filePath, const ShaderType type);

		D3D12_SHADER_BYTECODE getByteCode() const;

		ComPtr<ID3D12ShaderReflection> getReflection() const;

	private:

		ComPtr<IDxcBlob> shaderBlob;

		ComPtr<ID3D12ShaderReflection> shaderReflection;
	};
}

#endif // !_GEAR_CORE_D3D12CORE_SHADER_H_
