// GLM library: https://github.com/g-truc/glm
#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <cstdint>
#include <cstddef>

// Represents individual vertecies within an imported mesh
struct MeshVertex
{
	glm::vec3 position{ 0.0f }; // Vertex coordinates
	glm::vec3 normal{ 0.0f }; // Surface direction
	glm::vec2 uv{ 0.0f }; // Texture coordinates for future texture support
};

// Stores the geometry of an imported mesh
struct Mesh
{
	std::vector<MeshVertex> vertices; // Contains all vertices that belong to a mesh
	std::vector<std::uint32_t> indices; // Tells which vertices to connect to form triangles

	bool isEmpty() const // Checks missing mesh geometry
	{
		return vertices.empty() || indices.empty();
	}

	std::size_t getVertexCount() const // Returns total number of vertices
	{
		return vertices.size();
	}

	std::size_t getIndexCount() const // Returns total number of indices
	{
		return indices.size();
	}
};