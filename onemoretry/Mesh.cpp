#include "Chunk.h"
#include "Mesh.h"
#include "Shader.h"

#include <glm/gtc/matrix_transform.hpp>
#include <vector>

#include <memory>

namespace minecraft {

	static inline bool is_opaque(BlockType t) { return kBlockProps.at(t).opaque; }
	static inline bool is_blended(BlockType t) { return kBlockProps.at(t).blended; }

	static inline bool face_visible(BlockType cur, BlockType nei) {
		if (cur == nei) return false; // одинаковые блоки — не рисуем границу (особенно вода-вода)
		if (is_opaque(cur)) return !is_opaque(nei); // непрозрачный виден рядом с не-непрозрачным
		if (is_blended(cur)) { // вода/стекло — рисуем рядом с воздухом и непрозрачным
			return (nei == BlockType::Air) || is_opaque(nei);
		}
		// cutout и прочие: как минимум виден рядом с воздухом/не-непрозрачным
		return !is_opaque(nei);
	}


	static void uploadImpl(GLuint& vao, GLuint& vbo, GLuint& ebo, const std::vector<Vertex>& v, const std::vector<GLuint>& i) {
		if (v.empty() || i.empty()) return;

		if (vao == 0) {
			glGenVertexArrays(1, &vao);
			glGenBuffers(1, &vbo);
			glGenBuffers(1, &ebo);
		}

		glBindVertexArray(vao);
		glBindBuffer(GL_ARRAY_BUFFER, vbo);
		glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(Vertex), v.data(), GL_STATIC_DRAW);

		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, i.size() * sizeof(GLuint), i.data(), GL_STATIC_DRAW);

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


	Mesh::Mesh(const Chunk* parent) : _parent_chunk(parent) {
		VAO = VBO = EBO = 0;
	}

	Mesh::~Mesh() {
		if (VAO) glDeleteVertexArrays(1, &VAO);
		if (EBO) glDeleteBuffers(1, &EBO);
		if (VBO) glDeleteBuffers(1, &VBO);
	}

	void Mesh::uploadToGPU() {
		uploadImpl(VAO, VBO, EBO, _vertices, _indices);
	}

	void Mesh::draw(const Shader* sh) {
		if (!VAO || _indices.empty()) return;

		glm::mat4 model = glm::mat4(1.0f);
		const auto pos = _parent_chunk->pos();
		glm::vec3 translation(pos.x * static_cast<int32_t>(CHUNK_WIDTH), 0, pos.y * static_cast<int32_t>(CHUNK_DEPTH));
		model = glm::translate(model, translation); // because we are in y-up coord system and x and z axis are the ground face
		sh->setMatrix4f("model", model);
		glBindVertexArray(VAO);
		glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(_indices.size()), GL_UNSIGNED_INT, 0);
	}

	void Mesh::addFace(const std::array<Vertex, 4>& face,
		const glm::vec3& pos, const glm::vec2& uvOff, const glm::vec2& uvScale) {
		size_t base = _vertices.size();
		for (auto& v : face) _vertices.push_back({ v.position + pos, uvOff + v.texCoord * uvScale, v.normal });
		for (auto idx : CubeTemplate::faceIndices) _indices.push_back((GLuint)(base + idx));
	}


	void OpaqueMesh::buildFromChunk() {
		_vertices.clear();
		_indices.clear();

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

					BlockType currentBlockType = _parent_chunk->At(i, j, k);
					if (currentBlockType == BlockType::Air || is_blended(currentBlockType)) continue;

					const auto& uvs = blockTextures.at(currentBlockType);

					glm::vec3 pos(i, j, k);

					auto getN = [&](size_t x, size_t y, size_t z) -> BlockType {
						if (x < 0 || x >= CHUNK_WIDTH || y < 0 || y >= CHUNK_HEIGHT || z < 0 || z >= CHUNK_DEPTH)
							return BlockType::Air; // за краем считается что Воздух. но надо бы знать о соседнем чанке, чтобы не рисовать ненужные грани

						return _parent_chunk->At(x, y, z);
						};

					if (face_visible(currentBlockType, getN(i - 1, j, k))) addFace(CubeTemplate::leftFace, pos, uvs.left * uvScale, uvScale);
					if (face_visible(currentBlockType, getN(i + 1, j, k))) addFace(CubeTemplate::rightFace, pos, uvs.right * uvScale, uvScale);
					if (face_visible(currentBlockType, getN(i, j - 1, k))) addFace(CubeTemplate::botFace, pos, uvs.bot * uvScale, uvScale);
					if (face_visible(currentBlockType, getN(i, j + 1, k))) addFace(CubeTemplate::topFace, pos, uvs.top * uvScale, uvScale);
					if (face_visible(currentBlockType, getN(i, j, k - 1))) addFace(CubeTemplate::backFace, pos, uvs.back * uvScale, uvScale);
					if (face_visible(currentBlockType, getN(i, j, k + 1))) addFace(CubeTemplate::frontFace, pos, uvs.front * uvScale, uvScale);
				}
			}
		}
	}

	void TransparentMesh::buildFromChunk() {
		_vertices.clear();
		_indices.clear();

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

					BlockType currentBlockType = _parent_chunk->At(i, j, k);
					if (currentBlockType == BlockType::Air || !is_blended(currentBlockType)) continue;

					const auto& uvs = blockTextures.at(currentBlockType);

					glm::vec3 pos(i, j, k);

					auto getN = [&](int x, int y, int z)->BlockType {
						if (x < 0 || x >= (int)CHUNK_WIDTH || y < 0 || y >= (int)CHUNK_HEIGHT || z < 0 || z >= (int)CHUNK_DEPTH)
							return BlockType::Air;
						return _parent_chunk->At(x, y, z);
					};

					if (face_visible(currentBlockType, getN(i - 1, j, k))) addFace(CubeTemplate::leftFace, pos, uvs.left * uvScale, uvScale);
					if (face_visible(currentBlockType, getN(i + 1, j, k))) addFace(CubeTemplate::rightFace, pos, uvs.right * uvScale, uvScale);
					if (face_visible(currentBlockType, getN(i, j - 1, k))) addFace(CubeTemplate::botFace, pos, uvs.bot * uvScale, uvScale);
					if (face_visible(currentBlockType, getN(i, j + 1, k))) addFace(CubeTemplate::topFace, pos, uvs.top * uvScale, uvScale);
					if (face_visible(currentBlockType, getN(i, j, k - 1))) addFace(CubeTemplate::backFace, pos, uvs.back * uvScale, uvScale);
					if (face_visible(currentBlockType, getN(i, j, k + 1))) addFace(CubeTemplate::frontFace, pos, uvs.front * uvScale, uvScale);
				}
			}
		}
	}

}

