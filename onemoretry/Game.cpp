#include "Game.h"

#define GLAD_GL_IMPLEMENTATION
#include <glad/glad.h> 
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "Texture.h"
#include "Shader.h"
#include "Camera.h"
#include "Chunk.h"
#include "World.h"
#include "Player.h"
#include "Sun.h"
#include "Crosshair.h"

#include "imgui.h"
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

namespace minecraft {

static void key_callback_trampoline(GLFWwindow* window, int key, int scancode, int action, int mods) {
	auto* self = static_cast<Game*>(glfwGetWindowUserPointer(window));
	self->key_callback(window, key, scancode, action, mods);
}

static void mouse_callback_trampoline(GLFWwindow* window, double xposIn, double yposIn) {
	auto* self = static_cast<Game*>(glfwGetWindowUserPointer(window));
	if (self) self->mouse_callback(window, xposIn, yposIn);
}

static void mouse_button_callback_trampoline(GLFWwindow* window, int button, int action, int mods) {
	auto* self = static_cast<Game*>(glfwGetWindowUserPointer(window));
	if (self) self->mouse_button_callback(window, button, action, mods);
}


struct VoxelHit {
    bool hit = false;
    glm::ivec3 voxel{0};
    glm::ivec3 normal{0};
    float t = 0.0f;
};

template<class IsSolidFn>
VoxelHit RaycastVoxel(const glm::vec3& origin, const glm::vec3& dirIn, float maxDist, IsSolidFn isSolid) {
    glm::vec3 dir = glm::normalize(dirIn);
    auto floori = [](float v){ return (int)std::floor(v); };

    glm::ivec3 v(floori(origin.x), floori(origin.y), floori(origin.z));
    glm::ivec3 step(
        dir.x > 0 ? 1 : (dir.x < 0 ? -1 : 0),
        dir.y > 0 ? 1 : (dir.y < 0 ? -1 : 0),
        dir.z > 0 ? 1 : (dir.z < 0 ? -1 : 0)
    );

    auto INF = std::numeric_limits<float>::infinity();
    auto rayTToBoundary = [&](float o, float d, int vi, int s){
        if (d == 0.0f) return INF;
        float vb = vi + (s > 0 ? 1.0f : 0.0f);
        return (vb - o) / d;
    };
    auto deltaT = [&](float d){ return d == 0.0f ? INF : std::abs(1.0f / d); };

    glm::vec3 tMax(
        rayTToBoundary(origin.x, dir.x, v.x, step.x),
        rayTToBoundary(origin.y, dir.y, v.y, step.y),
        rayTToBoundary(origin.z, dir.z, v.z, step.z)
    );
    glm::vec3 tDelta(deltaT(dir.x), deltaT(dir.y), deltaT(dir.z));

    float t = 0.0f;
    glm::ivec3 enterNormal(0);

    if (isSolid(v)) return {true, v, enterNormal, t};

    while (t <= maxDist) {
        if (tMax.x < tMax.y) {
            if (tMax.x < tMax.z) {
                v.x += step.x; t = tMax.x; tMax.x += tDelta.x; enterNormal = glm::ivec3(-step.x, 0, 0);
            } else {
                v.z += step.z; t = tMax.z; tMax.z += tDelta.z; enterNormal = glm::ivec3(0, 0, -step.z);
            }
        } else {
            if (tMax.y < tMax.z) {
                v.y += step.y; t = tMax.y; tMax.y += tDelta.y; enterNormal = glm::ivec3(0, -step.y, 0);
            } else {
                v.z += step.z; t = tMax.z; tMax.z += tDelta.z; enterNormal = glm::ivec3(0, 0, -step.z);
            }
        }
        if (t > maxDist) break;
        if (isSolid(v)) return {true, v, enterNormal, t};
    }
    return {};
}

	void Game::key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
		if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
			glfwSetWindowShouldClose(window, GLFW_TRUE);
		}

		if (key == GLFW_KEY_TAB && action == GLFW_PRESS) {
			_debug_mode = !_debug_mode;
			if (_debug_mode) {
				glfwSetInputMode(_window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
			}
			else {
				glfwSetInputMode(_window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
			}
		}

		if (key == GLFW_KEY_Q && action == GLFW_PRESS) {
			_selected_block_type = BlockType(static_cast<int>(_selected_block_type) + 1);
			if (_selected_block_type == BlockType::Size) {
				_selected_block_type = BlockType::Air;
			}
		}

		if (key == GLFW_KEY_P && action == GLFW_PRESS) {
			GLint polygonMode[2];
			glGetIntegerv(GL_POLYGON_MODE, polygonMode);

			if (polygonMode[0] == GL_FILL) {
				glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
			}
			else {
				glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
			}
		}
	}

	void Game::mouse_callback(GLFWwindow* window, double xposIn, double yposIn) {
		if (_debug_mode) return;

		glm::vec2 current_pos{ static_cast<float>(xposIn), static_cast<float>(yposIn) };

		if (_first_mouse)
		{
			_last_mouse_pos = current_pos;
			_first_mouse = false;
		}

		// reversed since y-coordinates go from bottom to top
		glm::vec2 offset{ current_pos.x - _last_mouse_pos.x, _last_mouse_pos.y - current_pos.y };
		_last_mouse_pos = current_pos;

		_camera->ProcessMouseMovement(offset.x, offset.y, true);
	}

	void Game::mouse_button_callback(GLFWwindow* /* window */, int button, int action, int mods) {
		if (_debug_mode) return;
		if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)  _g_lmbClicked = true;
		if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS)  _g_rmbClicked = true;
	}

	void Game::InitializeImGui() {
		IMGUI_CHECKVERSION();
		ImGui::CreateContext();
		ImGuiIO& io = ImGui::GetIO(); (void)io;
		io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;

		ImGui_ImplGlfw_InitForOpenGL(_window, true);
		ImGui_ImplOpenGL3_Init("#version 330 core");

		ImGui::StyleColorsDark();

	}


	Game::Game(int view_radius) :
		_texture_atlas{ nullptr },
		_main_shader{ nullptr },
		_camera{ std::unique_ptr<Camera>(new Camera(glm::vec3(0.0f, minecraft::CHUNK_HEIGHT, 0.0f))) },
		_window{ nullptr },
		_last_mouse_pos{ WINDOW_HEIGHT / 2, WINDOW_HEIGHT / 2 },
		_first_mouse{ true },
		_delta_time{ 0.0f },
		_last_frame{ 0.0f },
		_g_lmbClicked{ false },
		_g_rmbClicked{ false },
		_current_pl_chunk{ floor(_camera->Position.x / CHUNK_WIDTH), floor(_camera->Position.z / CHUNK_DEPTH)},
		_view_radius{ view_radius },
		_world{ std::unique_ptr<World>(new World(_current_pl_chunk, _view_radius))},
		_crosshair{nullptr},
		_debug_mode{false},
		_light{true},
		_selected_block_type{BlockType::Dirt}
	{
		glfwSetErrorCallback([](int error_code, const char* desc) {
			std::cout << "Error: " << desc << std::endl;
			});
		if (!glfwInit()) {
			exit(EXIT_FAILURE);
		}

		glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
		glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
		glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
		glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif // __APPLE__

		/* Create a windowed mode window and its OpenGL context */
		_window = glfwCreateWindow(static_cast<int>(WINDOW_WIDTH), static_cast<int>(WINDOW_HEIGHT), "Moe Govno", NULL, NULL);
		if (!_window) {
			glfwTerminate();
			exit(EXIT_FAILURE);
		}

		// Defining a monitor
		GLFWmonitor* monitor = glfwGetPrimaryMonitor();
		const GLFWvidmode* mode = glfwGetVideoMode(monitor);
		// Putting it in the centre
		glfwSetWindowPos(_window, mode->width / 4, mode->height / 5);

		glfwSetInputMode(_window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
		if (glfwRawMouseMotionSupported())
			glfwSetInputMode(_window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);

		glfwSetWindowUserPointer(_window, this);
		glfwSetKeyCallback(_window, key_callback_trampoline);
		glfwSetCursorPosCallback(_window, mouse_callback_trampoline);
		glfwSetMouseButtonCallback(_window, mouse_button_callback_trampoline);

		/* Make the window's context current */
		glfwMakeContextCurrent(_window);
		if (!gladLoadGL()) {
			std::cout << "Error: failed to initialize OpenGL context." << std::endl;
			exit(EXIT_FAILURE);
		}

		_texture_atlas = std::make_unique<Texture>("C:/Users/VAMya/trash/Downloads/atlas1.png", GL_TEXTURE_2D, GL_RGBA);
		_main_shader = std::make_unique<Shader>("G:/voxel.proj/onemoretry/onemoretry/shader.vert.glsl", "G:/voxel.proj/onemoretry/onemoretry/shader.frag.glsl");
		_crosshair = std::make_unique<Crosshair>();
		_player = std::make_unique<Player>(_world.get(), _camera.get());
		_sun = std::make_unique<Sun>(1200.0f, 800.0f, 270.0f, 0.0f);

		InitializeImGui();

		glfwSwapInterval(1);

		glfwSetFramebufferSizeCallback(_window, [](GLFWwindow* window, int width, int height) -> void { glViewport(0, 0, width, height); });
	}

	Game::~Game() {
		ImGui_ImplOpenGL3_Shutdown();
		ImGui_ImplGlfw_Shutdown();
		ImGui::DestroyContext();
		glfwTerminate();
	}

	void Game::Run() {
		glEnable(GL_DEPTH_TEST);
		// glEnable(GL_BLEND);

		while (!glfwWindowShouldClose(_window)) {
			glClearColor(135.0f / 255.0f, 206.0f / 255.0f, 235.0f / 255.0f, 1.0f);
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

			float currentFrame = glfwGetTime();
			_delta_time = currentFrame - _last_frame;
			_last_frame = currentFrame;

			if (!_debug_mode) {
				// ImGui::SetKeyboardFocusHere(-1);
				_player->Update(_window, _delta_time);
				_sun->Update(_delta_time);
			}

			ImGui_ImplOpenGL3_NewFrame();
			ImGui_ImplGlfw_NewFrame();
			ImGui::NewFrame();

			glm::ivec2 currentChunk = WorldToChunk(static_cast<int>(_camera->Position.x), static_cast<int>(_camera->Position.z));
			bool playerChunkChanged = (currentChunk.x != _current_pl_chunk.x || currentChunk.y != _current_pl_chunk.y);

			if (playerChunkChanged) {
				_world->Update(currentChunk);
				_current_pl_chunk = currentChunk;
			}

			// ray.update(camera.Position, glm::vec3(0.0f, -1.0f, 0.0f));

			_main_shader->use();
			_main_shader->setVec3("lightColor", glm::vec3(1.0f));
			_main_shader->setVec3("viewPos", _camera->Position);
			_main_shader->setBool("lightEnabled", _light);

			glm::vec3 sunDirToScene = glm::normalize(_sun->direction());
			_main_shader->setVec3("u_SunDir", sunDirToScene);

			glm::mat4 view = _camera->GetViewMatrix();
			_main_shader->setMatrix4f("view", view);

			glm::mat4 projection = glm::perspective(glm::radians(45.0f), WINDOW_WIDTH / WINDOW_HEIGHT, 0.1f, 1000.0f);
			_main_shader->setMatrix4f("projection", projection);

			_texture_atlas->bind(GL_TEXTURE0);

			_world->Draw(_main_shader.get());
			_crosshair->Draw(_window);
			_sun->draw(view, projection, _camera->Position);

			bool doL = std::exchange(_g_lmbClicked, false);
			bool doR = std::exchange(_g_rmbClicked, false);

			if (doL || doR) {
				float maxDist = 6.0f;
				auto isSolid = [&](const glm::ivec3& p) {
					auto t = _world->GetBlockWorld(p.x, p.y, p.z);
					return kBlockProps.at(t).solid;
				};
				auto hit = RaycastVoxel(_camera->Position, _camera->Front, maxDist, isSolid);
				if (hit.hit) {
					if (doL) {
						_world->SetBlockWorld(hit.voxel.x, hit.voxel.y, hit.voxel.z, minecraft::BlockType::Air);
					} else if (doR) {
						glm::ivec3 place = hit.voxel + hit.normal;
						if (!isSolid(place)) _world->SetBlockWorld(place.x, place.y, place.z, _selected_block_type);
					}
				}
			}
			// ray.draw(view, projection , false);

			// UI
			ImGui::Begin("Debug Info");
			ImGui::Text("Camera Position: X: %.2f, Y: %.2f, Z: %.2f", _camera->Position.x, _camera->Position.y, _camera->Position.z);
			ImGui::Text("Camera Front: X: %.2f, Y: %.2f, Z: %.2f", _camera->Front.x, _camera->Front.y, _camera->Front.z);
			ImGui::Text("Player Pos: X: %.2f Y: %.2f Z: %.2f", _player->position().x, _player->position().y, _player->position().z);
			// ImGui::Text("Sun Pos: X: %.2f Y: %.2f Z: %.2f", _sun->position().x, _sun->position().y, _sun->position().z);
			_day_length = _sun->period() / 60.0f;
            ImGui::InputFloat("Day Len (min)", &_day_length, 0.5f, 20.0f, "%.1f");
			_sun->setPeriod(_day_length * 60.0f);
			ImGui::Text("Grounded: %s", _player->grounded() ? "Yes" : "No");
			bool player_free_fly = _player->free_fly();
			ImGui::Checkbox("Fly Mode", &player_free_fly);
			_player->set_free_fly(player_free_fly);
			ImGui::Checkbox("Light", &_light);
			ImGui::Text("Current Chunk Grid: X: %d, Z: %d", currentChunk.x, currentChunk.y);
			ImGui::Text("Total Chunks: %u", _world->ChunkCount());
			ImGui::Text("Cached Chunks: %u", _world->CachedChunkCount());
			if (ImGui::BeginCombo("Block type", BlockNamesMap.at(_selected_block_type).data())) {
				for (const auto& [type, name] : BlockNamesMap) {
					const bool is_selected = (type == _selected_block_type);
					if (ImGui::Selectable(name.data(), is_selected)) {
						_selected_block_type = type;
					}

					if (is_selected)
						ImGui::SetItemDefaultFocus();
				}
				ImGui::EndCombo();
			}
			ImGui::End();

			ImGui::Render();
			ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

			glfwSwapBuffers(_window);
			glfwPollEvents();
		}
	}
}
