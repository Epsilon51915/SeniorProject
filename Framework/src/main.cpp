// Framework.cpp : Defines the entry point for the application.
//

#include <main.h>

#include <optional>

// Global variables for mouse handling
// Forward declarations
Camera camera;
float lastX = 0.0f, lastY = 0.0f;
bool firstMouse = true;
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
	void run(Context& ecs, UpdateFn&& onUpdate) {
		using namespace core;

		uint64_t frameIndex = 0;
		const float4x4 view = math::look_at_rh(
			{ .x = 0.0f, .y = 3.0f, .z = 5.0f },
			{ .x = 0.0f, .y = 0.0f, .z = 0.0f },
			{ .x = 0.0f, .y = 1.0f, .z = 0.0f });

		while (!glfwWindowShouldClose(window)) {
			glfwPollEvents();
			if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
				glfwSetWindowShouldClose(window, true);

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

using namespace core;

int main(int argc, char** argv) {
	/*
	*
	*		BEGIN DOCTEST - THIS CAN BE IGNORED
	*
	*/
	doctest::Context context;

	//// !!! THIS IS JUST AN EXAMPLE SHOWING HOW DEFAULTS/OVERRIDES ARE SET !!!

	// defaults
	context.addFilter("test-case-exclude", "*math*"); // exclude test cases with "math" in their name
	context.setOption("abort-after", 5);              // stop test execution after 5 failed assertions
	context.setOption("order-by", "name");            // sort the test cases by their name

	context.applyCommandLine(argc, argv);

	// overrides
	context.setOption("no-breaks", true); // don't break in the debugger when assertions fail

	int res = context.run(); // run

	if (context.shouldExit()) // important - query flags (and --exit) rely on the user doing this
		return res;           // propagate the result of the tests

	int client_stuff_return_code = 0;
	// your program - if the testing framework is integrated in your production code

	/*
	*
	*		END DOCTEST - BEGIN ACTUAL MAIN/ECS IMPLEMENTATION
	*
	*/

	if (res == 0)
	{
		// Rendere is the recompilation of the mainLoop(), createWindow(), and cleanup() functions.
		Renderer app;

		// Init functions similarly to createWindow and mainLoop, setting up useful info
		app.init();

		// allocs for vertex space
		auto verts = app.dataAllocator->allocate<CubeVertex>(cube_vertex_count);
		auto inds = app.dataAllocator->allocate<uint16_t>(cube_index_count);
		memcpy(verts.cpu, cube_vertices, sizeof(cube_vertices));
		memcpy(inds.cpu, cubeIndices, sizeof(cubeIndices));


		// ECS! Users can create an entity within a context, add components to that entity, and then...
		Context ecs;
		entity cube = ecs.CreateEntity();
		ecs.AddComponent<Transform>(cube).local = math::identity4x4();
		auto& model = ecs.AddComponent<Model>(cube);
		model.vertices = verts;
		model.indices = inds;
		model.indexCount = cube_index_count;
		model.pso = app.defaultPSO;

		// Send that ECS to the renderer to render the entities!
		app.run(ecs, [&](Context& ctx, uint64_t frameIndex) {
			ctx.GetComponent<Transform>(cube).local = math::rotation_y(radiansPerFrame * float(frameIndex));
			});

		app.cleanup();
	}
	return res;
}

// Handle mouse movements for camera rotation
//Manages state, persistence and coordinate transformations for rotation control
void mouseCallback(GLFWwindow* window, double xpos, double ypos)
{
	if (firstMouse)
	{
		lastX = xpos;
		lastY = ypos;
		firstMouse = false;
	}
	float xoffset = xpos - lastX;
	float yoffset = lastY - ypos; // Y ranges bottom to top so its reversed

	lastX = xpos;
	lastY = ypos;

	camera.processMouseMovement(xoffset, yoffset);
}
// Handles the scrollwheel on the mouse
// void scrollCallback(GLFWwindow* window, double xoffset, double yoffset)
//{
	// TODO: camera.processMouseScroll(yoffset);
//}