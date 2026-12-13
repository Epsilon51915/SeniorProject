#pragma once
// Assimp model importing
// Source: https://github.com/assimp/assimp.git
// https://the-asset-importer-lib-documentation.readthedocs.io/en/latest/about/index.html

#include <string>  
#include <vector> 
#include <cstddef>
#include <filesystem>
#include <iostream>

#include "Mesh.h"

// Forward Declaration of assimp's mesh structure
struct aiMesh;

class ModelLoader
{
public:
	bool loadModel(const std::string& filePath); // Loads geometry from a model file

	const std::vector<Mesh>& getMeshes() const // Read only refence to the imported meshes
	{
		return meshes;
	}

	std::size_t getMeshCount() const // Returns total number of imported meshes
	{
		return meshes.size();
	}

private:
	std::vector<Mesh> meshes;
	Mesh processMesh(const aiMesh* mesh); // Converts assimp's mesh data into our frameworks geometry
};