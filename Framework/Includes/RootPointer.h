/*
*   We redefined float4x4 and float4 here because we don't want to accidently override Slang's types
*/
#pragma once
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
	//glm::mat4 transform;
    float4 modelColor; // Customizable model color passed to the shader
    float brightness; // Customizable brightness
};