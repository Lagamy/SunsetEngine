#pragma once 
#include <format>
#include <string>
#include <glad/glad.h>
#include <stdexcept>
#include <fstream>
#include <sstream>
#include "Constants.h"

namespace Graphics 
{
/*
Location of the hasTexture uniform, fixed by layout(location = 1) in the fragment shader of every textured draw (Shaders/GLTF and the parsers').
Meshes with a textureId are drawn with a shader that declares it, texture bound to unit 0.
*/
constexpr GLint HasTextureLocation = 1;

struct Shader { 
	GLuint id;
	GLint modelLocation;
	bool alive = false; 
	GLuint createShaderModule(const GLenum type_, std::string filePath_);
	void linkModules(GLuint vertexModuleId_, GLuint fragmentModuleId_); 
	void destroy(); 

	Shader(const char* name_); 
}; 
}