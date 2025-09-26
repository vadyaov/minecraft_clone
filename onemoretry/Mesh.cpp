#include "Mesh.h"
#include "Shader.h"
#include "World.h"

#include <glm/gtc/matrix_transform.hpp>
#include <vector>

#include <memory>

namespace minecraft {

	Mesh::Mesh(const World* parent) : parent_(parent), pos_{ 0, 0 } {
		VAO = VBO = EBO = 0;
	}

	Mesh::~Mesh() {
		if (VAO) glDeleteVertexArrays(1, &VAO);
		if (EBO) glDeleteBuffers(1, &EBO);
		if (VBO) glDeleteBuffers(1, &VBO);
	}

	void Mesh::buildFromChunk(const Chunk* chunk) {
		if (!chunk) return;
		vertices_.clear();
		indices_.clear();

		pos_ = chunk->worldPos;

		glm::vec2 uvScale = glm::vec2(1.0f / ATLAS_WIDTH, 1.0f / ATLAS_HEIGHT);

		/*

		auto leftPos = glm::ivec2(pos_.x - 1, pos_.y);
		auto rightPos = glm::ivec2(pos_.x + 1, pos_.y);

		auto frontPos = glm::ivec2(pos_.x, pos_.y + 1);
		auto backPos = glm::ivec2(pos_.x, pos_.y - 1);

		const Chunk* leftChunk = nullptr;
		const Chunk* rightChunk = nullptr;
		const Chunk* frontChunk = nullptr;
		const Chunk* backChunk = nullptr;

		if (auto chunk = parent_->getChunk(leftPos)) {
			leftChunk = *chunk;
		}
		if (auto chunk = parent_->getChunk(rightPos)) {
			rightChunk = *chunk;
		}
		if (auto chunk = parent_->getChunk(frontPos)) {
			frontChunk = *chunk;
		}
		if (auto chunk = parent_->getChunk(backPos)) {
			backChunk = *chunk;
		}

		*/

		auto IsTransparentBlock = [](BlockType t) -> bool {
			return t == BlockType::Air || t == BlockType::Leaves;
			};

		for (size_t i = 0; i < CHUNK_WIDTH; i++) {
			for (size_t j = 0; j < CHUNK_HEIGHT; j++) {
				for (size_t k = 0; k < CHUNK_DEPTH; k++) {

					BlockType currentBlockType = chunk->blocks[i][j][k];
					if (currentBlockType == BlockType::Air) continue;

					glm::vec3 pos(i, j, k);
					const auto& uvs = blockUVs.at(currentBlockType);

					// Left face (X-)
					if ((i == 0 /*&& (!leftChunk || leftChunk->At(CHUNK_WIDTH - 1, j, k) == BlockType::Air)*/) || (i > 0 && chunk->blocks[i - 1][j][k] == BlockType::Air)) {
						addFace(CubeTemplate::leftFace, pos, uvs.left * uvScale, uvScale);
					}
					// Right face (X+)
					if ((i == CHUNK_WIDTH - 1 /*&& (!rightChunk || rightChunk->At(0, j, k) == BlockType::Air)*/) || (i < CHUNK_WIDTH - 1 && IsTransparentBlock(chunk->blocks[i + 1][j][k]))) {
						addFace(CubeTemplate::rightFace, pos, uvs.right * uvScale, uvScale);
					}
					// Bottom face (Y-)
					if (j == 0 || IsTransparentBlock(chunk->blocks[i][j - 1][k])) {
						addFace(CubeTemplate::botFace, pos, uvs.bot * uvScale, uvScale);
					}
					// Top face (Y+)
					if (j == CHUNK_HEIGHT - 1 || IsTransparentBlock(chunk->blocks[i][j + 1][k])) {
						addFace(CubeTemplate::topFace, pos, uvs.top * uvScale, uvScale);
					}
					// Back face (Z-)
					if ((k == 0 /*&& (!backChunk || backChunk->At(i, j, CHUNK_DEPTH - 1) == BlockType::Air)*/) || (k > 0 && chunk->blocks[i][j][k - 1] == BlockType::Air)) {
						addFace(CubeTemplate::backFace, pos, uvs.back * uvScale, uvScale);
					}
					// Front face (Z+)
					if ((k == CHUNK_DEPTH - 1 /*&& (!frontChunk || frontChunk->At(i, j, 0) == BlockType::Air)*/) || (k < CHUNK_DEPTH - 1 && IsTransparentBlock(chunk->blocks[i][j][k + 1]))) {
						addFace(CubeTemplate::frontFace, pos, uvs.front * uvScale, uvScale);
					}
				}
			}
		}
	}

	void Mesh::uploadToGPU() {
		if (vertices_.empty() || indices_.empty()) return;

		if (VAO == 0) {
			glGenVertexArrays(1, &VAO);
			glGenBuffers(1, &VBO);
			glGenBuffers(1, &EBO);
		}

		glBindVertexArray(VAO);
		glBindBuffer(GL_ARRAY_BUFFER, VBO);
		glBufferData(GL_ARRAY_BUFFER, vertices_.size() * sizeof(Vertex), vertices_.data(), GL_STATIC_DRAW);

		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices_.size() * sizeof(GLuint), indices_.data(), GL_STATIC_DRAW);

		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), NULL);
		glEnableVertexAttribArray(0);

		// texture coords
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(3 * sizeof(float)));
		glEnableVertexAttribArray(1);

		// normals
		glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(5 * sizeof(float)));
		glEnableVertexAttribArray(2);

		// unbind
		glBindVertexArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	}

	void Mesh::draw(const Shader* sh) {
		glm::mat4 model = glm::mat4(1.0f);
		glm::vec3 translation(pos_.x * static_cast<int32_t>(CHUNK_WIDTH), 0, pos_.y * static_cast<int32_t>(CHUNK_DEPTH));
		model = glm::translate(model, translation); // because we are in y-up coord system and x and z axis are the ground face
		sh->setMatrix4f("model", model);
		glBindVertexArray(VAO);
		glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices_.size()), GL_UNSIGNED_INT, 0);
	}

	void Mesh::addFace(const std::array<Vertex, 4>& faceVertices, const glm::vec3& position, const glm::vec2& uvOffset, const glm::vec2& uvScale) {
		size_t indexOffset = vertices_.size();
		for (const auto& v : faceVertices) {
			vertices_.push_back({ v.position + position, uvOffset + v.texCoord * uvScale, v.normal});
		}
		for (const auto& idx : CubeTemplate::faceIndices) {
			indices_.push_back(static_cast<GLuint>(indexOffset + idx));
		}
	}

}

