#pragma once

#include "Block.h"

#include <memory>
#include <string>

#include <glm/glm.hpp>

struct GLFWwindow;
class Camera;
class Shader;
class Texture;
class Crosshair;

namespace minecraft {

	class World;
	class Player;
	class Sun;
	struct Chunk;


	class Game {
	public:
		static constexpr float WINDOW_WIDTH = 1280.0f;
		static constexpr float WINDOW_HEIGHT = 720.0f;

		Game(int view_radius);
		~Game();

		void Run();

	private:
		friend void key_callback_trampoline(GLFWwindow* window, int key, int scancode, int action, int mods);
		friend void mouse_callback_trampoline(GLFWwindow* window, double xposIn, double yposIn);
		friend void mouse_button_callback_trampoline(GLFWwindow* /* window */, int button, int action, int mods);

		void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods);
		void mouse_callback(GLFWwindow* window, double xposIn, double yposIn);
		void mouse_button_callback(GLFWwindow* /* window */, int button, int action, int mods);

		void InitializeImGui();

		std::unique_ptr<Texture> _texture_atlas;
		std::unique_ptr<Shader> _main_shader;
		std::unique_ptr<Camera> _camera;

		GLFWwindow* _window;

		glm::vec2 _last_mouse_pos;
		bool _first_mouse;

		// Time between current frame and last frame
		float _delta_time;
		// Time of last frame
		float _last_frame;

		bool _g_lmbClicked = false;
		bool _g_rmbClicked = false;

		glm::ivec2 _current_pl_chunk;
		int _view_radius;

		// It can be inside vector if every object will be something like derived from Drawable or smth
		std::unique_ptr<World> _world;
		std::unique_ptr<Crosshair> _crosshair;

		bool _debug_mode;
		bool _light;

		BlockType _selected_block_type;

		// isn't player a part of world?
		std::unique_ptr<Player> _player;

		// isn't sun a part of world?
		std::unique_ptr<Sun> _sun;
		float _day_length;
	};

}
