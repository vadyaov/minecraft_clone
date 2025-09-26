#pragma once
#include <glad/glad.h>

#pragma once
#include <glad/glad.h>
#include <stb_image.h>
#include <string>
#include <iostream>

class Texture
{
public:
    GLuint ID;
    GLenum type;

    Texture(const std::string& path, GLenum textureType, GLenum format = GL_RGB, bool flipVertically = true);

    void bind(GLenum textureUnit);
};
