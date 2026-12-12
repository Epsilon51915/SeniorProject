//Written by Michael Biaggini
#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <cstdint>


struct Vertex
{
	glm::vec3 position; // Stores the coordinates of a vertex
	glm::vec3 normal; // Stores the direction the surface faces
};

struct Mesh
{
	std::vector<Vertex> vertices; // Contains all vertices that belong to a mesh
	std::vector<uint32_t> indices; // Tells which vertices to connect to form triangles
};

Mesh makeCubeMesh();
