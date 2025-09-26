#pragma once

#include "Block.h"

#include "FastNoiseLite.h"

#include <algorithm>

namespace minecraft {

	constexpr size_t CHUNK_WIDTH = 16;
	constexpr size_t CHUNK_HEIGHT = 64;
	constexpr size_t CHUNK_DEPTH = 16;

	struct Chunk {
		Chunk(glm::ivec2 chunkWorldPos) : worldPos(chunkWorldPos), touched{ false } {
			const int seed = 1337;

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
					const int gx = worldPos.x * (int)CHUNK_WIDTH + (int)i;
					const int gz = worldPos.y * (int)CHUNK_DEPTH + (int)k;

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

						blocks[i][j][k] = bt;
					}
				}
			}
		}

		BlockType At(int x, int y, int z) const {
			assert(x >= 0 && y >= 0 && z >= 0);

			return blocks[x][y][z];
		}

		BlockType blocks[CHUNK_WIDTH][CHUNK_HEIGHT][CHUNK_DEPTH];
		glm::ivec2 worldPos;
		bool touched;
	};

}


