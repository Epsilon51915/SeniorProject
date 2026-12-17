// Framework.cpp : Defines the entry point for the application.
//

#include <main.h>
#include <ModelLoader.h>
#include <Camera.h>

// Global variables for mouse handling
// Forward declarations
Camera camera;
float lastX = 0.0f, lastY = 0.0f;
bool firstMouse = true;

using namespace core;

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

		setPosition(ecs, cube, { 0.0f, 1.0f, 0.0f });
		setScale(ecs, cube, { 0.5f, 0.5f, 0.5f });

		float x = 1.0f, y = 0.0f, z = 0.0f;
		float ypos = 0.0f;
		int up = 0;
		bool goUp = true;
		setColor(ecs, cube, { x, y, z, 1.0f });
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
			setColor(ctx, cube, { x, y, z, 1.0f });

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