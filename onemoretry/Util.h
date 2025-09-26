#pragma once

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

