#include "Texture.h"

#include "stb_image.h"

#include <iostream>

Texture::Texture(const std::string& path, GLenum textureType, GLenum format, bool flipVertically)
        : type(textureType) {
	if (flipVertically)
		stbi_set_flip_vertically_on_load(true);

	int width, height, nrChannels;
	unsigned char* data = stbi_load(path.c_str(), &width, &height, &nrChannels, 0);
	if (!data) {
		std::cout << "Failed to load texture: " << path << std::endl;
		return;
	}

	glGenTextures(1, &ID);
	glBindTexture(type, ID);

	glTexParameteri(type, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(type, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(type, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(type, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	GLenum internalFormat = (format == GL_RGBA || nrChannels == 4) ? GL_RGBA : GL_RGB;

	glTexImage2D(type, 0, internalFormat, width, height, 0, internalFormat, GL_UNSIGNED_BYTE, data);
	glGenerateMipmap(type);

	stbi_image_free(data);
}

void Texture::bind(GLenum textureUnit) {
	glActiveTexture(textureUnit);
	glBindTexture(type, ID);
}
