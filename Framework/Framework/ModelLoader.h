// Source: https://github.com/assimp/assimp.git
// https://the-asset-importer-lib-documentation.readthedocs.io/en/latest/about/index.html

#include <assimp/Importer.hpp> // C++ Importer interface
#include <assimp/scene.h> // Output data structure
#include <assimp/postprocess.h> // Post processing flags

#include "Mesh.h"

class ModelLoader
{
public:
	Assimp::Importer importer;
	bool loadModel(const std::string& filePath); // Load a 3D mesh from a file

private:
	std::vector<Mesh> meshes; // Stores all meshes that make a model
};
