#pragma once


//struct EngineStats {
//	float frameTime;
//	float fps;
//	int triangleCount;
//	int drawcallCount;
//	float sceneUpdateTime;
//	float meshDrawTime;
//};
//

//
//struct GPUDrawPushConstants {
//	// model matrix
//	glm::mat4 worldMatrix;
//
//	// GPU buffer's device address
//	// Used in shaders to access vertex data directly
//	VkDeviceAddress vertexBuffer;
//};
//
////struct HDRImageData {
////	std::vector<float> pixels;
////	uint32_t width = 0;
////	uint32_t height = 0;
////};
//
//struct Vertex {
//	glm::vec3 position;
//	float uv_x;
//	glm::vec3 normal;
//	float uv_y;
//	glm::vec4 color;
//	glm::vec4 tangent;
//};
//
//struct GPUSceneData {
//	glm::mat4 view;
//	glm::mat4 proj;
//	glm::mat4 viewproj;
//
//	glm::mat4 lightViewProj;
//
//	glm::vec4 ambientColor;
//	glm::vec4 sunlightDirection; //w for sun power
//	glm::vec4 
// ;
//
//	glm::vec4 cameraPos;
//};
//
//enum class GPUAlphaMode : uint32_t {
//	Opaque = 0,
//	Mask   = 1,
//	Blend  = 2
//};
//
//// hold the resources for mesh drawing
//struct GPUMeshBuffers {
//	AllocatedBuffer indexBuffer;
//	AllocatedBuffer vertexBuffer;
//	VkDeviceAddress vertexBufferAddress;
//};
//

//
//enum class ShadingType {
//	Phong,
//	PBR
//};
//

//
//namespace gltf {
//W	struct Material {
//		MaterialInstance data;
//	};
//};
//
//struct GeoSurface {
//	uint32_t startIndex;
//	uint32_t count;
//	Bounds bounds;
//	std::shared_ptr<gltf::Material> material;
//};
//
//struct MeshAsset {
//	std::string name;
//
//	std::vector<GeoSurface> surfaces;
//	GPUMeshBuffers meshBuffers;
//};

//struct DrawContext;
//
//// base class for a renderable dynamic object
//class IRenderable {
//
//	virtual void Draw(const glm::mat4& topMatrix, DrawContext& ctx) = 0;
//};
//
//// implementation of a drawable scene node.
//// the scene node can hold children and will also keep a transform to propagate
//// to them
//struct Node : public IRenderable {
//
//	// parent pointer must be a weak pointer to avoid circular dependencies
//	std::weak_ptr<Node> parent;
//	std::vector<std::shared_ptr<Node>> children;
//
//	glm::mat4 localTransform;
//	glm::mat4 worldTransform;
//
//	void refreshTransform(const glm::mat4& parentMatrix)
//	{
//		worldTransform = parentMatrix * localTransform;
//		for (auto c : children) {
//			c->refreshTransform(worldTransform);
//		}
//	}
//
//	virtual void Draw(const glm::mat4& topMatrix, DrawContext& ctx)
//	{
//		// draw children
//		for (auto& c : children) {
//			c->Draw(topMatrix, ctx);
//		}
//	}
//};



#include <cstdint>
#include <limits>

namespace Third
{
	using u8 = uint8_t;
	using u16 = uint16_t;
	using u32 = uint32_t;
	using u64 = uint64_t;

	using i8 = int8_t;
	using i16 = int16_t;
	using i32 = int32_t;
	using i64 = int64_t;

	using f32 = float;
	using f64 = double;

	inline constexpr u32 InvalidIndex = std::numeric_limits<u32>::max();
}

