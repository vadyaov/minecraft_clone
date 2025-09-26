#pragma once

#include <glm/glm.hpp>

struct GLFWwindow;
class Camera;

namespace minecraft {

	class World;

class Player {
public:
	Player(World* world, Camera* camera);
	~Player();

	void Update(GLFWwindow* window, float dt);
	void SetPosition(const glm::vec3& pos);

	glm::vec3 position() const;
	glm::vec3 velocity() const;
	bool free_fly() const;
	void set_free_fly(bool value);
	bool grounded() const;

private:
	bool AABBCollidesAt(const glm::vec3& p) const;
	void MoveAndCollide(const glm::vec3& d);
	void FlyModeMove(const glm::vec3& d);

	World* _world;
	Camera* _camera;

	glm::vec3 _position;
	glm::vec3 _velocity;

	bool _on_ground;

	float _width;
	float _height;
	float _eye_height;
	float _max_speed;
	float _acceleration;
	float _air_acceleration;
	float _friction;
	float _jump_velocity;
	float _gravity;

	bool _free_fly;
};

} // namespace minecraft


