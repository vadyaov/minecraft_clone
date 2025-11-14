#pragma once

#include "Chunk.h"

#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <queue>

#include <glm/glm.hpp>

class Shader;

namespace minecraft {

	// Деление с округлением вниз
	inline int floorDiv(int a, int b) {
		int d = a / b, r = a % b;
		if ((r != 0) && ((r < 0) != (b < 0))) --d;
		return d;
	}

	// Остаток от деления с округлением вниз
	inline int floorMod(int a, int b) {
		int r = a % b;
		if ((r != 0) && ((r < 0) != (b < 0))) r += b;
		return r;
	}

	static inline glm::ivec2 WorldToChunk(int wx, int wz) {
		return { floorDiv(wx, (int)CHUNK_WIDTH),
				 floorDiv(wz, (int)CHUNK_DEPTH) };
	}

	static inline int LocalX(int wx) { return floorMod(wx, (int)CHUNK_WIDTH); }
	static inline int LocalZ(int wz) { return floorMod(wz, (int)CHUNK_DEPTH); }


	class Chunk;
	class Mesh;

	// TODO: migrate to the unordered_map and make hash func for glm::ivec2
	struct glmivec2_less {
		bool operator()(const glm::ivec2& a, const glm::ivec2& b) const {
			if (a.x < b.x) return true;
			if (a.x > b.x) return false;
			return a.y < b.y;
		}
	};

	using ChunkPtr = std::unique_ptr<Chunk>;
	using MeshPtr = std::unique_ptr<Mesh>;

class World {
public:
	World(glm::ivec2 playerChunkPos, int genRadius);
	~World();

	BlockType GetBlockWorld(int wx, int wy, int wz) const;
	bool SetBlockWorld(int wx, int wy, int wz, BlockType t);

	void RemeshChunkAt(glm::ivec2 chunkPos);
	void RemeshAroundBlock(int wx, int wy, int wz);

	void Update(glm::ivec2 playerChukPos);
	void Draw(const Shader* sh);

	size_t ChunkCount() const;
	size_t CachedChunkCount() const;

private:
	void updateWorld(glm::ivec2 center);
	void workerThreadCreation();
	void workerThreadRemeshing();

	// protects chunks and meshes
	mutable std::mutex world_mtx_;
	/// <summary>
	/// Decided to store chunks just because i wanted to know if there any neighbour chunks near current
	/// while generating mesh. Did this to decide whether to draw border between chunks or not
	/// </summary>
	std::map < glm::ivec2, ChunkPtr, glmivec2_less> chunks_;
	// std::map<glm::ivec2, MeshPtr, glmivec2_less> meshes_;

	std::map<glm::ivec2, ChunkPtr, glmivec2_less> cached_chunks_;
	// std::map<glm::ivec2, MeshPtr, glmivec2_less> cached_meshes_;

	int genRadius_;

	std::thread create_worker_;
	std::thread remesh_worker_;

	std::atomic_bool stop_;

	// protects all fileds below
	mutable std::mutex remeshing_mtx_;
	std::condition_variable remeshing_cv_;
	std::queue<glm::ivec2> remeshing_tasks_;
	std::queue<ChunkPtr> remeshed_chunks_;


	// protects all fields below
	mutable std::mutex creation_mtx_;
	std::condition_variable creation_cv_;
	std::queue<glm::ivec2> creation_tasks_;
	// std::queue<MeshPtr> ready_meshes_;
	std::queue<ChunkPtr> ready_chunks_;

};

} // namespace minecraft


