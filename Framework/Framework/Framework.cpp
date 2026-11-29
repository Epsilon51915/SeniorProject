// Framework.cpp : Defines the entry point for the application.
//

#include "Framework.h"
#include "Camera.h"
#include "Mesh.h"
#include "ModelLoader.h"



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
	//glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
	glfwSetCursorPosCallback(window, mouseCallback);
	//TODO: glfwSetScrollCallback(window, scrollCallback);

	mainLoop();
}

void mainLoop()
{
	/**************************************************
	*
	*				TEST CUBE MESH STUFF
	*
	**************************************************/
	ModelLoader loader;

	std::cout << std::filesystem::current_path() << '\n';
	if (loader.loadModel("assets/cube.obj"))
	{
		std::cout << "Model loaded successfully!\n";
		std::cout << "Meshes: "<< loader.meshes.size() << '\n';

			for (const Mesh& mesh : loader.meshes)
			{
				std::cout << "Vertices: " << mesh.vertices.size() << '\n';
				std::cout << "Indices: " << mesh.indices.size() << '\n';
			}
	}
	return; // Temp skip vulkan initialization
	/**************************************************
	*
	*				END TEST CUBE MESH STUFF
	*
	**************************************************/

	Device* device = createDevice({.window = window, .swapchainFormat = Format::bgra8_srgb }).newDevice;

	// Turn into entity with Material component, add params as necessary within component
	// SEE ECS.h line 26 && ECS.cpp line 30
	std::vector<char> vertexShader = readShader("vert.spv", "");
	std::vector<char> fragmentShader = readShader("frag.spv", "");

	GraphicsPSODesc graphicsPSODesc;
	graphicsPSODesc.vertex.code = vertexShader;
	graphicsPSODesc.vertex.entryPoint = "vertMain";

	graphicsPSODesc.fragment.code = fragmentShader;
	graphicsPSODesc.fragment.entryPoint = "fragMain";

	graphicsPSODesc.colorTargets = { { .format = Format::bgra8_srgb } };


	PSO* trianglePSO = createGraphicsPSO(device, graphicsPSODesc); // also broken?

	TimelinePoint latestCompletion{ .semaphore = createTimelineSemaphore(device) };

	//// create command buffers
	CommandPool* commandPools[] = { createCommandPool(device), createCommandPool(device) };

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
		CommandPool* commandPool = commandPools[latestCompletion.value % 2];
		resetCommandPool(commandPool);

		CommandBuffer* commands = beginCommands(commandPool);
		const SwapchainFrame frame = acquire(commands);

		gpuBeginRenderPass(commands, {
			.colors = { { .renderView = frame.renderView, .load = LoadOp::clear } },
			});

		bindPSO(commands, trianglePSO);
		draw(commands, {}, 3);
		gpuEndRenderPass(commands);
		endCommands(commands);

		latestCompletion.value++;
		submitAndPresent(device, { .commands = { commands }, .completion = latestCompletion });
		
		glfwSwapBuffers(window);
	}

	waitIdle(device);

	destroyCommandPool(commandPools[1]);
	destroyCommandPool(commandPools[0]);
	destroyTimelineSemaphore(latestCompletion.semaphore);
	destroyPso(trianglePSO);

	destroyDevice(device);
}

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