#include "World.h"

#include "Mesh.h"
#include "Shader.h"

#include <iostream>
#include <algorithm>

namespace minecraft {

	World::World(glm::ivec2 playerChunkPos, int genRadius) : genRadius_(genRadius), stop_(false) {
		create_worker_ = std::thread([this] { workerThreadCreation(); });
		remesh_worker_ = std::thread([this] { workerThreadRemeshing(); });
		updateWorld(playerChunkPos);
	}

	World::~World() {
		stop_ = true;
		creation_cv_.notify_all();
		remeshing_cv_.notify_all();
		create_worker_.join();
		remesh_worker_.join();
	}

	BlockType World::GetBlockWorld(int wx, int wy, int wz) const {
		if (wy < 0 || wy >= (int)CHUNK_HEIGHT) return BlockType::Air;
		glm::ivec2 cpos = WorldToChunk(wx, wz);
		int lx = LocalX(wx), lz = LocalZ(wz);

		std::lock_guard<std::mutex> lock(world_mtx_);
		if (auto it = chunks_.find(cpos); it != chunks_.end()) {
			return it->second->blocks[lx][wy][lz];
		}
		return BlockType::Air;
	}

	bool World::SetBlockWorld(int wx, int wy, int wz, BlockType t) {
		if (wy < 0 || wy >= (int)minecraft::CHUNK_HEIGHT) return false;
		glm::ivec2 cpos = WorldToChunk(wx, wz);
		int lx = LocalX(wx), lz = LocalZ(wz);

		{
			std::lock_guard<std::mutex> lock(world_mtx_);
			auto it = chunks_.find(cpos);
			if (it == chunks_.end()) return false;
			it->second->blocks[lx][wy][lz] = t;
			it->second->touched = true;
		}

		RemeshAroundBlock(wx, wy, wz);
		return true;
	}

	void World::RemeshChunkAt(glm::ivec2 chunkPos) {
		// Вариант А: синхронно (просто и быстро начать)
		/*
		std::unique_ptr<Mesh> mesh = std::make_unique<Mesh>(this);
		const Chunk* ch = nullptr;
		{
			std::lock_guard<std::mutex> lock(creation_mtx_);
			auto it = chunks_.find(chunkPos);
			if (it == chunks_.end()) return;
			ch = it->second.get();
		}
		mesh->buildFromChunk(ch);
		mesh->uploadToGPU();
		{
			std::lock_guard<std::mutex> lock(creation_mtx_);
			meshes_[chunkPos] = std::move(mesh);
		}
		*/

		// Вариант B: асинхронно — положить в очередь creation_tasks_ и пусть create_worker_ пересоберёт и положит в ready_meshes_.
		{
			std::lock_guard<std::mutex> lock(remeshing_mtx_);
			remeshing_tasks_.push(chunkPos);
		}
		remeshing_cv_.notify_one();
	}

	void World::RemeshAroundBlock(int wx, int wy, int wz) { // текущий + соседи по границе
		glm::ivec2 cpos = WorldToChunk(wx, wz);
		int lx = LocalX(wx), lz = LocalZ(wz);

		RemeshChunkAt(cpos);

		// Remeshing of neigbour chunks
		/*
		if (lx == 0) RemeshChunkAt(cpos + glm::ivec2(-1, 0));
		else if (lx == (int)CHUNK_WIDTH - 1) RemeshChunkAt(cpos + glm::ivec2(1, 0));

		if (lz == 0) RemeshChunkAt(cpos + glm::ivec2(0, -1));
		else if (lz == (int)CHUNK_DEPTH - 1) RemeshChunkAt(cpos + glm::ivec2(0, 1));
		*/
	}

	void World::Update(glm::ivec2 playerChukPos) {
		updateWorld(playerChukPos);
	}

	void World::Draw(const Shader* sh) {
		std::vector<std::unique_ptr<Chunk>> readyChunks;
		std::vector<std::unique_ptr<Mesh>> readyMeshes;
		{
			std::lock_guard<std::mutex> lock(creation_mtx_);
			while (!ready_chunks_.empty() && !ready_meshes_.empty()) {
				std::unique_ptr<Chunk> chunk = std::move(ready_chunks_.front());
				std::unique_ptr<Mesh> mesh = std::move(ready_meshes_.front());

				ready_chunks_.pop();
				ready_meshes_.pop();

				readyChunks.push_back(std::move(chunk));
				readyMeshes.push_back(std::move(mesh));
			}
		}

		std::vector < std::unique_ptr<Mesh>> remeshedMeshes;
		{
			std::lock_guard<std::mutex> lock(remeshing_mtx_);
			while (!remeshed_meshes_.empty()) {
				std::unique_ptr<Mesh> mesh = std::move(remeshed_meshes_.front());

				remeshed_meshes_.pop();

				remeshedMeshes.push_back(std::move(mesh));
			}
		}

		{
			std::lock_guard<std::mutex> lock(world_mtx_);
			std::for_each(std::make_move_iterator(readyChunks.begin()),
				std::make_move_iterator(readyChunks.end()),
				[this](std::unique_ptr<Chunk> chunk) {
					chunks_[chunk->worldPos] = std::move(chunk);
				});

			std::for_each(std::make_move_iterator(readyMeshes.begin()),
				std::make_move_iterator(readyMeshes.end()),
				[this](std::unique_ptr<Mesh> mesh) {
					mesh->uploadToGPU();
					meshes_[mesh->worldPos()] = std::move(mesh);
				});

			std::for_each(std::make_move_iterator(remeshedMeshes.begin()),
				std::make_move_iterator(remeshedMeshes.end()),
				[this](std::unique_ptr<Mesh> mesh) {
					mesh->uploadToGPU();
					meshes_[mesh->worldPos()] = std::move(mesh);
				});

			for (const auto& [pos, mesh] : meshes_) {
				mesh->draw(sh);
			}
		}
	}

	size_t World::ChunkCount() const { return meshes_.size(); }
	size_t World::CachedChunkCount() const { return cached_meshes_.size(); }

	void World::updateWorld(glm::ivec2 center) {
		std::lock_guard<std::mutex> lock(world_mtx_);
		for (int x = -genRadius_; x <= genRadius_; x++) {
			for (int z = -genRadius_; z <= genRadius_; z++) {
				glm::ivec2 chunkPos(center.x + x, center.y + z);
				if (chunks_.find(chunkPos) == chunks_.end()) {
					{
						std::lock_guard<std::mutex> lock(creation_mtx_);
						creation_tasks_.push(chunkPos);
					}
					creation_cv_.notify_one();
				}
			}
		}

		int unloadRadius = genRadius_ + 2;
		for (auto it = meshes_.begin(); it != meshes_.end();) {
			glm::ivec2 meshPos = it->first;
			if (abs(meshPos.x - center.x) > unloadRadius || abs(meshPos.y - center.y) > unloadRadius) {
				const auto pos = it->first;
				ChunkPtr chunk = std::move(chunks_[pos]);
				if (chunk->touched) {
					cached_chunks_[pos] = std::move(chunk);
					cached_meshes_[pos] = std::move(meshes_[pos]);
				}
				chunks_.erase(pos);
				it = meshes_.erase(it);
			}
			else {
				++it;
			}
		}
	}

	void World::workerThreadCreation() {
		while (true) {
			glm::ivec2 pos;
			{
				std::unique_lock<std::mutex> lock(creation_mtx_);
				creation_cv_.wait(lock, [this] { return !creation_tasks_.empty() || stop_; });

				if (stop_) break;

				pos = creation_tasks_.front();
				creation_tasks_.pop();
			}

			std::unique_ptr<Chunk> chunk;
			std::unique_ptr<Mesh> mesh;
			bool loaded{ false };
			{
				std::lock_guard<std::mutex> lock(world_mtx_);
				auto chunk_it = cached_chunks_.find(pos);
				auto mesh_it = cached_meshes_.find(pos);
				if (chunk_it != cached_chunks_.end() && mesh_it != cached_meshes_.end()) {
					chunk = std::move((cached_chunks_.extract(chunk_it->first)).mapped());
					mesh = std::move((cached_meshes_.extract(mesh_it->first)).mapped());
					loaded = true;
				}
			}

			if (!loaded) {
				chunk = std::make_unique<Chunk>(pos);
				mesh = std::make_unique<Mesh>(this);
				mesh->buildFromChunk(chunk.get());
			}
			// std::cout << "Mesh [" << mesh->worldPos().x << ", " << mesh->worldPos().y << "] builded." << std::endl;

			{
				std::lock_guard<std::mutex> lock(creation_mtx_);
				ready_chunks_.emplace(std::move(chunk));
				ready_meshes_.emplace(std::move(mesh));

				//	std::cout << "Move this mesh to ready structures." << std::endl;
			}

		}
	}
	void World::workerThreadRemeshing() {
		while (true) {
			glm::ivec2 pos;
			{
				std::unique_lock<std::mutex> lock(remeshing_mtx_);
				remeshing_cv_.wait(lock, [this] { return !remeshing_tasks_.empty() || stop_; });

				if (stop_) break;

				pos = remeshing_tasks_.front();
				remeshing_tasks_.pop();
			}

			const Chunk* chunk = nullptr;
			{
				std::lock_guard<std::mutex> lock(world_mtx_);
				if (auto it = chunks_.find(pos); it != chunks_.end()) {
					chunk = it->second.get();
				}
				else {
					continue;
				}
			}
			auto mesh = std::make_unique<Mesh>(this);
			mesh->buildFromChunk(chunk);

			{
				std::lock_guard<std::mutex> lock(remeshing_mtx_);
				remeshed_meshes_.emplace(std::move(mesh));
			}
		}
	}
} // namespace minecraft
