// Framework.cpp : Defines the entry point for the application.
//

#include <main.h>
#include <ModelLoader.h>
#include <Camera.h>

using namespace core;

// Global variables for mouse handling
// Forward declarations
registry ECS;
float lastX = 0.0f, lastY = 0.0f;
bool firstMouse = true;
void mouseCallback(GLFWwindow* window, double xpos, double ypos);



// Create an entity
EntityID createEntity() {
	EntityID entity = ECS.createEntity();
	//std::cout << "Entity ID: " << entity << "\n";
	return entity;
}
/*
TEST_CASE("Testing ECS")
{
	CHECK(createEntity() == 1);
	CHECK(createEntity() == 2);
}
*/
TEST_CASE("Testing Model Loading")
{
	ModelLoader loader;
	REQUIRE(loader.loadModel("assets/pyramid.obj")); // Verifies obj file loads succesfully

	CHECK(loader.getMeshCount() > 0); // Verifies imported model contains meshes
	std::size_t totalIndices = 0;
	
	for (const Mesh& mesh : loader.getMeshes())
	{
		CHECK_FALSE(mesh.isEmpty()); // Check for existing geometry
		CHECK(mesh.getVertexCount() > 0);
		CHECK(mesh.getIndexCount() > 0);

		totalIndices += mesh.getIndexCount();

		for (std::uint32_t index : mesh.indices) // Checks every indices for valid vertecies within a mesh
		{
			CHECK(index < mesh.getVertexCount());
		}
	}
	CHECK(totalIndices == 18); // Pyramid contains 6 trinagles along with 3 indices each
}
// Initial camera position and viewing angles
Camera camera(glm::vec3(0.0f, 3.0f, 5.0f), glm::vec3(0.0f, 1.0f, 0.0f), -90.0f, -31.0f);

int main(int argc, char** argv) {
	doctest::Context context;

	// Default model if no other model is specified
	std::string modelPath = "../../../../assets/teapot.obj";

	std::vector<char*> testArgs; // Stores command line arguments that are intended for DocTest
	testArgs.push_back(argv[0]); // Preserves executable name as the first argument

	// Checks for a user specified model
	for (int i = 1; i < argc; i++)
	{
		std::string argument = argv[i];

		if (argument.starts_with("--model="))
		{
			modelPath = argument.substr(8);
		}
		else
		{
			testArgs.push_back(argv[i]);
		}
	}

	//// !!! THIS IS JUST AN EXAMPLE SHOWING HOW DEFAULTS/OVERRIDES ARE SET !!!

	// defaults
	context.addFilter("test-case-exclude", "*math*"); // exclude test cases with "math" in their name
	context.setOption("abort-after", 5);              // stop test execution after 5 failed assertions
	context.setOption("order-by", "name");            // sort the test cases by their name

	// context.applyCommandLine(argc, argv);
	context.applyCommandLine(static_cast<int>(testArgs.size()), testArgs.data()); // So DocTest doesn't interfere with --model argument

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
	
	mainLoop(modelPath);
	cleanUp();
	return res + client_stuff_return_code; // the result from doctest is propagated here as well
}

void createWindow()
{
	// Init GLFW with Vulkan(GLFW_CLIENT_API, GLFW_NO_API), temp size of 1280, 720 since some of us are on laptops
	glfwInit();
	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	window = glfwCreateWindow(1280, 720, "Framework", NULL, NULL);
	// Set up input callbacks and captures the cursor for camera controls
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
	glfwSetCursorPosCallback(window, mouseCallback);
	//TODO: glfwSetScrollCallback(window, scrollCallback);

	//mainLoop(); (is now called from main() with the model path selected)
}

// A temporary method to set up our buffers for the cube


void mainLoop(const std::string& modelPath)
{
	ModelLoader loader;
	// Import external models specified by the user through command line arguments 
	// Must nvigate to executable directory cd out/build/x64-debug/src
	// ex.) .\Framework.exe --model="assets/pyramid.obj"
	// or ex.) .\Framework.exe --model="../../../../assets/cube.obj"
	// or ex.) .\Framework.exe --model="../../../../Assets/teapot.obj"
	// Should look like: C:\Users\mbeeg\OneDrive\Documents\CS425\Github\SeniorProject\Framework\out\build\x64-debug\src> 
	// .\Framework.exe --model="../../../../Assets/teapot.obj"
	if (!loader.loadModel(modelPath))
	{
		return;
	}
	const Mesh& mesh = loader.getMeshes().front();// Retrieve first imported mesh
	std::vector<CubeVertex> modelVertices; // Uses CubeVeretx structure for compatibility with current renderer
	modelVertices.reserve(mesh.getVertexCount()); // Preallocates memory for all imported vertices

	// Converts imported vertices into the renderers format
	for (const MeshVertex& vertex : mesh.vertices)
	{
		modelVertices.push_back({ .position = {.x = vertex.position.x, .y = vertex.position.y, .z = vertex.position.z, .w = 1.0f},
		.uv = {.x = 0.0f, .y = 0.0f} }); // UV coordinates set to 0 since we have no texture pipeline implememtned
	}
	std::vector<uint16_t> modelIndices; // Stores converted indices in the renderers 16-bit format (Temporary for compatibility)
	modelIndices.reserve(mesh.getIndexCount()); // Preallocates memory for all imported indices
	
	// Converts imported indices into the renderers format
	for (std::uint32_t index : mesh.indices)
	{
		// Checks for invalid vertex references and 16-bit overflow
		if (index >= mesh.getVertexCount() || index > std::numeric_limits<uint16_t>::max())
		{
			std::cerr << "Invalid model index \n";
			return;
		}
		// Converts the validated 32-bit index to 16-bit index
		modelIndices.push_back(static_cast<uint16_t>(index));
	}

	Device* device = createDevice({.window = window, .swapchainFormat = Format::bgra8_srgb }).newDevice;

	// Loads latest compiled shaders from build directory
	std::vector<char> vertexShader = readShader("../Slang Shaders/shaders/cube.vert.spv", "");
	std::vector<char> fragmentShader = readShader("../Slang Shaders/shaders/cube.frag.spv", "");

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
	/*
	const GpuCpuRange<CubeVertex> vertexAllocation = dataAllocator.allocate<CubeVertex>(cube_vertex_count);
	const GpuCpuRange<uint16_t> indexAllocation = dataAllocator.allocate<uint16_t>(cube_index_count);

	memcpy(vertexAllocation.cpu, cube_vertices, sizeof(cube_vertices));
	memcpy(indexAllocation.cpu, cubeIndices, sizeof(cubeIndices));
	switching to allocating memory for the imported model and not the original method*/

	// Allocates GPU accessible memory for imported geometry
	const GpuCpuRange<CubeVertex> vertexAllocation = dataAllocator.allocate<CubeVertex>(modelVertices.size());
	const GpuCpuRange<uint16_t> indexAllocation = dataAllocator.allocate<uint16_t>(modelIndices.size());

	memcpy(vertexAllocation.cpu, modelVertices.data(), modelVertices.size() * sizeof(CubeVertex));
	memcpy(indexAllocation.cpu, modelIndices.data(), modelIndices.size() * sizeof(uint16_t));

	RenderView* depthRenderView = nullptr;
	uint32x2 depthExtent = {};

	uint64_t frameIndex = 0;
	const float4x4 view = math::look_at_rh({ .x = 0.0f, .y = 3.0f, .z = 5.0f }, { .x = 0.0f, .y = 0.0f, .z = 0.0f }, { .x = 0.0f, .y = 1.0f, .z = 0.0f });

	//memcpy();
	// Default model color (pink), Default brightness
	float4 modelColor = { 1.0f, 0.0f, 0.5f, 1.0f};
	float brightness = { 1.0f }; 
	// Tracks the previous frame time for delta time calculations
	double lastFrame = glfwGetTime();

	while (!glfwWindowShouldClose(window))
	{
		glfwPollEvents();
		/* Stop camera spamming coordinates
		// Temp: Testing camera
		glm::vec3 p = camera.getPosition();
		glm::vec3 f = camera.getFront();
		printf("Position: %.2f, %.2f, %.2f | Front:  %.2f, %.2f, %.2f \n", p.x, p.y, p.z, f.x, f.y, f.z);
		*/

		// Calculates the time between frames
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

		// Keyboard input for changing model colors
		if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS)
		{
			modelColor = { 1.0f, 0.0f, 0.0f, 1.0f }; // Red
		}
		if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS)
		{
			modelColor = { 0.0f, 1.0f, 0.0f, 1.0f }; // Green
		}
		if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS)
		{
			modelColor = { 0.0f, 0.0f, 1.0f, 1.0f }; // Blue
		}
		if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS)
		{
			modelColor = { 1.0f, 1.0f, 0.0f, 1.0f }; // Yellow
		}
		if (glfwGetKey(window, GLFW_KEY_5) == GLFW_PRESS)
		{
			modelColor = { 0.0f, 1.0f, 1.0f, 1.0f }; // Cyan
		}
		if (glfwGetKey(window, GLFW_KEY_6) == GLFW_PRESS)
		{
			modelColor = { 1.0f, 0.647f, 0.0f, 1.0f }; // Orange
		}
		if (glfwGetKey(window, GLFW_KEY_7) == GLFW_PRESS)
		{
			modelColor = { 0.502f, 0.0f, 0.502f, 1.0f }; // Purple
		}
		if (glfwGetKey(window, GLFW_KEY_8) == GLFW_PRESS)
		{
			modelColor = { 0.5f, 0.5f, 0.5f, 1.0f }; // Grey
		}
		if (glfwGetKey(window, GLFW_KEY_9) == GLFW_PRESS)
		{
			modelColor = { 0.647f, 0.165f, 0.165f, 1.0f }; // Brown
		}
		if (glfwGetKey(window, GLFW_KEY_0) == GLFW_PRESS)
		{
			modelColor = { 1.0f, 0.0f, 0.5f, 1.0f }; // Reset back to pink
		}

		// Increase/Decrease brightness and reset
		if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
		{
			brightness += 0.05f;
		}
		if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
		{
			brightness -= 0.05f;
		}
		if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
		{
			brightness = 1.0f;
		}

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
				.clear = { .r = 0.99f, .g = 0.75f, .b = 0.70f, .a = 0.5f },
			} },
			.depth = {
				.renderView = depthRenderView,
				.load = LoadOp::clear,
				.store = StoreOp::discard,
			},
			});


		setDepthStencil(commands, { .depthTest = true, .depthWrite = true });

		
		bindPSO(commands, trianglePSO);

		// Gets the camera's position and viewing direction
		glm::vec3 position = camera.getPosition();
		glm::vec3 target = position + camera.getFront();
		// Updates camera view at each frame
		const float4x4 view = math::look_at_rh({ .x = position.x, .y = position.y, .z = position.z }, { .x = target.x, .y = target.y, .z = target.z },
		{ .x = 0.0f, .y = 1.0f, .z = 0.0f });

		float4x4 projection = math::perspective_rh_zo(45.0f * pi / 180.0f,
			float(frame.extent.x) / float(frame.extent.y), 0.1f, 100.0f);
		projection[1][1] *= -1.0f; // Corrects Vulkan's inverted Y-axis

		const GpuCpuRange<CubeRootArguments> root = frameData.allocate<CubeRootArguments>();
		// Set the root arguments for the shader
		*root.cpu = {
			.vertices = vertexAllocation.gpu,
		//	.transform = projection * view * math::rotation_y(radiansPerFrame * float(frameIndex++)), (original method)
			.transform = projection * view, // Now uses just the camera's current view
			.modelColor = modelColor, // Passes the selected color to the GPU
			.brightness = brightness, // Passes brightness changes to the GPU
		};
		
		// drawIndexed(commands, root.gpu, gpu_range(indexAllocation), IndexType::uint16_t, cube_index_count); (original method)
		// Renders imported geometry
		drawIndexed(commands, root.gpu, gpu_range(indexAllocation), IndexType::uint16_t, static_cast<uint32_t>(modelIndices.size()));
		gpuEndRenderPass(commands);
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