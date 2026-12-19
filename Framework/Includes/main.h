// Framework.h : Include file for standard system include files,
// or project specific include files.

#pragma once

#include <limits> // Checks index overflows
#include <cstring> // Copy geometry into GPU memory
#include <string>

#define DOCTEST_CONFIG_IMPLEMENT
#include <iostream>
#include <doctest/doctest.h>
#include <Camera.h>
#include "ECS.h"
#include <RenderCoreV2.hpp>
#include <RootPointer.h>
#include <BumpAlloc.hpp>
#include <Math.hpp>
#include <optional>

constexpr float pi = 3.14159265358979323846f;
constexpr uint64_t dataHeapSize = 1024 * 1024;
constexpr float radiansPerFrame = 0.5f * pi / 180.0f;


void mouseCallback(GLFWwindow* window, double xpos, double ypos);

struct Renderer {
	GLFWwindow* window = nullptr;
	core::Device* device = nullptr;
	core::PSO* defaultPSO = nullptr;
	core::TimelinePoint latestCompletion{};
	core::CommandPool* commandPools[2]{};
	core::GpuHeap dataHeap{};
	std::optional<core::BumpAllocator> dataAllocator;
	core::GpuCpuRange<core::byte> frameRanges[2]{};
	core::RenderView* depthRenderView = nullptr;

	void init() {
		using namespace core;

		glfwInit();
		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
		window = glfwCreateWindow(1280, 720, "Framework", nullptr, nullptr);
		glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
		glfwSetCursorPosCallback(window, mouseCallback);

		device = createDevice({ .window = window, .swapchainFormat = Format::bgra8_srgb }).newDevice;

		std::vector<char> vertexShader = readShader("cube.vert.spv", "");
		std::vector<char> fragmentShader = readShader("cube.frag.spv", "");

		GraphicsPSODesc graphicsPSODesc;
		graphicsPSODesc.vertex.code = vertexShader;
		graphicsPSODesc.vertex.entryPoint = "vertexMain";
		graphicsPSODesc.fragment.code = fragmentShader;
		graphicsPSODesc.fragment.entryPoint = "fragmentMain";
		graphicsPSODesc.depthFormat = Format::d32_float;
		graphicsPSODesc.rasterization = { .cull = CullMode::clockwise };
		graphicsPSODesc.colorTargets = { { .format = Format::bgra8_srgb } };

		defaultPSO = createGraphicsPSO(device, graphicsPSODesc);
		latestCompletion = { .semaphore = createTimelineSemaphore(device) };

		commandPools[0] = createCommandPool(device);
		commandPools[1] = createCommandPool(device);

		dataHeap = createGpuHeap(device, dataHeapSize);
		dataAllocator.emplace(dataHeap.range);

		frameRanges[0] = dataAllocator->allocate(4096);
		frameRanges[1] = dataAllocator->allocate(4096);
	}

	template<typename UpdateFn>
	void run(Context& ecs, UpdateFn&& onUpdate, Camera& camera) {
		using namespace core;

		uint64_t frameIndex = 0;
		/*
		const float4x4 view = math::look_at_rh(
			{ .x = 0.0f, .y = 3.0f, .z = 5.0f },
			{ .x = 0.0f, .y = 0.0f, .z = 0.0f },
			{ .x = 0.0f, .y = 1.0f, .z = 0.0f });
		*/
		// Tracks the previous frame time for delta time calculations, intitial camera state
		double lastFrame = glfwGetTime();
		const Camera initialCamera = camera;

		while (!glfwWindowShouldClose(window)) {
			glfwPollEvents();
			if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
				glfwSetWindowShouldClose(window, true);

			// Calculates the time between frames, intital camera state
			double currentFrame = glfwGetTime();
			float deltaTime = static_cast<float>(currentFrame - lastFrame);
			lastFrame = currentFrame;

			// Keyboard input processing for camera translation
			if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
				camera.processKeyboard(CameraMovement::FORWARD, deltaTime);
			if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
				camera.processKeyboard(CameraMovement::BACKWARD, deltaTime);
			if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
				camera.processKeyboard(CameraMovement::LEFT, deltaTime);
			if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
				camera.processKeyboard(CameraMovement::RIGHT, deltaTime);
			if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
				camera.processKeyboard(CameraMovement::UP, deltaTime);
			if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS)
				camera.processKeyboard(CameraMovement::DOWN, deltaTime);
			if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS)
				camera = initialCamera;

			onUpdate(ecs, frameIndex++);
			UpdateAllTransforms(ecs);

			if (latestCompletion.value >= 2)
				waitTimeline({ .semaphore = latestCompletion.semaphore, .value = latestCompletion.value - 1 });

			BumpAllocator frameData(frameRanges[latestCompletion.value % 2]);
			CommandPool* commandPool = commandPools[latestCompletion.value % 2];
			resetCommandPool(commandPool);

			CommandBuffer* commands = beginCommands(commandPool);
			const SwapchainFrame frame = acquire(commands);
			if (!frame.renderView)
				continue;

			barrier(commands,
				Stage::depth_stencil_tests, Access::depth_stencil_write,
				Stage::depth_stencil_tests, Access::depth_stencil_write);

			gpuBeginRenderPass(commands, {
				.colors = { {
					.renderView = frame.renderView,
					.load = LoadOp::clear,
					.clear = { .r = 0.2f, .g = 0.2f, .b = 0.2f, .a = 0.2f },
				} },
				.depth = {
					.renderView = depthRenderView,
					.load = LoadOp::clear,
					.store = StoreOp::discard,
				},
				});

			setDepthStencil(commands, { .depthTest = true, .depthWrite = true });

			float4x4 projection = math::perspective_rh_zo(45.0f * pi / 180.0f,
				float(frame.extent.x) / float(frame.extent.y), 0.1f, 100.0f);
			projection[1][1] *= -1.0f; // Corrects Vulkan's inverted Y-axis

			// Gets the camera's position and viewing direction
			glm::vec3 position = camera.getPosition();
			glm::vec3 target = position + camera.getFront();
			// Updates camera view at each frame
			const float4x4 view = math::look_at_rh({ .x = position.x, .y = position.y, .z = position.z }, { .x = target.x, .y = target.y, .z = target.z },
			{ .x = 0.0f, .y = 1.0f, .z = 0.0f });

			RenderModels(ecs, commands, frameData, projection * view, defaultPSO);

			gpuEndRenderPass(commands);
			endCommands(commands);

			latestCompletion.value++;
			submitAndPresent(device, { .commands = { commands }, .completion = latestCompletion });
		}
	}

	void cleanup() {
		using namespace core;

		waitIdle(device);
		destroyCommandPool(commandPools[1]);
		destroyCommandPool(commandPools[0]);
		destroyBuffers(device);
		destroyTimelineSemaphore(latestCompletion.semaphore);
		destroyPso(defaultPSO);
		destroyRenderView(depthRenderView);
		destroyDevice(device);

		glfwDestroyWindow(window);
		glfwTerminate();
	}
};


// Basic methods for GLFW window creation

//constexpr Cube cubeVerts[] =
//{
//		{ .vertices = { .x = -1.0f, .y = -1.0f, .z = -1.0f, .w = 1.0f }, .uv = { .x = 0.0f, .y = 1.0f } },
//		{ .vertices = { .x = -1.0f, .y = -1.0f, .z = 1.0f, .w = 1.0f }, .uv = { .x = 1.0f, .y = 1.0f } },
//		{ .vertices = { .x = -1.0f, .y = 1.0f, .z = 1.0f, .w = 1.0f }, .uv = { .x = 1.0f, .y = 0.0f } },
//		{ .vertices = { .x = -1.0f, .y = 1.0f, .z = -1.0f, .w = 1.0f }, .uv = { .x = 0.0f, .y = 0.0f } },
//
//		{ .vertices = { .x = -1.0f, .y = -1.0f, .z = -1.0f, .w = 1.0f }, .uv = { .x = 1.0f, .y = 1.0f } },
//		{ .vertices = { .x = -1.0f, .y = 1.0f, .z = -1.0f, .w = 1.0f }, .uv = { .x = 1.0f, .y = 0.0f } },
//		{ .vertices = { .x = 1.0f, .y = 1.0f, .z = -1.0f, .w = 1.0f }, .uv = { .x = 0.0f, .y = 0.0f } },
//		{ .vertices = { .x = 1.0f, .y = -1.0f, .z = -1.0f, .w = 1.0f }, .uv = { .x = 0.0f, .y = 1.0f } },
//
//		{ .vertices = { .x = -1.0f, .y = -1.0f, .z = -1.0f, .w = 1.0f }, .uv = { .x = 1.0f, .y = 0.0f } },
//		{ .vertices = { .x = 1.0f, .y = -1.0f, .z = -1.0f, .w = 1.0f }, .uv = { .x = 1.0f, .y = 1.0f } },
//		{ .vertices = { .x = 1.0f, .y = -1.0f, .z = 1.0f, .w = 1.0f }, .uv = { .x = 0.0f, .y = 1.0f } },
//		{ .vertices = { .x = -1.0f, .y = -1.0f, .z = 1.0f, .w = 1.0f }, .uv = { .x = 0.0f, .y = 0.0f } },
//
//		{ .vertices = { .x = -1.0f, .y = 1.0f, .z = -1.0f, .w = 1.0f }, .uv = { .x = 1.0f, .y = 0.0f } },
//		{ .vertices = { .x = -1.0f, .y = 1.0f, .z = 1.0f, .w = 1.0f }, .uv = { .x = 0.0f, .y = 0.0f } },
//		{ .vertices = { .x = 1.0f, .y = 1.0f, .z = 1.0f, .w = 1.0f }, .uv = { .x = 0.0f, .y = 1.0f } },
//		{ .vertices = { .x = 1.0f, .y = 1.0f, .z = -1.0f, .w = 1.0f }, .uv = { .x = 1.0f, .y = 1.0f } },
//
//		{ .vertices = { .x = 1.0f, .y = 1.0f, .z = -1.0f, .w = 1.0f }, .uv = { .x = 1.0f, .y = 0.0f } },
//		{ .vertices = { .x = 1.0f, .y = 1.0f, .z = 1.0f, .w = 1.0f }, .uv = { .x = 0.0f, .y = 0.0f } },
//		{ .vertices = { .x = 1.0f, .y = -1.0f, .z = 1.0f, .w = 1.0f }, .uv = { .x = 0.0f, .y = 1.0f } },
//		{ .vertices = { .x = 1.0f, .y = -1.0f, .z = -1.0f, .w = 1.0f }, .uv = { .x = 1.0f, .y = 1.0f } },
//
//		{ .vertices = { .x = -1.0f, .y = -1.0f, .z = 1.0f, .w = 1.0f }, .uv = { .x = 0.0f, .y = 1.0f } },
//		{ .vertices = { .x = 1.0f, .y = -1.0f, .z = 1.0f, .w = 1.0f }, .uv = { .x = 1.0f, .y = 1.0f } },
//		{ .vertices = { .x = 1.0f, .y = 1.0f, .z = 1.0f, .w = 1.0f }, .uv = { .x = 1.0f, .y = 0.0f } },
//		{ .vertices = { .x = -1.0f, .y = 1.0f, .z = 1.0f, .w = 1.0f }, .uv = { .x = 0.0f, .y = 0.0f } },
//};

constexpr CubeVertex cube_vertices[] = {
		{ .position = { .x = -1.0f, .y = -1.0f, .z = -1.0f, .w = 1.0f }, .uv = { .x = 0.0f, .y = 1.0f } },
		{ .position = { .x = -1.0f, .y = -1.0f, .z = 1.0f, .w = 1.0f }, .uv = { .x = 1.0f, .y = 1.0f } },
		{ .position = { .x = -1.0f, .y = 1.0f, .z = 1.0f, .w = 1.0f }, .uv = { .x = 1.0f, .y = 0.0f } },
		{ .position = { .x = -1.0f, .y = 1.0f, .z = -1.0f, .w = 1.0f }, .uv = { .x = 0.0f, .y = 0.0f } },

		{ .position = { .x = -1.0f, .y = -1.0f, .z = -1.0f, .w = 1.0f }, .uv = { .x = 1.0f, .y = 1.0f } },
		{ .position = { .x = -1.0f, .y = 1.0f, .z = -1.0f, .w = 1.0f }, .uv = { .x = 1.0f, .y = 0.0f } },
		{ .position = { .x = 1.0f, .y = 1.0f, .z = -1.0f, .w = 1.0f }, .uv = { .x = 0.0f, .y = 0.0f } },
		{ .position = { .x = 1.0f, .y = -1.0f, .z = -1.0f, .w = 1.0f }, .uv = { .x = 0.0f, .y = 1.0f } },

		{ .position = { .x = -1.0f, .y = -1.0f, .z = -1.0f, .w = 1.0f }, .uv = { .x = 1.0f, .y = 0.0f } },
		{ .position = { .x = 1.0f, .y = -1.0f, .z = -1.0f, .w = 1.0f }, .uv = { .x = 1.0f, .y = 1.0f } },
		{ .position = { .x = 1.0f, .y = -1.0f, .z = 1.0f, .w = 1.0f }, .uv = { .x = 0.0f, .y = 1.0f } },
		{ .position = { .x = -1.0f, .y = -1.0f, .z = 1.0f, .w = 1.0f }, .uv = { .x = 0.0f, .y = 0.0f } },

		{ .position = { .x = -1.0f, .y = 1.0f, .z = -1.0f, .w = 1.0f }, .uv = { .x = 1.0f, .y = 0.0f } },
		{ .position = { .x = -1.0f, .y = 1.0f, .z = 1.0f, .w = 1.0f }, .uv = { .x = 0.0f, .y = 0.0f } },
		{ .position = { .x = 1.0f, .y = 1.0f, .z = 1.0f, .w = 1.0f }, .uv = { .x = 0.0f, .y = 1.0f } },
		{ .position = { .x = 1.0f, .y = 1.0f, .z = -1.0f, .w = 1.0f }, .uv = { .x = 1.0f, .y = 1.0f } },

		{ .position = { .x = 1.0f, .y = 1.0f, .z = -1.0f, .w = 1.0f }, .uv = { .x = 1.0f, .y = 0.0f } },
		{ .position = { .x = 1.0f, .y = 1.0f, .z = 1.0f, .w = 1.0f }, .uv = { .x = 0.0f, .y = 0.0f } },
		{ .position = { .x = 1.0f, .y = -1.0f, .z = 1.0f, .w = 1.0f }, .uv = { .x = 0.0f, .y = 1.0f } },
		{ .position = { .x = 1.0f, .y = -1.0f, .z = -1.0f, .w = 1.0f }, .uv = { .x = 1.0f, .y = 1.0f } },

		{ .position = { .x = -1.0f, .y = -1.0f, .z = 1.0f, .w = 1.0f }, .uv = { .x = 0.0f, .y = 1.0f } },
		{ .position = { .x = 1.0f, .y = -1.0f, .z = 1.0f, .w = 1.0f }, .uv = { .x = 1.0f, .y = 1.0f } },
		{ .position = { .x = 1.0f, .y = 1.0f, .z = 1.0f, .w = 1.0f }, .uv = { .x = 1.0f, .y = 0.0f } },
		{ .position = { .x = -1.0f, .y = 1.0f, .z = 1.0f, .w = 1.0f }, .uv = { .x = 0.0f, .y = 0.0f } },
};

constexpr uint16 cube_indices[] = {
	0, 1, 2, 2, 3, 0,
	4, 5, 6, 6, 7, 4,
	8, 9, 10, 10, 11, 8,
	12, 13, 14, 14, 15, 12,
	16, 17, 18, 18, 19, 16,
	20, 21, 22, 22, 23, 20,
};

constexpr uint16_t cubeIndices[] = {
	0, 1, 2, 2, 3, 0,
	4, 5, 6, 6, 7, 4,
	8, 9, 10, 10, 11, 8,
	12, 13, 14, 14, 15, 12,
	16, 17, 18, 18, 19, 16,
	20, 21, 22, 22, 23, 20,
};

constexpr size_t cube_vertex_count = sizeof(cube_vertices) / sizeof(cube_vertices[0]);
constexpr uint32_t cube_index_count = uint32_t(sizeof(cubeIndices) / sizeof(cubeIndices[0]));

struct UniformBufferObject
{
	glm::mat4 model;
	glm::mat4 view;
	glm::mat4 proj;
};

GLFWwindow* window;

