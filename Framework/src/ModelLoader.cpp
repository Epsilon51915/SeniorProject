// Source: https://github.com/assimp/assimp.git
// https://the-asset-importer-lib-documentation.readthedocs.io/en/latest/about/index.html
#include <assimp/Importer.hpp> // C++ Importer interface
#include <assimp/scene.h> // Output data structure
#include <assimp/postprocess.h> // Post processing flags
#include <assimp/config.h> // Configuration properties
#include "ModelLoader.h"

// Loads a model with its meshes
bool ModelLoader::loadModel(const std::string& filePath)
{
	meshes.clear(); // Removes previously loaded Meshes

	Assimp::Importer importer; // Create the importer for manging model files
	importer.SetPropertyBool(AI_CONFIG_PP_PTV_KEEP_HIERARCHY, true); // Preserves mesh separation during aiProcess_PreTransformVertices

	const aiScene* scene = importer.ReadFile //  Pointer to an assimps scenes where it contains imported model meshes and other information
	(
		filePath,
		aiProcess_Triangulate | // convertes polygons into triangles. ex.) square face into two triangles
		aiProcess_GenNormals | // Generrates surface normals
		aiProcess_JoinIdenticalVertices |
		aiProcess_PreTransformVertices  // Applies tranformations directly to vertex positions
	);
	// CHeck that the model contains any meshes
	if (!scene || !scene->HasMeshes())
	{
		std::cout << "Failed to load model! " << importer.GetErrorString() << '\n';
		return false;
	}
	// COnvert assimp mesh into our own mesh
	for (unsigned int i = 0; i < scene->mNumMeshes; i++)
	{
		Mesh mesh = processMesh(scene->mMeshes[i]);

		if (!mesh.isEmpty())
		{
			meshes.push_back(std::move(mesh));
		}
	}
	return !meshes.empty();
}

// Convert assimps meshes into our own mesh structure
Mesh ModelLoader::processMesh(const aiMesh* mesh)
{
	Mesh result; // an empty instance of our mesh structure

	// Extract the vertices
	for (unsigned int i = 0; i < mesh->mNumVertices; i++)
	{
		MeshVertex vertex{};

		// Get vertex positions
		vertex.position = glm::vec3
		(
			mesh->mVertices[i].x,
			mesh->mVertices[i].y,
			mesh->mVertices[i].z
		);
		// Get vertex normals
		vertex.normal = glm::vec3(0.0f);
		if (mesh->HasNormals())
		{
			vertex.normal = glm::vec3
			(
				mesh->mNormals[i].x,
				mesh->mNormals[i].y,
				mesh->mNormals[i].z
			);
		}
		// store vertex within our structure
		result.vertices.push_back(vertex);
	}
	// Extract the indices from each face
	for (unsigned int i = 0; i < mesh->mNumFaces; i++)
	{
		const aiFace& face = mesh->mFaces[i];

		// Skip over faces that aren't traingles
		if (face.mNumIndices != 3)
		{
			continue;
		}
		// Store each index within our own structure
		for (unsigned int j = 0; j < face.mNumIndices; j++)
		{
			result.indices.push_back(face.mIndices[j]);
		}
	}
	return result;
}