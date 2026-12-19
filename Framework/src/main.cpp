// Framework.cpp : Defines the entry point for the application.
//

#include <main.h>
#include <ModelLoader.h>
#include <Camera.h>

// Global variables for mouse handling
// Forward declarations
float lastX = 0.0f, lastY = 0.0f;
bool firstMouse = true;

using namespace core;

// Initial camera position and viewing angles
Camera camera(glm::vec3(0.0f, 3.0f, 5.0f), glm::vec3(0.0f, 1.0f, 0.0f), -90.0f, -31.0f);

int main(int argc, char** argv) {
	/*
	*
	*		BEGIN DOCTEST - THIS CAN BE IGNORED
	*
	*/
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

	/*
	*
	*		END DOCTEST - BEGIN ACTUAL MAIN/ECS IMPLEMENTATION
	*
	*/

	if (res == 0)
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
			return 1;
		}
		std::cout << "Loaded Meshes: " << loader.getMeshes().size() << std::endl;
		// const Mesh& mesh = loader.getMeshes().front();// Retrieve first imported mesh
		std::vector<CubeVertex> modelVertices; // Uses CubeVeretx structure for compatibility with current renderer
		// modelVertices.reserve(mesh.getVertexCount()); // Preallocates memory for all imported vertices
		std::vector<uint16_t> modelIndices; // Stores converted indices in the renderers 16-bit format (Temporary for compatibility)
		// modelIndices.reserve(mesh.getIndexCount()); // Preallocates memory for all imported indices

		// Iterates through all the imported meshes
		for (const Mesh& mesh : loader.getMeshes())
		{
			size_t vertexOffset = modelVertices.size(); // Offsets each mesh's indices 

			// Offsets and Converts imported vertices into the renderers format
			for (const MeshVertex& vertex : mesh.vertices)
			{
				modelVertices.push_back({ .position = {.x = vertex.position.x, .y = vertex.position.y, .z = vertex.position.z, .w = 1.0f},
				.uv = {.x = 0.0f, .y = 0.0f} }); // UV coordinates set to 0 since we have no texture pipeline implememtned
			}

			// Converts imported indices into the renderers format
			for (std::uint32_t index : mesh.indices)
			{
				// Checks for invalid vertex references and 16-bit overflow
				if (index >= mesh.getVertexCount() || vertexOffset + index > std::numeric_limits<uint16_t>::max())
				{
					std::cerr << "Invalid model index \n";
					return 1;
				}
				// Converts the validated 32-bit index to 16-bit index
				modelIndices.push_back(static_cast<uint16_t>(vertexOffset + index));
			}
		}
		// Rendere is the recompilation of the mainLoop(), createWindow(), and cleanup() functions.
		Renderer app;

		// Init functions similarly to createWindow and mainLoop, setting up useful info
		app.init();

		// allocs for vertex space and imported geometry
		// auto verts = app.dataAllocator->allocate<CubeVertex>(cube_vertex_count);
		// auto inds = app.dataAllocator->allocate<uint16_t>(cube_index_count);
		// memcpy(verts.cpu, cube_vertices, sizeof(cube_vertices));
		// memcpy(inds.cpu, cubeIndices, sizeof(cubeIndices));
		// Michael Changes
		auto verts = app.dataAllocator->allocate<CubeVertex>(modelVertices.size());
		auto inds = app.dataAllocator->allocate<uint16_t>(modelIndices.size());
		memcpy(verts.cpu, modelVertices.data(), modelVertices.size() * sizeof(CubeVertex));
		memcpy(inds.cpu, modelIndices.data(), modelIndices.size() * sizeof(uint16_t));


		// ECS! Users can create an entity within a context, add components to that entity, and then...
		Context ecs;
		entity cube = ecs.CreateEntity();
		ecs.AddComponent<Transform>(cube).local = math::identity4x4();
		auto& model = ecs.AddComponent<Model>(cube);
		model.vertices = verts;
		model.indices = inds;
		model.indexCount = static_cast<uint32_t>(modelIndices.size()); // Michael Changes
		model.pso = app.defaultPSO;

		setPosition(ecs, cube, { 0.0f, 1.0f, 0.0f });
		setScale(ecs, cube, { 0.5f, 0.5f, 0.5f });

		float x = 1.0f, y = 0.0f, z = 0.0f;
		float ypos = 0.0f;
		int up = 0;
		bool goUp = true;
		setColor(ecs, cube, { x, y, z, 1.0f });
		float brightness = { 1.0f };
		bool autoColor = true;

		// Send that ECS to the renderer to render the entities!
		app.run(ecs, [&](Context& ctx, uint64_t frameIndex) {
			setRotation(ctx, cube, { 0.0f, radiansPerFrame * float(frameIndex), 0.0f });
			if (up == 0)
			{
				x -= 0.01f;
				y += 0.01f;
				if (y >= 0.99f)
				{
					up = 1;
				}
			}
			else if (up == 1)
			{
				y -= 0.01f;
				z += 0.01f;
				if (z >= 0.99f)
				{
					up = 2;
				}
			}
			else if (up == 2)
			{
				z -= 0.01f;
				x += 0.01f;
				if (x >= 0.99f)
				{
					up = 0;
				}
			}
			if (autoColor) 
			{
				setColor(ctx, cube, { x, y, z, 1.0f });
			}
			// Keyboard input for changing model colors
			if (glfwGetKey(app.window, GLFW_KEY_1) == GLFW_PRESS)
			{
				autoColor = false;
				setColor(ctx, cube, { 1.0f, 0.0f, 0.0f, 1.0f }); // Red
			}
			if (glfwGetKey(app.window, GLFW_KEY_2) == GLFW_PRESS)
			{
				autoColor = false;
				setColor(ctx, cube, { 0.0f, 1.0f, 0.0f, 1.0f }); // Green
			}
			if (glfwGetKey(app.window, GLFW_KEY_3) == GLFW_PRESS)
			{
				autoColor = false;
				setColor(ctx, cube, { 0.0f, 0.0f, 1.0f, 1.0f }); // Blue
			}
			if (glfwGetKey(app.window, GLFW_KEY_4) == GLFW_PRESS)
			{
				autoColor = false;
				setColor(ctx, cube, { 1.0f, 1.0f, 0.0f, 1.0f }); // Yellow
			}
			if (glfwGetKey(app.window, GLFW_KEY_5) == GLFW_PRESS)
			{
				autoColor = false;
				setColor(ctx, cube, { 0.0f, 1.0f, 1.0f, 1.0f }); // Cyan
			}
			if (glfwGetKey(app.window, GLFW_KEY_6) == GLFW_PRESS)
			{
				autoColor = false;
				setColor(ctx, cube, { 1.0f, 0.647f, 0.0f, 1.0f }); // Orange
			}
			if (glfwGetKey(app.window, GLFW_KEY_7) == GLFW_PRESS)
			{
				autoColor = false;
				setColor(ctx, cube, { 0.502f, 0.0f, 0.502f, 1.0f }); // Purple
			}
			if (glfwGetKey(app.window, GLFW_KEY_8) == GLFW_PRESS)
			{
				autoColor = false;
				setColor(ctx, cube, { 0.5f, 0.5f, 0.5f, 1.0f }); // Grey
			}
			if (glfwGetKey(app.window, GLFW_KEY_9) == GLFW_PRESS)
			{
				autoColor = false;
				setColor(ctx, cube, { 0.647f, 0.165f, 0.165f, 1.0f }); // Brown
			}
			if (glfwGetKey(app.window, GLFW_KEY_0) == GLFW_PRESS)
			{
				autoColor = true;
			}

			if (goUp)
			{
				ypos += 0.01f;
				if (ypos > 1.0f)
				{
					goUp = false;
				}
			}
			else
			{
				ypos -= 0.01f;
				if (ypos <= 0.0f)
				{
					goUp = true;
				}
			}
			setPosition(ctx, cube, { 0.0f, ypos, 0.0f });

			// Increase/Decrease brightness and reset
			if (glfwGetKey(app.window, GLFW_KEY_UP) == GLFW_PRESS)
			{
				brightness += 0.01f;
			}
			if (glfwGetKey(app.window, GLFW_KEY_DOWN) == GLFW_PRESS)
			{
				brightness -= 0.01f;
			}
			if (glfwGetKey(app.window, GLFW_KEY_LEFT) == GLFW_PRESS)
			{
				brightness = 1.0f;
			}
			setBrightness(ctx, cube, brightness);
			},
		camera);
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