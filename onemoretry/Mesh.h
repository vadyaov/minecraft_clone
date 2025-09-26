#pragma once

#include "Chunk.h"

#include <array>
#include <memory>
#include <vector>

#include <glm/gtc/matrix_transform.hpp>

class Shader;

namespace minecraft {

	class World;

	class Mesh {
	public:
		Mesh(const World* parent);
		~Mesh();

		void buildFromChunk(const Chunk* chunk);
		void uploadToGPU();
		void draw(const Shader* sh);

		bool isNear(glm::ivec2 pos) const {
			// not near diagonal (4 meshes)                           // remesh the same + 4 nearest = 5
			return !(abs(pos_.x - pos.x) == 1 && abs(pos_.y - pos.y) == 1) && (abs(pos_.x - pos.x) == 1 || abs(pos_.y - pos.y) == 1 || pos == pos_);
		}

		glm::ivec2 worldPos() const { return pos_; }

	private:
		void addFace(const std::array<Vertex, 4>& faceVertices, const glm::vec3& position, const glm::vec2& uvOffset, const glm::vec2& uvScale);

		GLuint VBO, EBO, VAO;
		std::vector<Vertex> vertices_;
		std::vector<GLuint> indices_;

		glm::ivec2 pos_;

		const World* parent_;
	};

}

