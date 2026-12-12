// Written by Michael Biaggini and Tyler Caroll
#pragma once
// Source: https://github.com/assimp/assimp.git
// https://the-asset-importer-lib-documentation.readthedocs.io/en/latest/about/index.html

#include <assimp/Importer.hpp> // C++ Importer interface
#include <assimp/scene.h> // Output data structure
#include <assimp/postprocess.h> // Post processing flags
#include <cstdint>
#include <iostream>
#include <filesystem>

#include "Mesh.h"

class ModelLoader
{
public:
	bool loadModel(const std::string& filePath); // Load a 3D mesh from a file
	std::vector<Mesh> meshes; // Stores all meshes that make a model

private:
	Mesh processMesh(const aiMesh* mesh); // Converts assimps mesh structure into our own
};
