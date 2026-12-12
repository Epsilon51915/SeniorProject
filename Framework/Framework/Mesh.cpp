// Written by Tyler Caroll
#include "Mesh.h"

Mesh makeCubeMesh()
{
	Mesh mesh;

	mesh.vertices =
	{
		{ { 0, 0, 0 },{ 0, 0, 1 } },
		{ { 0, 0, 1 },{ 0, 0, 1 } },
		{ { 0, 1, 0 },{ 0, 0, 1 } },
		{ { 0, 1, 1 },{ 0, 0, 1 } },
		{ { 1, 0, 0 },{ 0, 0, 1 } },
		{ { 1, 0, 1 },{ 0, 0, 1 } },
		{ { 1, 1, 0 },{ 0, 0, 1 } },
		{ { 1, 1, 1 },{ 0, 0, 1 } },
	};

	mesh.indices =
	{
		// Front (+Z)
	1, 5, 7,
	1, 7, 3,

	// Back (-Z)
	4, 0, 2,
	4, 2, 6,

	// Right (+X)
	5, 4, 6,
	5, 6, 7,

	// Left (-X)
	0, 1, 3,
	0, 3, 2,

	// Top (+Y)
	3, 7, 6,
	3, 6, 2,

	// Bottom (-Y)
	0, 4, 5,
	0, 5, 1

	};

	return mesh;
}
