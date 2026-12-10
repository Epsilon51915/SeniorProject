/*
*   We redefined float4x4 and float4 here because we don't want to accidently override Slang's types
*/
#pragma once
#include <cstdint>

// These are shader types
typedef uint8_t uint8;
typedef int8_t int8;
typedef uint16_t uint16;
typedef int16_t int16;
typedef uint32_t uint32;
typedef int32_t int32;
typedef uint64_t uint64;
typedef int64_t int64;

// NOTE: For some reason NOAPI creates these when supposedly it shouldn't need it as it can overwrite SLANG'S float2 and float4 types, but this is required?
struct float4 {
	float x;
	float y;
	float z;
	float w;

	constexpr float& operator[](size_t index) noexcept { return index == 0 ? x : (index == 1 ? y : (index == 2 ? z : w)); }
	constexpr const float& operator[](size_t index) const noexcept { return index == 0 ? x : (index == 1 ? y : (index == 2 ? z : w)); }
};

struct float2 {
	float x;
	float y;

	constexpr float& operator[](size_t index) noexcept { return index == 0 ? x : y; }
	constexpr const float& operator[](size_t index) const noexcept { return index == 0 ? x : y; }
};

/*
*	x y z w
*	x y z w
*	x y z w
*	x y z w
*/
//struct float4x4 {
//	float4 rows[4];
//
//	constexpr float4& operator[](size_t index) noexcept { return rows[index]; }
//	constexpr const float4& operator[](size_t index) const noexcept { return rows[index]; }
//};

struct CubeVertex
{
    float4 position;
    float2 uv;
};

struct CubeRootArguments
{
    CubeVertex* vertices;
    uint32_t root_alignment_padding0[2];
	//float4x4 transform;
	glm::mat4 transform;
};