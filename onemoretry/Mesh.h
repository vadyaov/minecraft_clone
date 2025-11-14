#pragma once

#include "Block.h"

#include <array>
#include <memory>
#include <vector>

#include <glm/gtc/matrix_transform.hpp>

class Shader;

namespace minecraft {

	class World;
	class Chunk;

	class Mesh {
	public:
		Mesh(const Chunk* parent);
		virtual ~Mesh();

		virtual void buildFromChunk() = 0;
		void uploadToGPU();

		void draw(const Shader* sh);

		static std::unique_ptr<Mesh> Create(bool is_opaque);

		/*
		bool isNear(glm::ivec2 pos) const {
			const auto curr_pos = _parent_chunk->pos();
			// not near diagonal (4 meshes)                           // remesh the same + 4 nearest = 5
			return !(abs(curr_pos.x - pos.x) == 1 && abs(curr_pos.y - pos.y) == 1) && (abs(curr_pos.x - pos.x) == 1 || abs(curr_pos.y - pos.y) == 1 || curr_pos == pos);
		}
		*/

		bool empty() const { return _vertices.empty() || _indices.empty(); }

		void addFace(const std::array<Vertex, 4>& face, const glm::vec3& pos, const glm::vec2& uvOff, const glm::vec2& uvScale);

	protected:

		GLuint VBO, EBO, VAO;

		std::vector<Vertex> _vertices;
		std::vector<GLuint> _indices;

		const Chunk* _parent_chunk;
	};

	class OpaqueMesh final : public Mesh {
	public:
		OpaqueMesh(const Chunk* parent) : Mesh(parent) {}
		~OpaqueMesh() {}

		void buildFromChunk() override;
	};

	class TransparentMesh final : public Mesh {
	public:
		TransparentMesh(const Chunk* parent) : Mesh(parent) {}
		~TransparentMesh() {}

		void buildFromChunk() override;
	};

	std::unique_ptr<Mesh> Mesh::Create(bool is_opaque) {
		std::unique_ptr<Mesh> mesh = nullptr;
		if (is_opaque) {
			mesh = std::make_unique<OpaqueMesh>();
		}
		else {
			mesh = std::make_unique<TransparentMesh>();
		}
		return mesh;
	}

}

