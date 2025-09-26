#include "Player.h"
#include "World.h"
#include "Camera.h"
#include "Block.h"
#include "Chunk.h"
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>

namespace minecraft {
	Player::Player(World* world, Camera* camera) :
		_world(world), _camera(camera),
		_position(0.0f, CHUNK_HEIGHT + 4.0f, 0.0f),
		_velocity(0.0f),
		_on_ground(false),
		_width(0.6f),
		_height(1.8f),
		_eye_height(1.62f),
		_max_speed(10.0f),
		_acceleration(30.0f),
		_air_acceleration(6.0f),
		_friction(10.0f),
		_jump_velocity(6.7f),
		_gravity(-20.0f),
		_free_fly(false)
	{
	}

	Player::~Player() {
	}

	void Player::Update(GLFWwindow* window, float dt) {
		glm::vec2 moveInput{ 0.0f, 0.0f };
		if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) moveInput.y += 1.0f;
		if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) moveInput.y -= 1.0f;
		if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) moveInput.x += 1.0f;
		if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) moveInput.x -= 1.0f;

		float sprint = (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) ? 1.5f : 1.0f;
		float crouch = (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS) ? 0.6f : 1.0f;

		float targetSpeed = _max_speed * sprint * crouch;

		assert(_camera != nullptr);

		glm::vec3 fwd = _free_fly
			? glm::normalize(_camera->Front)
			: glm::normalize(glm::vec3(_camera->Front.x, 0, _camera->Front.z));
		glm::vec3 right = glm::normalize(glm::cross(fwd, glm::vec3(0, 1, 0)));

		glm::vec3 wishDir = glm::normalize(fwd * moveInput.y + right * moveInput.x);
		if (!_free_fly) {
			wishDir.y = 0.0f;
		}
		if (std::isnan(wishDir.x)) wishDir = glm::vec3(0);

		if (_free_fly) {
			_velocity = wishDir * targetSpeed;
			FlyModeMove(_velocity * dt);
		}
		else {
			glm::vec2 xzVelo(_velocity.x, _velocity.z);
			glm::vec2 xzTargetVelo = glm::vec2(wishDir.x * targetSpeed, wishDir.z * targetSpeed);
			glm::vec2 deltaVelo = xzTargetVelo - xzVelo;
			float acceleration = _on_ground ? _acceleration : _air_acceleration;
			float maxDelta = acceleration * dt;
			float len = glm::length(deltaVelo);
			if (len > maxDelta) deltaVelo *= (maxDelta / std::max(len, 1e-6f));
			xzVelo += deltaVelo;

			if (_on_ground && moveInput == glm::vec2(0)) {
				float speed = glm::length(xzVelo);
				float drop = std::min(speed, _friction * dt);
				if (speed > 1e-4f) xzVelo *= (1.0f - drop / speed);
			}

			_velocity.x = xzVelo.x;
			_velocity.z = xzVelo.y;

			if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS && _on_ground) {
				_velocity.y = _jump_velocity;
				_on_ground = false;
			}

			_velocity.y += _gravity * dt;
			if (_velocity.y < -50.0f) _velocity.y = -50.0f;

			MoveAndCollide(_velocity * dt);
		}

		_camera->Position = _position + glm::vec3(0, _eye_height, 0);
	}

	void Player::SetPosition(const glm::vec3& pos) {
		_position = pos;
		if (_camera) {
			_camera->Position = _position + glm::vec3(0.0f, _eye_height, 0.0f);
		}
	}

	glm::vec3 Player::position() const {
		return _position;
	}

	glm::vec3 Player::velocity() const {
		return _velocity;
	}

	bool Player::grounded() const {
		return _on_ground;
	}

	bool Player::free_fly() const {
		return _free_fly;
	}

	void Player::set_free_fly(bool value) {
		if (_free_fly == value) return;

		_free_fly = value;
	}

	bool Player::AABBCollidesAt(const glm::vec3& p) const {
		float half = _width * 0.5f;
		float minX = p.x - half, maxX = p.x + half;
		float minY = p.y,        maxY = p.y + _height;
		float minZ = p.z - half, maxZ = p.z + half;

		int x0 = (int)std::floor(minX), x1 = (int)std::floor(maxX);
		int y0 = (int)std::floor(minY), y1 = (int)std::floor(maxY);
		int z0 = (int)std::floor(minZ), z1 = (int)std::floor(maxZ);

		auto isSolid = [&](const glm::ivec3& p){ return _world->GetBlockWorld(p.x, p.y, p.z) != minecraft::BlockType::Air; };
		for (int y = y0; y <= y1; ++y)
			for (int x = x0; x <= x1; ++x)
				for (int z = z0; z <= z1; ++z)
					if (isSolid({x, y, z})) return true;

		return false;
	}

	void Player::FlyModeMove(const glm::vec3& d) {
		_position += d;
	}

	void Player::MoveAndCollide(const glm::vec3& d) {
		_on_ground = false;

		if (d.x != 0.0f) {
			glm::vec3 p = _position;
			p.x += d.x;
			if (AABBCollidesAt(p)) {
				float half = _width * 0.5f;
				if (d.x > 0.0f) {
					int wall = (int)std::floor(p.x + half);
					p.x = wall - half - 1e-4f;
				} else {
					int wall = (int)std::floor(p.x - half);
					p.x = wall + 1.0f + half + 1e-4f;
				}
				_velocity.x = 0.0f;
			}
			_position.x = p.x;
		}

		if (d.y != 0.0f) {
			glm::vec3 p = _position;
			p.y += d.y;
			if (AABBCollidesAt(p)) {
				if (d.y > 0.0f) {
					int ceilY = (int)std::floor(p.y + _height);
					p.y = ceilY - _height - 1e-4f;
				} else {
					int floorY = (int)std::floor(p.y);
					p.y = floorY + 1.0f + 1e-4f;
					_on_ground = true;
				}
				_velocity.y = 0.0f;
			}
			_position.y = p.y;
		}

		if (d.z != 0.0f) {
			glm::vec3 p = _position;
			p.z += d.z;
			if (AABBCollidesAt(p)) {
				float half = _width * 0.5f;
				if (d.z > 0.0f) {
					int wall = (int)std::floor(p.z + half);
					p.z = wall - half - 1e-4f;
				} else {
					int wall = (int)std::floor(p.z - half);
					p.z = wall + 1.0f + half + 1e-4f;
				}
				_velocity.z = 0.0f;
			}
			_position.z = p.z;
		}
	}

} // namespace minecraft
