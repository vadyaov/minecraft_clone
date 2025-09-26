#pragma once

#include "Shader.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/gtc/matrix_transform.hpp>

class Crosshair {
public:
	Crosshair() : shader("G:/voxel.proj/onemoretry/onemoretry/crosshair.vert.glsl", "G:/voxel.proj/onemoretry/onemoretry/crosshair.frag.glsl") {
		setupGL();
	}

	void Draw(GLFWwindow* window) {
		int w = 0, h = 0; glfwGetFramebufferSize(window, &w, &h);
		float cx = 0.5 * w, cy = 0.5f * h, len = 10.0f, gap = 2.0f;
		float px[16] = {
			cx - gap - len,cy, cx - gap,cy,
			cx + gap,cy,    cx + gap + len,cy,
			cx,cy - gap - len, cx,cy - gap,
			cx,cy + gap,     cx,cy + gap + len
		};
		float ndc[16];
		for (int i = 0; i < 8; ++i) {
			ndc[2 * i + 0] = 2.0f * (px[2 * i + 0] / w) - 1.0f;
			ndc[2 * i + 1] = 2.0f * (px[2 * i + 1] / h) - 1.0f;
		}
		GLboolean depth = glIsEnabled(GL_DEPTH_TEST);
		glDisable(GL_DEPTH_TEST);
		shader.use();
		shader.setVec4("uColor", glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
		glBindVertexArray(VAO);
		glBindBuffer(GL_ARRAY_BUFFER, VBO);
		glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(ndc), ndc);
		glLineWidth(1.0f);
		glDrawArrays(GL_LINES, 0, 8);
		glBindVertexArray(0);
		if (depth) glEnable(GL_DEPTH_TEST);
		glUseProgram(0);
	}

private:
	void setupGL() {
		glGenVertexArrays(1, &VAO);
		glGenBuffers(1, &VBO);
		glBindVertexArray(VAO);
		glBindBuffer(GL_ARRAY_BUFFER, VBO);
		glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 16, nullptr, GL_DYNAMIC_DRAW);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);
		glBindVertexArray(0);
	}

	GLuint VAO;
	GLuint VBO;

	Shader shader;
};
