#pragma once

#include <array>
#include <glm/glm.hpp>
#include <glad/glad.h>
#include <map>
#include <string>
#include <unordered_map>

namespace minecraft {

    constexpr float ATLAS_WIDTH = 64.0f;
    constexpr float ATLAS_HEIGHT = 64.0f;
    constexpr glm::vec2 atlas_offset(0, 31);

	struct Vertex {
		glm::vec3 position;
		glm::vec2 texCoord;
		glm::vec3 normal;
	};

	struct CubeTemplate {
		// Face normal: +Y
		static constexpr std::array<Vertex, 4> topFace{
			// Positions               // TexCoords   // Normals
			Vertex{{0.0f, 1.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}}, // Back-Left
			Vertex{{1.0f, 1.0f, 0.0f}, {1.0f, 0.0f}, {0.0f, 1.0f, 0.0f}}, // Back-Right
			Vertex{{1.0f, 1.0f, 1.0f}, {1.0f, 1.0f}, {0.0f, 1.0f, 0.0f}}, // Front-Right
			Vertex{{0.0f, 1.0f, 1.0f}, {0.0f, 1.0f}, {0.0f, 1.0f, 0.0f}}  // Front-Left
		};

		// Face normal: -Y
		static constexpr std::array<Vertex, 4> botFace{
			Vertex{{0.0f, 0.0f, 0.0f}, {0.0f, 1.0f}, {0.0f, -1.0f, 0.0f}}, // Back-Left
			Vertex{{0.0f, 0.0f, 1.0f}, {0.0f, 0.0f}, {0.0f, -1.0f, 0.0f}}, // Front-Left
			Vertex{{1.0f, 0.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, -1.0f, 0.0f}}, // Front-Right
			Vertex{{1.0f, 0.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, -1.0f, 0.0f}}  // Back-Right
		};

		// Face normal: +Z
		static constexpr std::array<Vertex, 4> frontFace{
			Vertex{{0.0f, 0.0f, 1.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}}, // Bottom-Left
			Vertex{{1.0f, 0.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}}, // Bottom-Right
			Vertex{{1.0f, 1.0f, 1.0f}, {1.0f, 1.0f}, {0.0f, 0.0f, 1.0f}}, // Top-Right
			Vertex{{0.0f, 1.0f, 1.0f}, {0.0f, 1.0f}, {0.0f, 0.0f, 1.0f}}  // Top-Left
		};

		// Face normal: -Z
		static constexpr std::array<Vertex, 4> backFace{
			Vertex{{1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}}, // Bottom-Right
			Vertex{{0.0f, 0.0f, 0.0f}, {1.0f, 0.0f}, {0.0f, 0.0f, -1.0f}}, // Bottom-Left
			Vertex{{0.0f, 1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 0.0f, -1.0f}}, // Top-Left
			Vertex{{1.0f, 1.0f, 0.0f}, {0.0f, 1.0f}, {0.0f, 0.0f, -1.0f}}  // Top-Right
		};

		// Face normal: -X
		static constexpr std::array<Vertex, 4> leftFace{
			Vertex{{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}}, // Bottom-Back
			Vertex{{0.0f, 0.0f, 1.0f}, {1.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}}, // Bottom-Front
			Vertex{{0.0f, 1.0f, 1.0f}, {1.0f, 1.0f}, {-1.0f, 0.0f, 0.0f}}, // Top-Front
			Vertex{{0.0f, 1.0f, 0.0f}, {0.0f, 1.0f}, {-1.0f, 0.0f, 0.0f}}  // Top-Back
		};

		// Face normal: +X
		static constexpr std::array<Vertex, 4> rightFace{
			Vertex{{1.0f, 0.0f, 1.0f}, {0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}}, // Bottom-Front
			Vertex{{1.0f, 0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 0.0f, 0.0f}}, // Bottom-Back
			Vertex{{1.0f, 1.0f, 0.0f}, {1.0f, 1.0f}, {1.0f, 0.0f, 0.0f}}, // Top-Back
			Vertex{{1.0f, 1.0f, 1.0f}, {0.0f, 1.0f}, {1.0f, 0.0f, 0.0f}}  // Top-Front
		};

		// Indices are the same for all faces if vertices are defined with CCW order
		static constexpr std::array<GLuint, 6> faceIndices{
			0, 1, 2,
			0, 2, 3
		};

		static constexpr std::array<Vertex, 24> FullCubeVertex() {
			return {
				// topFace
				topFace[0], topFace[1], topFace[2], topFace[3],
				// bottomFace
				botFace[0], botFace[1], botFace[2], botFace[3],
				// frontFace
				frontFace[0], frontFace[1], frontFace[2], frontFace[3],
				// backFace
				backFace[0], backFace[1], backFace[2], backFace[3],
				// leftFace
				leftFace[0], leftFace[1], leftFace[2], leftFace[3],
				// rightFace
				rightFace[0], rightFace[1], rightFace[2], rightFace[3]
			};
		}

		static constexpr std::array<GLuint, 36> FullCubeIndex() {
			return {
				// topFace
				0, 1, 2,  0, 2, 3,
				// bottomFace
				4, 5, 6,  4, 6, 7,
				// frontFace
				8, 9,10,  8,10,11,
				// backFace
			   12,13,14, 12,14,15,
				// leftFace
			   16,17,18, 16,18,19,
				// rightFace
			   20,21,22, 20,22,23
			};
		}
	};

	enum class BlockType {
		Air,
		Dirt,
		Grass,
		Stone,
		Diamond,
		Gold,
		Pumpkin,
		FirePumpkin,
		Water,
		Sand,
		Snow,
		Log,
		Leaves,
		Sun,
		GrassOn,

		Size,
	};

    // This structure says which texture from the texture atlas lies on the side of voxel
    struct BlockFaceUVs {
        glm::vec2 top;
        glm::vec2 bot;
        glm::vec2 left;
        glm::vec2 right;
        glm::vec2 front;
        glm::vec2 back;
    };

    const std::map<BlockType, BlockFaceUVs> blockUVs{
		{ BlockType::Dirt,  { {17.0f, 53.0f}, {17.0f, 53.0f}, {17.0f, 53.0f}, {17.0f, 53.0f}, {17.0f, 53.0f}, {17.0f, 53.0f} } },
		{ BlockType::Grass, { {21.0f, 58.0f}, {17.0f, 53.0f}, {20.0f, 57.0f}, {20.0f, 57.0f}, {20.0f, 57.0f}, {20.0f, 57.0f} } },
		{ BlockType::Stone, { {3.0f, 55.0f}, {3.0f, 55.0f}, {3.0f, 55.0f}, {3.0f, 55.0f}, {3.0f, 55.0f}, {3.0f, 55.0f} } },
		{ BlockType::Diamond, { {17.0f, 55.0f}, {17.0f, 55.0f}, {17.0f, 55.0f}, {17.0f, 55.0f}, {17.0f, 55.0f}, {17.0f, 55.0f} } },
		{ BlockType::Gold, { {20.0f, 60.0f}, {20.0f, 60.0f}, {20.0f, 60.0f}, {20.0f, 60.0f}, {20.0f, 60.0f}, {20.0f, 60.0f} } },
		{ BlockType::Pumpkin, { {31.0f, 54.0f}, {31.0f, 54.0f}, {31.0f, 56.0f}, {31.0f, 56.0f}, {13.0f, 52.0f}, {31.0f, 56.0f} } },
		{ BlockType::FirePumpkin, { {31.0f, 54.0f}, {31.0f, 54.0f}, {31.0f, 56.0f}, {31.0f, 56.0f}, {23.0f, 62.0f}, {31.0f, 56.0f} } },
		{ BlockType::Water, { {25.0f, 61.0f}, {25.0f, 61.0f}, {25.0f, 61.0f}, {25.0f, 61.0f}, {25.0f, 61.0f}, {25.0f, 61.0f} } },
		{ BlockType::Sand, { {28.0f, 46.0f}, {28.0f, 46.0f}, {28.0f, 46.0f}, {28.0f, 46.0f}, {28.0f, 46.0f}, {28.0f, 46.0f} } },
		{ BlockType::Snow, { {18.0f, 45.0f}, {18.0f, 45.0f}, {18.0f, 45.0f}, {18.0f, 45.0f}, {18.0f, 45.0f}, {18.0f, 45.0f} } },
		{ BlockType::Log, { {28.0f, 56.0f}, {28.0f, 56.0f}, {28.0f, 57.0f}, {28.0f, 57.0f}, {28.0f, 57.0f}, {28.0f, 57.0f}, } },
		{ BlockType::Leaves, { {14.0f, 53.0f}, {14.0f, 53.0f}, {13.0f, 53.0f}, {13.0f, 53.0f}, {13.0f, 53.0f}, {13.0f, 53.0f} } },
		{ BlockType::Sun, { {6.0f, 42.0f}, {6.0f, 42.0f}, {6.0f, 42.0f}, {6.0f, 42.0f}, {6.0f, 42.0f}, {6.0f, 42.0f} } },

		{ BlockType::GrassOn, { {8.0f, 52.0f}, {8.0f, 52.0f}, {8.0f, 52.0f}, {8.0f, 52.0f}, {8.0f, 52.0f}, {8.0f, 52.0f} } },
    };

	const std::unordered_map<BlockType, std::string> BlockNamesMap{
		{ BlockType::Air, "Air" },
		{ BlockType::Dirt, "Dirt"},
		{ BlockType::Grass, "Grass" },
		{ BlockType::Stone, "Stone" },
		{ BlockType::Diamond, "Diamond" },
		{ BlockType::Gold, "Gold" },
		{ BlockType::Pumpkin, "Pumpkin" },
		{ BlockType::FirePumpkin, "Fire Pumpkin" },
		{ BlockType::Water, "Water" },
		{ BlockType::Sand, "Sand" },
		{ BlockType::Snow, "Snow" },
		{ BlockType::Log, "Log" },
		{ BlockType::Leaves, "Leaves" },
		{ BlockType::Sun, "Sun" },
		{ BlockType::GrassOn, "GrassOn" },
	};
}

