/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2026 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#pragma once

// GeneralsX @feature Jarrod Strachan 24/12/2026 Turns the shaders of the Metal driver into GLSL for Vulkan,
// so that there is one set of shaders for macOS and Windows.

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace GeneralsX
{
namespace Graphics
{
namespace VulkanMetal
{

enum class ShaderStage { Vertex, Fragment, Compute };

struct ShaderBinding
{
	enum Kind { Buffer, WritableBuffer, Texture, Sampler, FixedSampler, AccelerationStructure };
	Kind kind = Buffer;
	uint32_t slot = 0u;    // the index in the Metal shader
	uint32_t binding = 0u; // the binding in descriptor set 0
	bool volume = false;   // a texture with depth
	bool integer = false;  // a texture of whole numbers
	// A sampler written into the shader:
	bool linear = false, mipLinear = false, repeat = false, compareLessEqual = false;
};

// What passes from the vertex to the fragment shader, in order: its place is its location.
struct ShaderVarying
{
	std::string name;
	std::string type;
	bool flat = false;
};

struct ShaderEntry
{
	std::string glsl;
	ShaderStage stage = ShaderStage::Fragment;
	std::vector<ShaderBinding> bindings;
	std::vector<ShaderVarying> varyings; // vertex shaders: what they hand on
	uint32_t groupSize = 64u;            // compute
	bool rayTracing = false;
};

class MslLibrary
{
public:
	// Reads the source. False (and error) when it holds something this does not know.
	static std::shared_ptr<MslLibrary> parse(const std::string &source, const std::map<std::string, std::string> &defines, std::string &error);
	virtual ~MslLibrary() = default;
	virtual bool hasEntry(const std::string &name) const = 0;
	// `from`: the varyings of the vertex shader that a fragment shader is used with.
	virtual bool translate(const std::string &name, const std::vector<ShaderVarying> *from, ShaderEntry &out, std::string &error) const = 0;
};

// GLSL to SPIR-V.
bool compileGlsl(const std::string &glsl, ShaderStage stage, bool rayTracing, std::vector<uint32_t> &spirv, std::string &error);

} // namespace VulkanMetal
} // namespace Graphics
} // namespace GeneralsX
