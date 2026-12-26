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

// GeneralsX @feature Jarrod Strachan 24/12/2026 GLSL to SPIR-V with glslang, while the game runs.

#include "MslTranslator.h"

#include <glslang/Public/ResourceLimits.h>
#include <glslang/Public/ShaderLang.h>
#include <glslang/SPIRV/GlslangToSpv.h>

namespace GeneralsX
{
namespace Graphics
{
namespace VulkanMetal
{

bool compileGlsl(const std::string &glsl, ShaderStage stage, bool rayTracing, std::vector<uint32_t> &spirv, std::string &error)
{
	static const bool ready = glslang::InitializeProcess();
	if (!ready)
	{
		error = "glslang did not start";
		return false;
	}
	const EShLanguage language = stage == ShaderStage::Vertex ? EShLangVertex : (stage == ShaderStage::Fragment ? EShLangFragment : EShLangCompute);
	glslang::TShader shader(language);
	const char *const text = glsl.c_str();
	shader.setStrings(&text, 1);
	shader.setEnvInput(glslang::EShSourceGlsl, language, glslang::EShClientVulkan, 100);
	shader.setEnvClient(glslang::EShClientVulkan, glslang::EShTargetVulkan_1_2);
	// (ray queries need 1.4)
	shader.setEnvTarget(glslang::EShTargetSpv, rayTracing ? glslang::EShTargetSpv_1_4 : glslang::EShTargetSpv_1_3);
	const EShMessages messages = static_cast<EShMessages>(EShMsgSpvRules | EShMsgVulkanRules);
	if (!shader.parse(GetDefaultResources(), 460, false, messages))
	{
		error = shader.getInfoLog();
		return false;
	}
	glslang::TProgram program;
	program.addShader(&shader);
	if (!program.link(messages))
	{
		error = program.getInfoLog();
		return false;
	}
	spirv.clear();
	glslang::GlslangToSpv(*program.getIntermediate(language), spirv);
	return !spirv.empty();
}

} // namespace VulkanMetal
} // namespace Graphics
} // namespace GeneralsX
