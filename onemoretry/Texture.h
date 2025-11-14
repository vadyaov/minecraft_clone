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

class TextureMgr {
public:
    Texture* getTexture(const std::string& path) {
        if (textures.find(path) == textures.end()) {
            textures[path] = std::make_unique<Texture>(path, GL_TEXTURE_2D, GL_RGBA);
        }
        return textures[path].get();
    }
private:
    std::unordered_map<std::string, std::unique_ptr<Texture>> textures;
};
