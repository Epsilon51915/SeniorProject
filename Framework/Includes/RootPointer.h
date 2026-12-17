#pragma once
/*
*   Sourced from: https://github.com/sebbbi/NoGraphicsAPI/blob/main/examples/cube/cube_shared.h
*   TODO: Adjust naming and structs for meshes
*/
#include <ShaderTypes.h>
//#include <glm/>

struct CubeVertex
{
    float4 position;
    float2 uv;
};

struct CubeRootArguments
{
    CubeVertex* vertices;
    uint32_t root_alignment_padding0[2];
	float4x4 transform;
    float4 color;
	//glm::mat4 transform;
    float4 modelColor; // Customizable model color passed to the shader
    float brightness; // Customizable brightness
};