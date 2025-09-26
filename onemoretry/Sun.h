#pragma once
#include "Block.h"
#include "Shader.h"
#include <glad/glad.h>
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/scalar_constants.hpp>
#include <glm/ext/vector_float3.hpp>
#include <glm/trigonometric.hpp>
#include <vector>
#include <memory>


namespace minecraft {


	class Sun {
	public:
    Sun(float dayPeriodSeconds, float radius, float azimuthDeg = 90.0f, float inclinationDeg = 0.0f)
    : _period(dayPeriodSeconds), _radius(radius) {
        _omega = glm::two_pi<float>() / _period;
        _azimuth = glm::radians(azimuthDeg);     // направление восток-запад
        _inclination = glm::radians(inclinationDeg); // наклон (сезоны)

		_vertices = CubeTemplate::FullCubeVertex();
		_indices = CubeTemplate::FullCubeIndex();

		glm::vec2 uvScale = glm::vec2(1.0f / ATLAS_WIDTH, 1.0f / ATLAS_HEIGHT);
		const auto& uvs = blockUVs.at(BlockType::Sun);
		int faceOffset = 0;
		for (int faceOffset = 0; faceOffset < 6; faceOffset++) {
			glm::vec2 uvOffset;
			switch (faceOffset) {
				case 0: {
					uvOffset = uvs.top;
					break;
				}
				case 1: {
					uvOffset = uvs.bot;
					break;
				}
				case 2: {
					uvOffset = uvs.front;
					break;
				}
				case 3: {
					uvOffset = uvs.back;
					break;
				}
				case 4: {
					uvOffset = uvs.left;
					break;
				}
				case 5: {
					uvOffset = uvs.right;
					break;
				}
			}
			uvOffset *= uvScale;
			for (int i = 0; i < 4; i++) {
				Vertex& v = _vertices[4 * faceOffset + i];
				v.texCoord *= uvScale;
				v.texCoord += uvOffset;
			}
		}

		_shader = std::make_unique<Shader>("G:/voxel.proj/onemoretry/onemoretry/sun.vert.glsl", "G:/voxel.proj/onemoretry/onemoretry/sun.frag.glsl");

        setupGL();
    }

		~Sun() {
			if (VAO) glDeleteVertexArrays(1, &VAO);
			if (EBO) glDeleteBuffers(1, &EBO);
			if (VBO) glDeleteBuffers(1, &VBO);
		}

		void Update(float dt) {
			_time = std::fmod(_time + dt, _period);
			float t = _time / _period;                   // [0..1)
			float theta = glm::two_pi<float>() * t;      // полный оборот за сутки

			float elevation = glm::sin(theta);           // -1..1
			float az = theta + _azimuth;                 // азимутальный угол

			float r = cos(asin(elevation));              // проекция на XZ
			_dir.x = r * cos(az);
			_dir.y = elevation;                          // высота
			_dir.z = r * sin(az);

			glm::mat4 rot = glm::rotate(glm::mat4(1.0f), _inclination, glm::vec3(0,0,1));
			_dir = glm::normalize(glm::vec3(rot * glm::vec4(_dir, 0.0f)));
		}

		void setPeriod(float period) {
			_period = period;
			_omega = glm::two_pi<float>() / period;
		}

		const glm::vec3& direction() const { return _dir; }

		float period() const { return _period; }

		void draw(const glm::mat4& view, const glm::mat4& proj, const glm::vec3& camPos) {
			glm::vec3 pos = camPos + _dir * _radius;

			glm::mat4 model(1.0f);
			model = glm::translate(model, pos);
			model = glm::scale(model, glm::vec3(50.0f));

			_shader->use();
			_shader->setMatrix4f("view", view);
			_shader->setMatrix4f("projection", proj);
			_shader->setMatrix4f("model", model);

			glBindVertexArray(VAO);
			glDrawElements(GL_TRIANGLES, _indices.size(), GL_UNSIGNED_INT, 0);
			glBindVertexArray(0);
			glUseProgram(0);
		}

	private:
		void setupGL() {
			glGenVertexArrays(1, &VAO);
			glGenBuffers(1, &VBO);
			glGenBuffers(1, &EBO);

			glBindVertexArray(VAO);
			glBindBuffer(GL_ARRAY_BUFFER, VBO);
			glBufferData(GL_ARRAY_BUFFER, _vertices.size() * sizeof(Vertex), _vertices.data(), GL_STATIC_DRAW);

			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
			glBufferData(GL_ELEMENT_ARRAY_BUFFER, _indices.size() * sizeof(GLuint), _indices.data(), GL_STATIC_DRAW);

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

		GLuint VBO, EBO, VAO;

		std::array<Vertex, 24> _vertices;
		std::array<GLuint, 36> _indices;

		std::unique_ptr<Shader> _shader;

		float _period = 1200.0f;
		float _omega = 0.0f;
		float _time = 0.0f;
		float _radius = 500.0f;

		float _azimuth = 0.0f;     // в плане XZ
		float _inclination = 0.0f; // наклон орбиты
		glm::vec3 _dir = {0,1,0};
	};

} // namespce minecraft

