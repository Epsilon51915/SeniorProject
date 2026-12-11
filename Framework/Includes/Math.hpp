#pragma once
#include <ShaderTypes.h>
#include <assert.h>
#include <math.h>
#include <stddef.h>

typedef float Simd4 __attribute__((ext_vector_type(4)));

inline Simd4 load(const float4& value) noexcept {
	Simd4 result;
	__builtin_memcpy(&result, &value, sizeof(result));
	return result;
}

inline float4 store(Simd4 value) noexcept {
	float4 result;
	__builtin_memcpy(&result, &value, sizeof(result));
	return result;
}

inline Simd4 linear_combination(Simd4 coefficients, Simd4 row0, Simd4 row1, Simd4 row2, Simd4 row3) noexcept {
	Simd4 result = coefficients.x * row0;
	result = __builtin_elementwise_fma(Simd4(coefficients.y), row1, result);
	result = __builtin_elementwise_fma(Simd4(coefficients.z), row2, result);
	return __builtin_elementwise_fma(Simd4(coefficients.w), row3, result);
}

inline float4x4 transpose(const float4x4& matrix) noexcept {
	const Simd4 row0 = load(matrix.rows[0]);
	const Simd4 row1 = load(matrix.rows[1]);
	const Simd4 row2 = load(matrix.rows[2]);
	const Simd4 row3 = load(matrix.rows[3]);
	const Simd4 even01 = __builtin_shufflevector(row0, row1, 0, 4, 2, 6);
	const Simd4 odd01 = __builtin_shufflevector(row0, row1, 1, 5, 3, 7);
	const Simd4 even23 = __builtin_shufflevector(row2, row3, 0, 4, 2, 6);
	const Simd4 odd23 = __builtin_shufflevector(row2, row3, 1, 5, 3, 7);
	return { .rows = {
		store(__builtin_shufflevector(even01, even23, 0, 1, 4, 5)),
		store(__builtin_shufflevector(odd01, odd23, 0, 1, 4, 5)),
		store(__builtin_shufflevector(even01, even23, 2, 3, 6, 7)),
		store(__builtin_shufflevector(odd01, odd23, 2, 3, 6, 7)),
	} };
}


constexpr float dot(float2 lhs, float2 rhs) noexcept {
	return lhs.x * rhs.x + lhs.y * rhs.y;
}
constexpr float dot(float3 lhs, float3 rhs) noexcept {
	return lhs.x * rhs.x + lhs.y * rhs.y + lhs.z * rhs.z;
}
// TODO: get these defined
constexpr float dot(float4 lhs, float4 rhs) noexcept {
#		if !defined(__aarch64__)
	if (!__builtin_is_constant_evaluated())
		return _mm_cvtss_f32(_mm_dp_ps(load(lhs), load(rhs), 0xf1));
#		endif
	return lhs.x * rhs.x + lhs.y * rhs.y + lhs.z * rhs.z + lhs.w * rhs.w;
}
constexpr float dot(quaternion lhs, quaternion rhs) noexcept {
	return lhs.x * rhs.x + lhs.y * rhs.y + lhs.z * rhs.z + lhs.w * rhs.w;
}


constexpr float4x4 rotation(quaternion value) noexcept {
	const float3x3 matrix = quaternion_to_matrix(value);
	return { { { matrix.rows[0].x, matrix.rows[0].y, matrix.rows[0].z, 0.0f },
			   { matrix.rows[1].x, matrix.rows[1].y, matrix.rows[1].z, 0.0f },
			   { matrix.rows[2].x, matrix.rows[2].y, matrix.rows[2].z, 0.0f },
			   { 0.0f, 0.0f, 0.0f, 1.0f } } };
}

inline float4x4 perspective_rh_zo(float vertical_field_of_view, float aspect, float near_plane, float far_plane) noexcept {
	assert(aspect != 0.0f);
	assert(near_plane > 0.0f && far_plane > 0.0f && far_plane != near_plane);
	const float focal_length = 1.0f / ::tanf(vertical_field_of_view * 0.5f);
	return { { { focal_length / aspect, 0.0f, 0.0f, 0.0f },
			   { 0.0f, focal_length, 0.0f, 0.0f },
			   { 0.0f, 0.0f, far_plane / (near_plane - far_plane), near_plane * far_plane / (near_plane - far_plane) },
			   { 0.0f, 0.0f, -1.0f, 0.0f } } };
}

inline float4x4 look_at_rh(float3 eye, float3 center, float3 up) noexcept {
	const float3 forward = normalize(center - eye);
	const float3 side = normalize(cross(forward, up));
	const float3 camera_up = cross(side, forward);
	return { { { side.x, side.y, side.z, -dot(side, eye) },
			   { camera_up.x, camera_up.y, camera_up.z, -dot(camera_up, eye) },
			   { -forward.x, -forward.y, -forward.z, dot(forward, eye) },
			   { 0.0f, 0.0f, 0.0f, 1.0f } } };
}