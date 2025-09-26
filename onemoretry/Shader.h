#pragma once

#include <glad/glad.h>

#include <glm/fwd.hpp>
#include <string>


class Shader {
public:
	GLuint ID;

	Shader(const char* vertexPath, const char* fragmentPath);
	Shader(const std::string& vertexPath, const std::string& fragmentPath);

	void use() const;

	void setBool(const std::string& name, bool value) const;
	void setInt(const std::string& name, int value) const;
	void setFloat(const std::string& name, float value) const;
	void setVec4(const std::string& name, const glm::vec4& value) const;
	void setVec3(const std::string& name, const glm::vec3& value) const;
	void setMatrix4f(const std::string& name, const glm::mat4& transform) const;
};

