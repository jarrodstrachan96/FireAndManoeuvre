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

// GeneralsX @feature Jarrod Strachan 24/12/2026 The shaders of the Metal driver, as GLSL for Vulkan.
//
// This is no full compiler: it knows the part of the language that our shaders use, and says so when it meets
// something else. Functions that are given textures, samplers or buffers are written out once for each set they are
// called with, because GLSL cannot pass those on.

#include "MslTranslator.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <set>
#include <stdexcept>

namespace GeneralsX
{
namespace Graphics
{
namespace VulkanMetal
{
namespace
{

struct Token
{
	enum Kind { Name, Number, Mark } kind = Mark;
	std::string text;
	bool is(const char *s) const { return text == s; }
};
using Tokens = std::vector<Token>;

[[noreturn]] void fail(const std::string &what) { throw std::runtime_error(what); }

// ---------------------------------------------------------------------------
// Reading
// ---------------------------------------------------------------------------

Tokens tokenize(const std::string &s)
{
	static const char *const kMarks[] = { "<<=", ">>=", "...", "::", "[[", "]]", "->", "++", "--", "<<", ">>", "<=", ">=", "==", "!=", "&&", "||",
		"+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=" };
	Tokens out;
	size_t i = 0;
	while (i < s.size())
	{
		const char c = s[i];
		if (std::isspace(static_cast<unsigned char>(c)))
		{
			++i;
			continue;
		}
		Token t;
		const size_t from = i;
		if (std::isalpha(static_cast<unsigned char>(c)) || c == '_')
		{
			while (i < s.size() && (std::isalnum(static_cast<unsigned char>(s[i])) || s[i] == '_')) ++i;
			t.kind = Token::Name;
			t.text = s.substr(from, i - from);
		}
		else if (std::isdigit(static_cast<unsigned char>(c)) || (c == '.' && i + 1 < s.size() && std::isdigit(static_cast<unsigned char>(s[i + 1]))))
		{
			const bool hex = c == '0' && i + 1 < s.size() && (s[i + 1] == 'x' || s[i + 1] == 'X');
			while (i < s.size() && (std::isalnum(static_cast<unsigned char>(s[i])) || s[i] == '.' ||
				(!hex && (s[i] == '+' || s[i] == '-') && (s[i - 1] == 'e' || s[i - 1] == 'E')))) ++i;
			t.kind = Token::Number;
			t.text = s.substr(from, i - from);
			if (!hex && (t.text.back() == 'h' || t.text.back() == 'H')) t.text.pop_back();
		}
		else
		{
			for (const char *m : kMarks)
			{
				if (s.compare(i, std::strlen(m), m) == 0)
				{
					t.text = m;
					break;
				}
			}
			// `a[b[i]]` ends in two brackets, not in the end of an attribute.
			if (t.text == "[[" || t.text == "]]")
			{
				int open = 0;
				if (t.text == "]]")
				{
					for (size_t k = out.size(); k-- > 0u;)
					{
						if (out[k].is("[[")) { open = 1; break; }
						if (out[k].is(";") || out[k].is("{") || out[k].is("]]") || out[k].is("[")) break;
					}
				}
				else
				{
					open = 1;
				}
				if (!open) t.text = "]";
			}
			if (t.text.empty()) t.text = std::string(1, c);
			i += t.text.size();
		}
		out.push_back(t);
	}
	return out;
}

std::string withoutComments(const std::string &s)
{
	std::string out;
	for (size_t i = 0; i < s.size();)
	{
		if (s.compare(i, 2, "//") == 0)
		{
			while (i < s.size() && s[i] != '\n') ++i;
		}
		else if (s.compare(i, 2, "/*") == 0)
		{
			const size_t end = s.find("*/", i + 2);
			for (; i < s.size() && i < end + 2; ++i)
				if (s[i] == '\n') out += '\n';
		}
		else
		{
			out += s[i++];
		}
	}
	return out;
}

// #if with a name, a number, ! and defined(); #define with a plain value.
std::string preprocess(const std::string &source, std::map<std::string, std::string> defines)
{
	std::string out;
	struct Level { bool on, taken; };
	std::vector<Level> levels;
	size_t at = 0;
	const std::string s = withoutComments(source);
	const auto active = [&]() { return std::all_of(levels.begin(), levels.end(), [](const Level &l) { return l.on; }); };
	const auto truth = [&](std::string e)
	{
		Tokens t = tokenize(e);
		bool no = false;
		size_t i = 0;
		while (i < t.size() && t[i].is("!")) { no = !no; ++i; }
		bool value = false;
		if (i < t.size() && t[i].is("defined"))
		{
			++i;
			if (i < t.size() && t[i].is("(")) ++i;
			value = i < t.size() && defines.count(t[i].text) != 0u;
			i += (i + 1 < t.size() && t[i + 1].is(")")) ? 2 : 1;
		}
		else if (i < t.size())
		{
			const auto it = defines.find(t[i].text);
			const std::string v = (it != defines.end()) ? it->second : t[i].text;
			value = !v.empty() && std::isdigit(static_cast<unsigned char>(v[0])) && std::stoi(v) != 0;
			++i;
		}
		if (i != t.size()) fail("#if " + e);
		return value != no;
	};
	while (at < s.size())
	{
		size_t end = s.find('\n', at);
		if (end == std::string::npos) end = s.size();
		const std::string line = s.substr(at, end - at);
		at = end + 1;
		const size_t first = line.find_first_not_of(" \t\r");
		if (first == std::string::npos || line[first] != '#')
		{
			if (active()) out += line;
			out += '\n';
			continue;
		}
		out += '\n';
		size_t p = line.find_first_not_of(" \t", first + 1);
		size_t q = p;
		while (q < line.size() && std::isalpha(static_cast<unsigned char>(line[q]))) ++q;
		const std::string word = line.substr(p, q - p);
		std::string rest = line.substr(q);
		while (!rest.empty() && std::isspace(static_cast<unsigned char>(rest.front()))) rest.erase(rest.begin());
		while (!rest.empty() && std::isspace(static_cast<unsigned char>(rest.back()))) rest.pop_back();
		if (word == "if" || word == "ifdef" || word == "ifndef")
		{
			const bool on = active() && (word == "if" ? truth(rest) : ((defines.count(rest) != 0u) == (word == "ifdef")));
			levels.push_back({ on, on });
		}
		else if (word == "else" || word == "elif")
		{
			if (levels.empty()) fail("#else without #if");
			Level &l = levels.back();
			l.on = !l.taken && (word == "else" || truth(rest));
			l.taken = l.taken || l.on;
		}
		else if (word == "endif")
		{
			if (levels.empty()) fail("#endif without #if");
			levels.pop_back();
		}
		else if (word == "define" && active())
		{
			const size_t gap = rest.find_first_of(" \t(");
			if (gap != std::string::npos && rest[gap] == '(') fail("#define with arguments: " + rest);
			defines[rest.substr(0, gap)] = gap == std::string::npos ? std::string() : rest.substr(gap + 1);
		}
		else if (word != "include" && word != "define" && word != "pragma")
		{
			fail("#" + word);
		}
	}
	if (!levels.empty()) fail("#if without #endif");
	return out;
}

// ---------------------------------------------------------------------------
// What the source holds
// ---------------------------------------------------------------------------

struct Attribute
{
	std::string name;
	uint32_t index = 0u;
};

struct Declared
{
	std::string type;     // without address space
	std::string space;    // thread, constant, device
	std::string element;  // of a texture
	std::string name;
	std::string array;    // [n], as written
	std::vector<Attribute> attributes;
	bool isConst = false, reference = false, pointer = false;
	const Attribute *find(const char *what) const
	{
		for (const Attribute &a : attributes)
			if (a.name == what) return &a;
		return nullptr;
	}
	bool isTexture() const { return type.compare(0, 7, "texture") == 0 || type.compare(0, 5, "depth") == 0; }
	bool isResource() const
	{
		return isTexture() || type == "sampler" || type == "instance_acceleration_structure" || ((space == "constant" || space == "device") && (reference || pointer));
	}
};

struct Struct
{
	std::string name;
	std::vector<Declared> fields;
};

struct Function
{
	std::string name, result, kind;
	std::vector<Declared> params;
	Tokens body; // with its braces
};

struct Constant
{
	Declared what;
	Tokens value;
};

size_t closing(const Tokens &t, size_t open)
{
	int depth = 0;
	for (size_t i = open; i < t.size(); ++i)
	{
		if (t[i].is("(") || t[i].is("[") || t[i].is("{") || t[i].is("[[")) ++depth;
		if (t[i].is(")") || t[i].is("]") || t[i].is("}") || t[i].is("]]"))
		{
			if (--depth == 0) return i;
		}
	}
	fail("a bracket is not closed: " + (open < t.size() ? t[open].text : std::string()));
}

// Splits at commas that are not inside brackets.
std::vector<Tokens> splitArguments(const Tokens &t, size_t from, size_t to)
{
	std::vector<Tokens> out;
	if (from >= to) return out;
	Tokens one;
	for (size_t i = from; i < to; ++i)
	{
		if (t[i].is("(") || t[i].is("[") || t[i].is("{"))
		{
			const size_t end = closing(t, i);
			one.insert(one.end(), t.begin() + i, t.begin() + end + 1);
			i = end;
		}
		else if (t[i].is(","))
		{
			out.push_back(one);
			one.clear();
		}
		else
		{
			one.push_back(t[i]);
		}
	}
	out.push_back(one);
	return out;
}

std::vector<Attribute> readAttributes(const Tokens &t, size_t &i)
{
	std::vector<Attribute> out;
	while (i < t.size() && t[i].is("[["))
	{
		const size_t end = closing(t, i);
		Attribute a;
		a.name = t[i + 1].text;
		if (i + 3 < end && t[i + 2].is("(") && t[i + 3].kind == Token::Number) a.index = static_cast<uint32_t>(std::stoul(t[i + 3].text));
		out.push_back(a);
		i = end + 1;
	}
	return out;
}

// space const type<element> & * name [[attributes]] [n]
Declared readDeclared(const Tokens &t, size_t i = 0)
{
	Declared d;
	for (; i < t.size(); ++i)
	{
		if (t[i].is("const")) d.isConst = true;
		else if (t[i].is("thread") || t[i].is("constant") || t[i].is("device") || t[i].is("threadgroup")) d.space = t[i].text;
		else break;
	}
	if (i >= t.size() || t[i].kind != Token::Name) fail("expected a type");
	d.type = t[i++].text;
	if (i < t.size() && t[i].is("<"))
	{
		while (i < t.size() && !t[i].is(">"))
		{
			++i;
			if (t[i].kind == Token::Name && d.element.empty()) d.element = t[i].text;
		}
		++i;
	}
	for (; i < t.size(); ++i)
	{
		if (t[i].is("const")) d.isConst = true;
		else if (t[i].is("&")) d.reference = true;
		else if (t[i].is("*")) d.pointer = true;
		else break;
	}
	if (i < t.size() && t[i].kind == Token::Name) d.name = t[i++].text;
	while (i < t.size() && (t[i].is("[[") || t[i].is("[")))
	{
		if (t[i].is("[["))
		{
			for (const Attribute &a : readAttributes(t, i)) d.attributes.push_back(a);
		}
		else
		{
			const size_t end = closing(t, i);
			for (; i <= end; ++i) d.array += t[i].text;
		}
	}
	if (i != t.size()) fail("cannot read the declaration of " + d.name + " at " + t[i].text);
	return d;
}

const std::map<std::string, std::string> &typeNames()
{
	static const std::map<std::string, std::string> names = []()
	{
		std::map<std::string, std::string> m;
		const char *const scalars[][2] = { { "float", "vec" }, { "half", "vec" }, { "int", "ivec" }, { "uint", "uvec" }, { "bool", "bvec" },
			{ "packed_float", "vec" }, { "packed_int", "ivec" }, { "packed_uint", "uvec" } };
		for (const auto &s : scalars)
			for (int n = 2; n <= 4; ++n) m[s[0] + std::to_string(n)] = s[1] + std::to_string(n);
		m["half"] = "float";
		for (int c = 2; c <= 4; ++c)
			for (int r = 2; r <= 4; ++r)
				m["float" + std::to_string(c) + "x" + std::to_string(r)] = c == r ? "mat" + std::to_string(c) : "mat" + std::to_string(c) + "x" + std::to_string(r);
		return m;
	}();
	return names;
}

std::string typeName(const std::string &t)
{
	const auto it = typeNames().find(t);
	return it != typeNames().end() ? it->second : t;
}

// Names that mean something else, or nothing yet, in GLSL.
std::string safeName(const std::string &n)
{
	static const std::set<std::string> taken = { "in", "out", "inout", "input", "output", "sample", "flat", "smooth", "common", "filter", "active", "patch",
		"buffer", "shared", "half", "fixed", "partition", "superp", "noise", "volatile", "coherent", "layout", "attribute", "varying", "uniform", "precision",
		"texture", "invariant", "centroid", "resource", "union", "enum", "interface", "external", "cast", "using", "namespace", "packed", "sampler2D", "image2D",
		"lowp", "mediump", "highp", "subroutine", "unsigned", "long", "short", "template", "this", "asm", "class", "typedef", "public", "static", "extern", "goto",
		"mod", "main", "restrict", "readonly", "writeonly", "precise" };
	return taken.count(n) ? n + "_" : n;
}

const std::map<std::string, std::string> &builtinNames()
{
	static const std::map<std::string, std::string> names = {
		{ "saturate", "famSaturate" }, { "fmod", "famFmod" }, { "rint", "roundEven" }, { "atan2", "atan" }, { "dfdx", "dFdx" }, { "dfdy", "dFdy" },
		{ "ctz", "famCtz" }, { "popcount", "bitCount" }, { "rsqrt", "inversesqrt" }, { "log10", "famLog10" }, { "powr", "famPow" }, { "pow", "famPow" }, { "sample", "sample_" },
		{ "distance_squared", "famDistanceSquared" }, { "length_squared", "famLengthSquared" }, { "mad", "fma" } };
	return names;
}

struct Layout { size_t size, align; };

// ---------------------------------------------------------------------------

class Library final : public MslLibrary
{
public:
	std::vector<Struct> structs;
	std::vector<Constant> constants;
	std::vector<Function> functions;

	void read(const Tokens &t)
	{
		size_t i = 0;
		while (i < t.size())
		{
			if (t[i].is(";"))
			{
				++i;
			}
			else if (t[i].is("using"))
			{
				while (!t[i].is(";")) ++i;
			}
			else if (t[i].is("struct"))
			{
				Struct s;
				s.name = t[i + 1].text;
				const size_t open = i + 2;
				if (!t[open].is("{")) fail("struct " + s.name);
				const size_t end = closing(t, open);
				for (size_t k = open + 1; k < end;)
				{
					Tokens one;
					while (!t[k].is(";"))
					{
						one.push_back(t[k++]);
						if (k >= end) fail("struct " + s.name);
					}
					++k;
					// `float a, b;`
					const std::vector<Tokens> parts = splitArguments(one, 0, one.size());
					Declared first = readDeclared(parts[0]);
					s.fields.push_back(first);
					for (size_t p = 1; p < parts.size(); ++p)
					{
						Tokens again;
						again.push_back({ Token::Name, first.type });
						again.insert(again.end(), parts[p].begin(), parts[p].end());
						s.fields.push_back(readDeclared(again));
					}
				}
				structs.push_back(s);
				i = end + 1;
			}
			else
			{
				size_t k = i;
				Tokens head;
				while (k < t.size() && !t[k].is("(") && !t[k].is("=") && !t[k].is(";"))
				{
					if (t[k].is("[["))
					{
						k = closing(t, k) + 1; // [[early_fragment_tests]], [[max_total_threads...]]
						continue;
					}
					if (!t[k].is("static") && !t[k].is("inline")) head.push_back(t[k]);
					++k;
				}
				if (k >= t.size()) fail("cannot read the end of the source");
				if (t[k].is("="))
				{
					Constant c;
					c.what = readDeclared(head);
					for (++k; !t[k].is(";"); ++k) c.value.push_back(t[k]);
					constants.push_back(c);
					i = k + 1;
					continue;
				}
				if (!t[k].is("(")) fail("cannot read " + (head.empty() ? t[i].text : head.back().text));
				Function f;
				size_t h = 0;
				if (head[0].is("vertex") || head[0].is("fragment") || head[0].is("kernel")) f.kind = head[h++].text;
				if (h + 2 != head.size()) fail("cannot read the function " + head.back().text);
				f.result = head[h].text;
				f.name = head[h + 1].text;
				const size_t end = closing(t, k);
				for (const Tokens &p : splitArguments(t, k + 1, end)) f.params.push_back(readDeclared(p));
				i = end + 1;
				if (t[i].is(";")) continue; // only announced
				if (!t[i].is("{")) fail("the function " + f.name + " has no body");
				const size_t last = closing(t, i);
				f.body.assign(t.begin() + i, t.begin() + last + 1);
				functions.push_back(f);
				i = last + 1;
			}
		}
	}

	bool hasEntry(const std::string &name) const override { return entry(name) != nullptr; }

	const Function *entry(const std::string &name) const
	{
		for (const Function &f : functions)
			if (f.name == name && !f.kind.empty()) return &f;
		return nullptr;
	}
	const Struct *findStruct(const std::string &name) const
	{
		for (const Struct &s : structs)
			if (s.name == name) return &s;
		return nullptr;
	}

	bool translate(const std::string &name, const std::vector<ShaderVarying> *from, ShaderEntry &out, std::string &error) const override;
};

// ---------------------------------------------------------------------------
// Writing
// ---------------------------------------------------------------------------

struct Bound
{
	enum Kind { Nothing, Whole, List, Texture, Sampler, Accel, Alias, Tracer } kind = Nothing;
	std::string text;
	std::string type;    // of a texture: 2D, 3D
	std::string element; // float, uint
	bool depth = false;
	bool anyHit = false; // Tracer
};
using Scope = std::map<std::string, Bound>;

class Writer
{
public:
	Writer(const Library &l, const Function &e, ShaderEntry &o) : lib(l), entry(e), out(o) {}

	void run(const std::vector<ShaderVarying> *from);

private:
	const Library &lib;
	const Function &entry;
	ShaderEntry &out;
	std::string code;                       // finished functions
	std::set<std::string> written;          // functions (with their resources) done or under way
	std::set<std::string> usedStructs, usedConstants, bufferStructs;
	std::vector<Scope> scopes;
	std::string globals;
	uint32_t base = 0u;
	uint32_t fixedSamplers = 0u;
	bool usesRays = false;

	Bound find(const std::string &n) const
	{
		for (size_t i = scopes.size(); i-- > 0u;)
		{
			const auto it = scopes[i].find(n);
			if (it != scopes[i].end()) return it->second;
		}
		return {};
	}

	void useType(const std::string &t)
	{
		const Struct *s = lib.findStruct(t);
		if (s && usedStructs.insert(t).second)
			for (const Declared &f : s->fields) useType(f.type);
	}
	void useBufferType(const std::string &t)
	{
		const Struct *s = lib.findStruct(t);
		if (s && bufferStructs.insert(t).second)
			for (const Declared &f : s->fields) useBufferType(f.type);
	}

	static std::string join(const std::vector<std::string> &v)
	{
		std::string s;
		for (const std::string &x : v) s += (s.empty() ? "" : ", ") + x;
		return s;
	}

	// Comparisons of vectors, which GLSL writes as functions.
	std::string comparison(const Tokens &t)
	{
		static const std::map<std::string, std::string> ops = { { "==", "famEQ" }, { "!=", "famNE" }, { "<", "famLT" }, { ">", "famGT" }, { "<=", "famLE" }, { ">=", "famGE" } };
		for (size_t i = 0; i < t.size(); ++i)
		{
			if (t[i].is("(") || t[i].is("["))
			{
				i = closing(t, i);
				continue;
			}
			const auto it = ops.find(t[i].text);
			if (it != ops.end())
				return it->second + "(" + write(Tokens(t.begin(), t.begin() + i)) + ", " + write(Tokens(t.begin() + i + 1, t.end())) + ")";
		}
		return write(t);
	}

	std::string textureCall(const Bound &tex, const std::string &method, const std::vector<Tokens> &args)
	{
		const std::string dim = tex.type;
		const std::string prefix = tex.element == "uint" ? "u" : (tex.element == "int" ? "i" : "");
		if (method == "get_width") return "uint(textureSize(" + tex.text + ", 0).x)";
		if (method == "get_height") return "uint(textureSize(" + tex.text + ", 0).y)";
		if (method == "get_num_mip_levels") return "uint(textureQueryLevels(" + tex.text + "))";
		if (method == "read")
		{
			const std::string r = "texelFetch(" + tex.text + ", " + (dim == "3D" ? "ivec3(" : "ivec2(") + write(args.at(0)) + "), " +
				(args.size() > 1u ? "int(" + write(args[1]) + ")" : "0") + ")";
			return tex.depth ? r + ".x" : r;
		}
		if (method == "sample_compare")
			return "textureLod(sampler2DShadow(" + tex.text + ", " + write(args.at(0)) + "), vec3(" + write(args.at(1)) + ", " + write(args.at(2)) + "), 0.0)";
		if (method != "sample") fail("texture method " + method);
		const std::string both = prefix + "sampler" + dim + "(" + tex.text + ", " + write(args.at(0)) + ")";
		std::string how = out.stage == ShaderStage::Fragment ? "texture" : "textureLod", more = out.stage == ShaderStage::Fragment ? "" : ", 0.0";
		if (args.size() > 2u)
		{
			const Tokens &a = args[2];
			const bool lod = a[0].is("level"), bias = a[0].is("bias");
			if ((!lod && !bias) || args.size() > 3u) fail("sample() with " + a[0].text);
			how = lod ? "textureLod" : "texture";
			more = ", " + write(Tokens(a.begin() + 2, a.end() - 1));
		}
		const std::string r = how + "(" + both + ", " + write(args.at(1)) + more + ")";
		return tex.depth ? r + ".x" : r;
	}

	// Calls one of the source's own functions, and has it written if it was not yet.
	std::string call(const std::string &name, const std::vector<Tokens> &args)
	{
		std::vector<const Function *> same;
		for (const Function &f : lib.functions)
			if (f.name == name && f.params.size() == args.size() && f.kind.empty()) same.push_back(&f);
		if (same.empty()) fail("no function " + name + " with " + std::to_string(args.size()) + " arguments");
		const Function &f = *same[0];
		std::string tag;
		std::vector<std::string> values;
		std::vector<Bound> given(args.size());
		for (size_t i = 0; i < args.size(); ++i)
		{
			if (f.params[i].isResource() && args[i].size() == 1u) given[i] = find(args[i][0].text);
			const bool resource = given[i].kind != Bound::Nothing && given[i].kind != Bound::Alias;
			if (f.params[i].isResource() && !resource)
			{
				if (f.params[i].isTexture() || f.params[i].pointer || f.params[i].type == "sampler") fail("cannot follow argument " + std::to_string(i + 1) + " of " + name);
				given[i] = {}; // part of a buffer: by value
			}
			if (given[i].kind != Bound::Nothing) tag += "_" + given[i].text;
			else values.push_back(write(args[i]));
		}
		tag.erase(std::remove_if(tag.begin(), tag.end(), [](char c) { return !std::isalnum(static_cast<unsigned char>(c)) && c != '_'; }), tag.end());
		// (GLSL keeps names with two underscores in a row for itself)
		std::string full = "u_" + name + tag;
		for (size_t p; (p = full.find("__")) != std::string::npos;) full.erase(p, 1);
		if (written.insert(full + "/" + std::to_string(args.size())).second)
			for (const Function *o : same) writeFunction(*o, full, given);
		return full + "(" + join(values) + ")";
	}

	void writeFunction(const Function &f, const std::string &name, const std::vector<Bound> &given)
	{
		const std::vector<Scope> before = std::move(scopes);
		scopes.clear();
		scopes.push_back({});
		std::vector<std::string> params;
		for (size_t i = 0; i < f.params.size(); ++i)
		{
			const Declared &p = f.params[i];
			if (i < given.size() && given[i].kind != Bound::Nothing)
			{
				scopes.back()[p.name] = given[i];
				continue;
			}
			useType(p.type);
			scopes.back()[p.name] = {}; // hides what else has this name
			const char *way = (p.reference && p.space == "thread" && !p.isConst) ? "inout " : "";
			params.push_back(way + typeName(p.type) + " " + safeName(p.name) + p.array);
		}
		useType(f.result);
		const std::string body = write(f.body);
		code += typeName(f.result) + " " + name + "(" + join(params) + ")\n" + body + "\n\n";
		scopes = before;
	}

	std::string fixedSampler(const Tokens &t, size_t from, size_t to)
	{
		ShaderBinding b;
		b.kind = ShaderBinding::FixedSampler;
		for (size_t i = from; i + 2 < to + 1u && i < to; ++i)
		{
			const std::string w = t[i].text, v = (i + 2 < t.size() && t[i + 1].is("::")) ? t[i + 2].text : std::string();
			if (w == "filter") b.linear = v == "linear";
			if (w == "mip_filter") b.mipLinear = v == "linear";
			if (w == "address") b.repeat = v == "repeat";
			if (w == "compare_func") b.compareLessEqual = v == "less_equal";
		}
		for (const ShaderBinding &o : out.bindings)
			if (o.kind == b.kind && o.linear == b.linear && o.mipLinear == b.mipLinear && o.repeat == b.repeat && o.compareLessEqual == b.compareLessEqual)
				return "fixedSampler" + std::to_string(o.slot);
		b.slot = fixedSamplers++;
		b.binding = base + 50u + b.slot;
		out.bindings.push_back(b);
		const std::string name = "fixedSampler" + std::to_string(b.slot);
		globals += "layout(set = 0, binding = " + std::to_string(b.binding) + ") uniform sampler" + (b.compareLessEqual ? "Shadow " : " ") + name + ";\n";
		return name;
	}

	std::string write(const Tokens &t)
	{
		std::string s;
		const auto put = [&s](const std::string &x)
		{
			if (!s.empty() && !x.empty())
			{
				const char a = s.back(), b = x.front();
				const bool word = (std::isalnum(static_cast<unsigned char>(a)) || a == '_') && (std::isalnum(static_cast<unsigned char>(b)) || b == '_');
				if (word || (std::strchr("+-*/<>=!&|%^?:,", a) && b != '\n') || std::strchr("+-*/<>=!&|%^?:{", b)) s += ' ';
			}
			s += x;
		};
		for (size_t i = 0; i < t.size(); ++i)
		{
			const Token &k = t[i];
			const bool member = i > 0 && t[i - 1].is(".");
			if (k.kind == Token::Mark)
			{
				if (k.is("{"))
				{
					scopes.push_back({});
					put("{");
					if (i > 0 && !t[i - 1].is("=")) s += '\n';
				}
				else if (k.is("}"))
				{
					if (scopes.size() > 1u) scopes.pop_back();
					put("}");
					if (i + 1 < t.size() && !t[i + 1].is(";") && !t[i + 1].is(",") && !t[i + 1].is("}")) s += '\n';
				}
				else if (k.is(";"))
				{
					s += ";\n";
				}
				else if (k.is("(") && i + 3 < t.size() && t[i + 1].is("void") && t[i + 2].is(")"))
				{
					while (!t[i].is(";")) ++i; // (void)unused;
				}
				else if (k.is("::"))
				{
					fail("::" + t[i + 1].text);
				}
				else
				{
					put(k.text);
				}
				continue;
			}
			if (k.kind == Token::Number)
			{
				put(k.text);
				continue;
			}
			if (member)
			{
				s += safeName(k.text);
				continue;
			}
			// Namespaces and the constants of ray tracing
			if (i + 2 < t.size() && t[i + 1].is("::"))
			{
				if (k.is("intersection_type"))
				{
					put(t[i + 2].is("none") ? "0" : "1");
					i += 2;
				}
				else if (k.is("fast") || k.is("precise") || k.is("metal"))
				{
					++i;
				}
				else
				{
					fail(k.text + "::" + t[i + 2].text);
				}
				continue;
			}
			if (k.is("constexpr") && t[i + 1].is("sampler"))
			{
				const std::string name = t[i + 2].text;
				const size_t end = closing(t, i + 3);
				Bound b;
				b.kind = Bound::Sampler;
				b.text = fixedSampler(t, i + 4, end);
				scopes.back()[name] = b;
				i = end + 1; // (and the semicolon)
				continue;
			}
			if (k.is("intersector"))
			{
				while (!t[i].is(">")) ++i;
				Bound b;
				b.kind = Bound::Tracer;
				b.text = t[i + 1].text;
				scopes.back()[t[i + 1].text] = b;
				i += 2;
				usesRays = true;
				continue;
			}
			// A reference to part of a buffer: written out wherever it is used.
			if ((k.is("constant") || (k.is("const") && t[i + 1].is("constant"))) && !member)
			{
				size_t j = i, eq = i;
				while (eq < t.size() && !t[eq].is("=") && !t[eq].is(";")) ++eq;
				const Declared d = readDeclared(Tokens(t.begin() + j, t.begin() + eq));
				if (!d.reference || !t[eq].is("=")) fail("constant " + d.name + " inside a function");
				size_t end = eq;
				while (!t[end].is(";")) ++end;
				Bound b;
				b.kind = Bound::Alias;
				b.text = write(Tokens(t.begin() + eq + 1, t.begin() + end));
				useType(d.type);
				scopes.back()[d.name] = b;
				i = end;
				continue;
			}
			if (k.is("thread"))
			{
				fail("a reference inside a function");
			}
			if (k.is("static") || k.is("inline")) continue;
			if (k.is("auto"))
			{
				put("FamHit"); // (the only thing it is used for)
				continue;
			}
			if (k.is("ray") && i + 1 < t.size() && (t[i + 1].kind == Token::Name || t[i + 1].is("(")) && find("ray").kind == Bound::Nothing)
			{
				if (t[i + 1].kind == Token::Name)
				{
					const size_t end = closing(t, i + 2);
					put("FamRay " + t[i + 1].text + " = FamRay(" + write(Tokens(t.begin() + i + 3, t.begin() + end)) + ")");
					i = end;
				}
				else
				{
					put("FamRay");
				}
				continue;
			}
			if (k.is("as_type"))
			{
				const std::string to = t[i + 2].text;
				put(to[0] == 'f' ? "uintBitsToFloat" : (to[0] == 'u' ? "floatBitsToUint" : "floatBitsToInt"));
				i += 3;
				continue;
			}
			const bool called = i + 1 < t.size() && t[i + 1].is("(");
			if (k.is("discard_fragment") && called)
			{
				put("discard");
				i += 2;
				continue;
			}
			const Bound b = find(k.text);
			if (b.kind == Bound::Tracer)
			{
				const std::string method = t[i + 2].text;
				const size_t end = closing(t, i + 3);
				if (method == "intersect")
				{
					const std::vector<Tokens> args = splitArguments(t, i + 4, end);
					put("famTrace(" + write(args.at(1)) + ", " + write(args.at(0)) + ", " + (args.size() > 2u ? "uint(" + write(args[2]) + ")" : "0xffu") + ", " +
						(b.anyHit ? "true" : "false") + ")");
					i = end;
				}
				else
				{
					if (method == "accept_any_intersection")
					{
						for (size_t l = scopes.size(); l-- > 0u;)
						{
							const auto it = scopes[l].find(k.text);
							if (it != scopes[l].end()) { it->second.anyHit = t[i + 4].is("true"); break; }
						}
					}
					i = end + 1; // (and the semicolon)
				}
				continue;
			}
			if (b.kind == Bound::Texture && i + 3 < t.size() && t[i + 1].is("."))
			{
				const size_t end = closing(t, i + 3);
				put(textureCall(b, t[i + 2].text, splitArguments(t, i + 4, end)));
				i = end;
				continue;
			}
			if (b.kind != Bound::Nothing)
			{
				put(b.text);
				continue;
			}
			if (k.is("is_null_texture") && called)
			{
				const Bound tex = find(t[i + 2].text);
				if (tex.kind != Bound::Texture) fail("is_null_texture");
				put(std::string("((famMissing.") + (out.stage == ShaderStage::Fragment ? "fragment" : "vertex") + "Textures & (1u << " + tex.text.substr(1) + ")) != 0u)");
				i += 3;
				continue;
			}
			if (called)
			{
				const size_t end = closing(t, i + 1);
				const bool local = isLocal(k.text);
				if (!local && (k.is("any") || k.is("all")))
				{
					put(k.text + "(" + comparison(Tokens(t.begin() + i + 2, t.begin() + end)) + ")");
					i = end;
					continue;
				}
				if (!local && k.is("select"))
				{
					const std::vector<Tokens> args = splitArguments(t, i + 2, end);
					put("mix(" + write(args.at(0)) + ", " + write(args.at(1)) + ", " + comparison(args.at(2)) + ")");
					i = end;
					continue;
				}
				bool own = false;
				for (const Function &f : lib.functions) own = own || (f.name == k.text && f.kind.empty());
				if (own)
				{
					put(call(k.text, splitArguments(t, i + 2, end)));
					i = end;
					continue;
				}
				const auto it = builtinNames().find(k.text);
				if (it != builtinNames().end())
				{
					put(it->second);
					continue;
				}
			}
			if (lib.findStruct(k.text)) useType(k.text);
			for (const Constant &c : lib.constants)
				if (c.what.name == k.text) useConstant(c);
			// A new variable hides a buffer, texture or reference with the same name.
			if (i > 0 && t[i - 1].kind == Token::Name && !t[i - 1].is("return") && !t[i - 1].is("else") && !t[i - 1].is("case")) scopes.back()[k.text] = {};
			const std::string type = typeName(k.text);
			put(type != k.text ? type : safeName(k.text));
		}
		return s;
	}

	bool isLocal(const std::string &n) const
	{
		for (size_t i = scopes.size(); i-- > 0u;)
			if (scopes[i].count(n)) return true;
		return false;
	}

	std::vector<std::string> constantOrder;
	std::map<std::string, std::string> constantText;
	void useConstant(const Constant &c)
	{
		if (!usedConstants.insert(c.what.name).second) return;
		std::vector<Scope> before = std::move(scopes);
		scopes.assign(1, {});
		const std::string value = write(c.value);
		scopes = std::move(before);
		constantOrder.push_back("const " + typeName(c.what.type) + " " + safeName(c.what.name) + c.what.array + " = " + value + ";\n");
	}

	// Metal's sizes and alignments: buffers are shared with C++ structures.
	Layout layoutOf(const Declared &f) const
	{
		Layout l = { 4u, 4u };
		const std::string &t = f.type;
		if (const Struct *s = lib.findStruct(t))
		{
			l = { 0u, 1u };
			for (const Declared &m : s->fields)
			{
				const Layout x = layoutOf(m);
				l.size = (l.size + x.align - 1u) / x.align * x.align + x.size;
				l.align = (std::max)(l.align, x.align);
			}
			l.size = (l.size + l.align - 1u) / l.align * l.align;
		}
		else if (t == "float4x4") l = { 64u, 16u };
		else if (t == "float3x3") fail("float3x3 in a buffer");
		else
		{
			const char n = t.back();
			const bool packed = t.compare(0, 7, "packed_") == 0;
			if (n >= '2' && n <= '4')
			{
				const size_t c = static_cast<size_t>(n - '0');
				l = packed ? Layout{ c * 4u, 4u } : (c == 2u ? Layout{ 8u, 8u } : Layout{ 16u, 16u });
			}
		}
		if (!f.array.empty()) l.size *= std::stoul(f.array.substr(1));
		return l;
	}

	std::string structText(const Struct &s) const
	{
		std::string r = "struct " + s.name + "\n{\n";
		size_t at = 0u;
		uint32_t pads = 0u;
		const bool inBuffer = bufferStructs.count(s.name) != 0u;
		const auto pad = [&](size_t bytes)
		{
			for (; bytes >= 4u; bytes -= 4u) r += "    float famPad" + std::to_string(pads++) + ";\n";
		};
		size_t align = 1u;
		for (const Declared &f : s.fields)
		{
			if (inBuffer)
			{
				const Layout l = layoutOf(f);
				const size_t to = (at + l.align - 1u) / l.align * l.align;
				pad(to - at);
				at = to;
				align = (std::max)(align, l.align);
				const bool wide = (f.type == "float3" || f.type == "uint3" || f.type == "int3");
				if (wide && !f.array.empty()) fail("a list of " + f.type + " in a buffer");
				r += "    " + typeName(f.type) + " " + safeName(f.name) + f.array + ";\n";
				if (wide) pad(4u);
				at += l.size;
			}
			else
			{
				r += "    " + typeName(f.type) + " " + safeName(f.name) + f.array + ";\n";
			}
		}
		if (inBuffer) pad((at + align - 1u) / align * align - at);
		return r + "};\n\n";
	}
};

const char *const kHelpers = R"(
#define famSaturate(x) clamp(x, 0.0, 1.0)
#define famLengthSquared(x) dot(x, x)
#define famLog10(x) (log(x) * 0.4342944819)
float famFmod(float a, float b) { return a - b * trunc(a / b); }
vec2 famFmod(vec2 a, vec2 b) { return a - b * trunc(a / b); }
vec2 famFmod(vec2 a, float b) { return a - b * trunc(a / b); }
vec3 famFmod(vec3 a, vec3 b) { return a - b * trunc(a / b); }
vec3 famFmod(vec3 a, float b) { return a - b * trunc(a / b); }
float famPow(float a, float b) { return pow(a, b); }
vec2 famPow(vec2 a, vec2 b) { return pow(a, b); }
vec2 famPow(vec2 a, float b) { return pow(a, vec2(b)); }
vec3 famPow(vec3 a, vec3 b) { return pow(a, b); }
vec3 famPow(vec3 a, float b) { return pow(a, vec3(b)); }
vec4 famPow(vec4 a, float b) { return pow(a, vec4(b)); }
// One bit for each texture that was not given.
layout(push_constant) uniform Missing { uint vertexTextures; uint fragmentTextures; } famMissing;
uint famCtz(uint x) { return x == 0u ? 32u : uint(findLSB(x)); }
)";

std::string comparisonHelpers()
{
	static const char *const ops[][2] = { { "famEQ", "equal" }, { "famNE", "notEqual" }, { "famLT", "lessThan" }, { "famGT", "greaterThan" }, { "famLE", "lessThanEqual" }, { "famGE", "greaterThanEqual" } };
	static const char *const types[][2] = { { "vec", "float" }, { "uvec", "uint" }, { "ivec", "int" } };
	std::string s;
	for (const auto &o : ops)
		for (const auto &t : types)
			for (int n = 2; n <= 4; ++n)
			{
				const std::string v = t[0] + std::to_string(n), b = "bvec" + std::to_string(n);
				s += b + " " + o[0] + "(" + v + " a, " + v + " b) { return " + o[1] + "(a, b); }\n";
				s += b + " " + o[0] + "(" + v + " a, " + t[1] + " b) { return " + o[1] + "(a, " + v + "(b)); }\n";
			}
	return s;
}

const char *const kRayHelpers = R"(
struct FamRay { vec3 origin; vec3 direction; float min_distance; float max_distance; };
struct FamHit { int type; float distance; uint instance_id; uint primitive_id; };
FamHit famTrace(accelerationStructureEXT scene, FamRay r, uint mask, bool anyHit)
{
    rayQueryEXT q;
    rayQueryInitializeEXT(q, scene, gl_RayFlagsOpaqueEXT | (anyHit ? gl_RayFlagsTerminateOnFirstHitEXT : gl_RayFlagsNoneEXT), mask,
        r.origin, r.min_distance, r.direction, max(r.max_distance, r.min_distance));
    while (rayQueryProceedEXT(q)) {}
    FamHit h;
    h.type = rayQueryGetIntersectionTypeEXT(q, true) == gl_RayQueryCommittedIntersectionNoneEXT ? 0 : 1;
    h.distance = h.type == 0 ? 0.0 : rayQueryGetIntersectionTEXT(q, true);
    h.instance_id = h.type == 0 ? 0u : uint(rayQueryGetIntersectionInstanceIdEXT(q, true));
    h.primitive_id = h.type == 0 ? 0u : uint(rayQueryGetIntersectionPrimitiveIndexEXT(q, true));
    return h;
}
)";

void Writer::run(const std::vector<ShaderVarying> *from)
{
	out.stage = entry.kind == "vertex" ? ShaderStage::Vertex : (entry.kind == "fragment" ? ShaderStage::Fragment : ShaderStage::Compute);
	base = out.stage == ShaderStage::Fragment ? 64u : 0u;
	std::vector<Bound> given(entry.params.size());
	std::string stageIn, mainBody;
	std::vector<std::string> args;
	bool ownsRays = false;
	for (size_t i = 0; i < entry.params.size(); ++i)
	{
		const Declared &p = entry.params[i];
		Bound &g = given[i];
		ShaderBinding b;
		if (const Attribute *a = p.find("texture"))
		{
			b.kind = ShaderBinding::Texture;
			b.slot = a->index;
			b.binding = base + 10u + b.slot;
			g.kind = Bound::Texture;
			g.text = "t" + std::to_string(b.slot);
			g.element = p.element;
			g.depth = p.type.compare(0, 5, "depth") == 0;
			b.volume = p.type.find("3d") != std::string::npos;
			b.integer = p.element == "uint" || p.element == "int";
			g.type = p.type.find("3d") != std::string::npos ? "3D" : (p.type.find("cube") != std::string::npos ? "Cube" : "2D");
			const std::string prefix = p.element == "uint" ? "u" : (p.element == "int" ? "i" : "");
			globals += "layout(set = 0, binding = " + std::to_string(b.binding) + ") uniform " + prefix + "texture" + g.type + " " + g.text + ";\n";
		}
		else if (const Attribute *s = p.find("sampler"))
		{
			b.kind = ShaderBinding::Sampler;
			b.slot = s->index;
			b.binding = base + 40u + b.slot;
			g.kind = Bound::Sampler;
			g.text = "s" + std::to_string(b.slot);
			globals += "layout(set = 0, binding = " + std::to_string(b.binding) + ") uniform sampler " + g.text + ";\n";
		}
		else if (const Attribute *u = p.find("buffer"))
		{
			b.slot = u->index;
			b.binding = base + b.slot;
			if (p.type == "instance_acceleration_structure")
			{
				b.kind = ShaderBinding::AccelerationStructure;
				g.kind = Bound::Accel;
				g.text = "scene" + std::to_string(b.slot);
				globals += "layout(set = 0, binding = " + std::to_string(b.binding) + ") uniform accelerationStructureEXT " + g.text + ";\n";
				ownsRays = true;
			}
			else
			{
				b.kind = (p.space == "device" && !p.isConst) ? ShaderBinding::WritableBuffer : ShaderBinding::Buffer;
				g.kind = p.pointer ? Bound::List : Bound::Whole;
				const std::string name = "b" + std::to_string(b.slot);
				g.text = name + ".v";
				useType(p.type);
				useBufferType(p.type);
				if ((p.type == "float3" || p.type == "uint3") && p.pointer) fail("a list of " + p.type);
				globals += "layout(scalar, set = 0, binding = " + std::to_string(b.binding) + ") " + (b.kind == ShaderBinding::Buffer ? "readonly " : "") +
					"buffer Buffer" + std::to_string(b.slot) + " { " + typeName(p.type) + " v" + (p.pointer ? "[]" : "") + "; } " + name + ";\n";
			}
		}
		else if (p.find("stage_in"))
		{
			const Struct *s = lib.findStruct(p.type);
			if (!s) fail("stage_in " + p.type);
			useType(p.type);
			mainBody += "    " + p.type + " stageIn;\n";
			for (const Declared &f : s->fields)
			{
				const std::string into = "    stageIn." + safeName(f.name) + " = ";
				if (const Attribute *at = f.find("attribute"))
				{
					globals += "layout(location = " + std::to_string(at->index) + ") in " + typeName(f.type) + " in_" + f.name + ";\n";
					mainBody += into + "in_" + f.name + ";\n";
				}
				else if (f.find("position"))
				{
					mainBody += into + "gl_FragCoord;\n";
				}
				else if (!f.find("clip_distance") && !f.find("point_size"))
				{
					int location = -1;
					bool flat = f.find("flat") != nullptr;
					for (size_t v = 0; from && v < from->size(); ++v)
						if ((*from)[v].name == f.name)
						{
							location = static_cast<int>(v);
							flat = flat || (*from)[v].flat;
							if ((*from)[v].type != typeName(f.type)) fail(f.name + " has another type in the vertex shader");
						}
					if (location < 0)
					{
						mainBody += into + typeName(f.type) + "(0);\n"; // the vertex shader does not give it
						continue;
					}
					globals += "layout(location = " + std::to_string(location) + ") " + (flat ? "flat " : "") + "in " + typeName(f.type) + " in_" + f.name + ";\n";
					mainBody += into + "in_" + f.name + ";\n";
				}
			}
			args.push_back("stageIn");
			continue;
		}
		else if (p.find("vertex_id")) { args.push_back(typeName(p.type) + "(gl_VertexIndex)"); continue; }
		else if (p.find("instance_id")) { args.push_back(typeName(p.type) + "(gl_InstanceIndex)"); continue; }
		else if (p.find("front_facing")) { args.push_back("gl_FrontFacing"); continue; }
		else if (p.find("point_coord")) { args.push_back("gl_PointCoord"); continue; }
		else if (p.find("position")) { args.push_back("gl_FragCoord"); continue; }
		else if (p.find("thread_position_in_grid")) { args.push_back(typeName(p.type) + (p.type == "uint" ? "(gl_GlobalInvocationID.x)" : "(gl_GlobalInvocationID)")); continue; }
		else fail("parameter " + p.name + " of " + entry.name);
		out.bindings.push_back(b);
	}
	writeFunction(entry, "u_" + entry.name, given);
	const std::string callText = "u_" + entry.name + "(" + join(args) + ")";
	const Struct *result = lib.findStruct(entry.result);
	std::string after;
	if (entry.result == "void")
	{
		mainBody += "    " + callText + ";\n";
	}
	else if (!result)
	{
		if (out.stage == ShaderStage::Vertex)
		{
			mainBody += "    gl_Position = " + callText + ";\n";
		}
		else
		{
			globals += "layout(location = 0) out " + typeName(entry.result) + " out_0;\n";
			mainBody += "    out_0 = " + callText + ";\n";
		}
	}
	else
	{
		useType(entry.result);
		mainBody += "    " + entry.result + " result = " + callText + ";\n";
		for (const Declared &f : result->fields)
		{
			const std::string value = "result." + safeName(f.name);
			if (f.find("position")) after += "    gl_Position = " + value + ";\n";
			else if (f.find("point_size")) after += "    gl_PointSize = " + value + ";\n";
			else if (f.find("clip_distance"))
			{
				globals += "out float gl_ClipDistance" + f.array + ";\n";
				after += "    for (int i = 0; i < " + f.array.substr(1, f.array.size() - 2u) + "; ++i) gl_ClipDistance[i] = " + value + "[i];\n";
			}
			else if (f.find("depth")) after += "    gl_FragDepth = " + value + ";\n";
			else if (const Attribute *c = f.find("color"))
			{
				globals += "layout(location = " + std::to_string(c->index) + ") out " + typeName(f.type) + " out_" + f.name + ";\n";
				after += "    out_" + f.name + " = " + value + ";\n";
			}
			else
			{
				if (out.stage != ShaderStage::Vertex) fail("output " + f.name);
				ShaderVarying v = { f.name, typeName(f.type), f.find("flat") != nullptr };
				globals += "layout(location = " + std::to_string(out.varyings.size()) + ") " + (v.flat ? "flat " : "") + "out " + v.type + " out_" + f.name + ";\n";
				out.varyings.push_back(v);
				after += "    out_" + f.name + " = " + value + ";\n";
			}
		}
	}
	out.rayTracing = usesRays || ownsRays;
	std::string g = "#version 460\n#extension GL_EXT_scalar_block_layout : require\n#extension GL_EXT_samplerless_texture_functions : require\n#extension GL_EXT_null_initializer : require\n";
	if (out.rayTracing) g += "#extension GL_EXT_ray_query : require\n";
	if (out.stage == ShaderStage::Compute) g += "layout(local_size_x = " + std::to_string(out.groupSize) + ") in;\n";
	g += kHelpers;
	g += comparisonHelpers();
	if (out.rayTracing) g += kRayHelpers;
	for (const Struct &s : lib.structs)
		if (usedStructs.count(s.name)) g += structText(s);
	for (const std::string &c : constantOrder) g += c;
	g += globals + "\n" + code + "void main()\n{\n" + mainBody + after + "}\n";
	out.glsl = g;
}

bool Library::translate(const std::string &name, const std::vector<ShaderVarying> *from, ShaderEntry &out, std::string &error) const
{
	const Function *f = entry(name);
	if (!f)
	{
		error = "no function " + name;
		return false;
	}
	try
	{
		out = {};
		Writer(*this, *f, out).run(from);
		return true;
	}
	catch (const std::exception &e)
	{
		error = name + ": " + e.what();
		return false;
	}
}

} // namespace

std::shared_ptr<MslLibrary> MslLibrary::parse(const std::string &source, const std::map<std::string, std::string> &defines, std::string &error)
{
	try
	{
		auto lib = std::make_shared<Library>();
		lib->read(tokenize(preprocess(source, defines)));
		return lib;
	}
	catch (const std::exception &e)
	{
		error = e.what();
		return nullptr;
	}
}

} // namespace VulkanMetal
} // namespace Graphics
} // namespace GeneralsX
