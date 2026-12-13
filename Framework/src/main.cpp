// Framework.cpp : Defines the entry point for the application.
//

#include <main.h>



using namespace core;

// Global variables for mouse handling
// Forward declarations
Camera camera;
float lastX = 0.0f, lastY = 0.0f;
bool firstMouse = true;
void mouseCallback(GLFWwindow* window, double xpos, double ypos);

int main(int argc, char** argv) {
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

	if (res == 0)
	{
		createWindow();
	}
	
	//mainLoop();
	//cleanUp();
	return res + client_stuff_return_code; // the result from doctest is propagated here as well
}

void createWindow()
{
	// Init GLFW with Vulkan(GLFW_CLIENT_API, GLFW_NO_API), temp size of 1280, 720 since some of us are on laptops
	glfwInit();
	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	window = glfwCreateWindow(1280, 720, "Framework", NULL, NULL);
	// Set up input callbacks and captures the cursor for camera controls
	//glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
	glfwSetCursorPosCallback(window, mouseCallback);
	//TODO: glfwSetScrollCallback(window, scrollCallback);

	mainLoop();
}

// A temporary method to set up our buffers for the cube


void mainLoop()
{

	Device* device = createDevice({.window = window, .swapchainFormat = Format::bgra8_srgb }).newDevice;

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

	free(vertexShader.data());
	free(fragmentShader.data());

	PSO* trianglePSO = createGraphicsPSO(device, graphicsPSODesc);

	TimelinePoint latestCompletion{ .semaphore = createTimelineSemaphore(device) };

	//// create command buffers
	CommandPool* commandPools[] = { createCommandPool(device), createCommandPool(device) };

	// GPU Resources
	GpuHeap dataHeap = createGpuHeap(device, dataHeapSize);
	BumpAllocator dataAllocator(dataHeap.range);

	const GpuCpuRange<byte> frameRanges[2]{ dataAllocator.allocate(4096), dataAllocator.allocate(4096) };
	const GpuCpuRange<CubeVertex> vertexAllocation = dataAllocator.allocate<CubeVertex>(cube_vertex_count);
	const GpuCpuRange<uint16_t> indexAllocation = dataAllocator.allocate<uint16_t>(cube_index_count);

	memcpy(vertexAllocation.cpu, cube_vertices, sizeof(cube_vertices));
	memcpy(indexAllocation.cpu, cubeIndices, sizeof(cubeIndices));

	RenderView* depthRenderView = nullptr;
	uint32x2 depthExtent = {};

	uint64_t frameIndex = 0;
	const float4x4 view = math::look_at_rh({ .x = 0.0f, .y = 3.0f, .z = 5.0f }, { .x = 0.0f, .y = 0.0f, .z = 0.0f }, { .x = 0.0f, .y = 1.0f, .z = 0.0f });

	//memcpy();


	// EXAMPLE ECS CODE
	Context ecs;
	entity cube = ecs.CreateEntity();

	ecs.AddComponent<Transform>(cube).local = math::identity4x4();

	auto& cubeModel = ecs.AddComponent<Model>(cube);
	cubeModel.vertices = vertexAllocation;
	cubeModel.indices = indexAllocation;
	cubeModel.indexCount = cube_index_count;
	cubeModel.indexType = IndexType::uint16_t;
	cubeModel.pso = trianglePSO;

	while (!glfwWindowShouldClose(window))
	{
		glfwPollEvents();
		// Temp: Testing camera
		glm::vec3 p = camera.getPosition();
		glm::vec3 f = camera.getFront();
		printf("Position: %.2f, %.2f, %.2f | Front:  %.2f, %.2f, %.2f \n", p.x, p.y, p.z, f.x, f.y, f.z);

		//Esc to quit now since cursor is now captured for camera
		if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
		{
			glfwSetWindowShouldClose(window, true);
		}

		if (latestCompletion.value >= 2)
			waitTimeline({ .semaphore = latestCompletion.semaphore, .value = latestCompletion.value - 1 });
		BumpAllocator frameData(frameRanges[latestCompletion.value % 2]);
		CommandPool* commandPool = commandPools[latestCompletion.value % 2];
		resetCommandPool(commandPool);

		CommandBuffer* commands = beginCommands(commandPool);
		const SwapchainFrame frame = acquire(commands); // laptop freezes here
		if (!frame.renderView)
			continue;

		barrier(commands,
			Stage::depth_stencil_tests, Access::depth_stencil_write,
			Stage::depth_stencil_tests, Access::depth_stencil_write);

		//ColorAttachment attatch = {
		//		.renderView = frame.renderView,
		//		.load = LoadOp::clear,
		//		.clear = { .x = 0.2f, .y = 0.2f, .z = 0.2f, .w = 0.2f },
		//};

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

		// OTHER TEMP ECS CODE
		// Before gpuBeginRenderPass: update local transform and propagate world matrices
		ecs.GetComponent<Transform>(cube).local = math::rotation_y(radiansPerFrame * float(frameIndex++));
		UpdateAllTransforms(ecs);

		float4x4 projection = math::perspective_rh_zo(45.0f * pi / 180.0f,
			float(frame.extent.x) / float(frame.extent.y), 0.1f, 100.0f);

		RenderModels(ecs, commands, frameData, projection * view, trianglePSO);

		gpuEndRenderPass(commands);
		
		//bindPSO(commands, trianglePSO);

		//float4x4 projection = math::perspective_rh_zo(45.0f * pi / 180.0f,
		//	float(frame.extent.x) / float(frame.extent.y), 0.1f, 100.0f);
		//const GpuCpuRange<CubeRootArguments> root = frameData.allocate<CubeRootArguments>();
		//// Set the root arguments for the shader
		//*root.cpu = {
		//	.vertices = vertexAllocation.gpu,
		//	.transform = projection * view * math::rotation_y(radiansPerFrame * float(frameIndex++)),
		//};
		//
		//drawIndexed(commands, root.gpu, gpu_range(indexAllocation), IndexType::uint16_t, cube_index_count);
		//gpuEndRenderPass(commands);
		endCommands(commands);

		latestCompletion.value++;
		submitAndPresent(device, { .commands = { commands }, .completion = latestCompletion });
		
		//glfwSwapBuffers(window);
	}

	waitIdle(device);

	destroyCommandPool(commandPools[1]);
	destroyCommandPool(commandPools[0]);
	destroyBuffers(device);
	destroyTimelineSemaphore(latestCompletion.semaphore);
	destroyPso(trianglePSO);// Breaks here
	destroyRenderView(depthRenderView);
	destroyDevice(device); // Memory leak
}


// Cleanup all GLFW resources and other framework resources
void cleanUp()
{
	glfwDestroyWindow(window);
	glfwTerminate();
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