#pragma once

#include "Block.h"
#include "Mesh.h"

#include "FastNoiseLite.h"

#include <algorithm>
#include "Texture.h"

namespace minecraft {

	constexpr size_t CHUNK_WIDTH = 16;
	constexpr size_t CHUNK_HEIGHT = 64;
	constexpr size_t CHUNK_DEPTH = 16;

	template<typename T>
	struct Volume3D {
		size_t nx, ny, nz;
		std::vector<T> data;

		Volume3D(size_t sx, size_t sy, size_t sz)
			: nx(sx), ny(sy), nz(sz), data(sx* sy* sz) {
		}

		size_t index(size_t ix, size_t iy, size_t iz) const {
			return ix + nx * (iy + ny * iz);
		}

		T& operator()(size_t ix, size_t iy, size_t iz) {
			assert(ix < nx && iy < ny && iz < nz);
			return data[index(ix, iy, iz)];
		}
		const T& operator()(size_t ix, size_t iy, size_t iz) const {
			assert(ix < nx && iy < ny && iz < nz);
			return data[index(ix, iy, iz)];
		}
	};



	class Chunk {
	public:
		Chunk(glm::ivec2 chunkWorldPos, TextureMgr* texture_mgr) : _worldPos(chunkWorldPos), _touched{ false },
			_opaque{}, _transparent{},
			_blocks(CHUNK_WIDTH, CHUNK_HEIGHT, CHUNK_DEPTH),
			_texture_mgr{ texture_mgr }
		{

			generateChunk(1337);

			buildMeshes();
			// _opaque->buildFromChunk();
			// _transparent->buildFromChunk();
		}

		// copy ctor
		Chunk(const Chunk* other) :
			_worldPos(other->_worldPos),
			_touched(other->_touched),
			_opaque{},
			_transparent{},
			_blocks(other->_blocks) {

			buildMeshes();
			// _opaque->buildFromChunk();
			// _transparent->buildFromChunk();
		}

		BlockType At(size_t x, size_t y, size_t z) const {
			return _blocks(x, y, z);
		}

		BlockType& At(size_t x, size_t y, size_t z) {
			return _blocks(x, y, z);
		}

		BlockType& operator()(size_t x, size_t y, size_t z) {
			return _blocks(x, y, z);
		}

		const BlockType& operator()(size_t x, size_t y, size_t z) const {
			return _blocks(x, y, z);
		}

		glm::ivec2 pos() const { return _worldPos; }

		bool isTouched() const { return _touched; }
		void setTouched(bool value) { _touched = value; }

		void uploadToGpu() {
			for (const auto& [texture, mesh] : _opaque) mesh->uploadToGPU();
			for (const auto& [texture, mesh] : _transparent) mesh->uploadToGPU();
		}

		bool hasOpaque() const { return !_opaque.empty(); }
		bool hasTransparent() const { return !_transparent.empty(); }

		void drawOpaque(const Shader* sh) const {
			for (const auto& [texture, mesh] : _opaque) mesh->draw(sh);
		}

		void drawTransparent(const Shader* sh) const {
			for (const auto& [texture, mesh] : _transparent) mesh->draw(sh);
		}

		private:
			void generateChunk(int seed) {
				//  арта "континентов" Ч низка€ частота
				FastNoiseLite nCont; nCont.SetSeed(seed + 1);
				nCont.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
				nCont.SetFrequency(0.0008f); // очень низка€

				// ’олмы
				FastNoiseLite nHills; nHills.SetSeed(seed + 2);
				nHills.SetNoiseType(FastNoiseLite::NoiseType_Perlin);
				nHills.SetFractalType(FastNoiseLite::FractalType_FBm);
				nHills.SetFractalOctaves(4);
				nHills.SetFrequency(0.0045f);

				// ћаска гор Ч берЄм гладкую карту
				FastNoiseLite nMountMask; nMountMask.SetSeed(seed + 3);
				nMountMask.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
				nMountMask.SetFrequency(0.0018f);

				// форма гор Ч ridged
				FastNoiseLite nMount; nMount.SetSeed(seed + 4);
				nMount.SetNoiseType(FastNoiseLite::NoiseType_Perlin);
				nMount.SetFractalType(FastNoiseLite::FractalType_Ridged);
				nMount.SetFractalOctaves(4);
				nMount.SetFrequency(0.0060f);

				// Domain warp Ч Усм€тьФ координаты дл€ выразительности
				FastNoiseLite nWarp; nWarp.SetSeed(seed + 5);
				nWarp.SetDomainWarpType(FastNoiseLite::DomainWarpType_OpenSimplex2);
				nWarp.SetDomainWarpAmp(28.0f);
				nWarp.SetFrequency(0.0025f);

				// ѕещеры Ч 3D, два масштаба
				FastNoiseLite nCaveA; nCaveA.SetSeed(seed + 6);
				nCaveA.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
				nCaveA.SetFrequency(0.040f);
				FastNoiseLite nCaveB; nCaveB.SetSeed(seed + 7);
				nCaveB.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
				nCaveB.SetFrequency(0.085f);

				const int seaLevel = (int)CHUNK_HEIGHT / 2 - 4; // уровень мор€
				const int baseMid = (int)CHUNK_HEIGHT / 2;     // базова€ середина высоты
				const int beachBand = 2;

				for (size_t i = 0; i < CHUNK_WIDTH; i++) {
					for (size_t k = 0; k < CHUNK_DEPTH; k++) {
						// мировые координаты колонки
						const int gx = _worldPos.x * (int)CHUNK_WIDTH + (int)i;
						const int gz = _worldPos.y * (int)CHUNK_DEPTH + (int)k;

						// УконтинентальностьФ 0..1
						float cont = (nCont.GetNoise((float)gx, (float)gz) + 1.0f) * 0.5f;

						// маска гор 0..1
						float mMask = (nMountMask.GetNoise((float)gx, (float)gz) + 1.0f) * 0.5f;
						mMask = glm::smoothstep(0.35f, 0.65f, mMask); // порогова€ сглаженна€ маска

						// варп координат
						float wx = (float)gx, wz = (float)gz;
						nWarp.DomainWarp(wx, wz);

						// холмы и горы (высотные дельты)
						float hills = nHills.GetNoise(wx, wz) * 10.0f;   // ±10
						float mount = nMount.GetNoise(wx, wz) * 22.0f;  // ±22

						// смешивание: где маска гор сильнее Ч больше вклад гор
						float heightDelta = glm::mix(hills, mount, mMask);

						// финальна€ высота с вли€нием континентов
						int terrainHeight = baseMid
							+ (int)std::round((cont - 0.5f) * 18.0f)  // континентна€ поправка (~±9)
							+ (int)std::round(heightDelta);

						terrainHeight = std::clamp(terrainHeight, 1, (int)CHUNK_HEIGHT - 2);

						for (size_t j = 0; j < CHUNK_HEIGHT; j++) {
							BlockType bt = BlockType::Air;

							if ((int)j > terrainHeight) {
								// воздух/вода
								if ((int)j <= seaLevel) bt = BlockType::Water; else bt = BlockType::Air;
							}
							else {
								// поверхность и толща
								if ((int)j == terrainHeight) {
									if (terrainHeight <= seaLevel + beachBand)      bt = BlockType::Sand;
									else if (terrainHeight >= baseMid + 14)         bt = BlockType::Snow;
									else                                            bt = BlockType::Grass;
								}
								else if ((int)j > terrainHeight - 4) {
									if (terrainHeight <= seaLevel + beachBand)      bt = BlockType::Sand;
									else                                            bt = BlockType::Dirt;
								}
								else {
									bt = BlockType::Stone;
								}
							}

							// ѕещеры вырезаем только в камне, немного глубже поверхности
							if (bt == BlockType::Stone && (int)j < terrainHeight - 3) {
								// вертикальна€ маска: меньше пещер у поверхности, больше глубже
								float yMask = glm::smoothstep(6.0f, (float)CHUNK_HEIGHT * 0.60f, (float)j);
								float cavA = nCaveA.GetNoise((float)gx, (float)j, (float)gz);
								float cavB = nCaveB.GetNoise((float)gx * 1.3f, (float)j * 1.1f, (float)gz * 1.3f);
								float caveVal = cavA * 0.7f + cavB * 0.3f; // комбинируем масштабы
								float threshold = 0.55f;                   // чем ниже, тем больше пещер
								if (caveVal > threshold * yMask) bt = BlockType::Air;
							}

							_blocks(i, j, k) = bt;
						}
					}
				}
			}

			void buildMeshes() {
				_opaque.clear();
				_transparent.clear();

				glm::vec2 atlasUvScale = glm::vec2(1.0f / ATLAS_WIDTH, 1.0f / ATLAS_HEIGHT);

				for (size_t i = 0; i < CHUNK_WIDTH; i++) {
					for (size_t j = 0; j < CHUNK_HEIGHT; j++) {
						for (size_t k = 0; k < CHUNK_DEPTH; k++) {
							BlockType currentBlock = At(i, j, k);

							if (currentBlock == BlockType::Air) continue;

							const auto& texture_info = blockTextures.at(currentBlock);
							Texture* current_texture = nullptr;

							glm::vec2 uvScale = { 1.0f , 1.0f };

							if (texture_info.source_type == TextureSourceType::Atlas) {
								uvScale = atlasUvScale;
							}
							current_texture = _texture_mgr->getTexture(texture_info.texture_path);

							bool is_opaque = kBlockProps.at(currentBlock).opaque;
							auto& target_map = is_opaque ? _opaque : _transparent;
							if (target_map.find(current_texture) == target_map.end()) {
								target_map[current_texture] = Mesh::Create(is_opaque);
							}

							Mesh* current_mesh = target_map[current_texture].get();

							glm::vec3 pos(i, j, k);

							auto getN = [&](size_t x, size_t y, size_t z) -> BlockType {
								if (x < 0 || x >= CHUNK_WIDTH || y < 0 || y >= CHUNK_HEIGHT || z < 0 || z >= CHUNK_DEPTH)
									return BlockType::Air; // за краем считаетс€ что ¬оздух. но надо бы знать о соседнем чанке, чтобы не рисовать ненужные грани

								return At(x, y, z);
								};

							if (face_visible(currentBlock, getN(i - 1, j, k))) current_mesh->addFace(CubeTemplate::leftFace, pos, uvs.left * uvScale, uvScale);
							if (face_visible(currentBlock, getN(i + 1, j, k))) addFace(CubeTemplate::rightFace, pos, uvs.right * uvScale, uvScale);
							if (face_visible(currentBlock, getN(i, j - 1, k))) addFace(CubeTemplate::botFace, pos, uvs.bot * uvScale, uvScale);
							if (face_visible(currentBlock, getN(i, j + 1, k))) addFace(CubeTemplate::topFace, pos, uvs.top * uvScale, uvScale);
							if (face_visible(currentBlock, getN(i, j, k - 1))) addFace(CubeTemplate::backFace, pos, uvs.back * uvScale, uvScale);
							if (face_visible(currentBlock, getN(i, j, k + 1))) addFace(CubeTemplate::frontFace, pos, uvs.front * uvScale, uvScale);
						}
					}
				}
			}

			glm::ivec2 _worldPos;
			bool _touched;
			Volume3D<BlockType> _blocks;

			std::map<Texture*, std::unique_ptr<Mesh>> _opaque;
			std::map<Texture*, std::unique_ptr<Mesh>> _transparent;

			TextureMgr* _texture_mgr;
	};

}


