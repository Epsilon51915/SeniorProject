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