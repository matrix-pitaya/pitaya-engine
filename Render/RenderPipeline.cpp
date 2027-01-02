#include<Render/RenderPipeline.h>
#include<Render/Frontend/Renderer.h>

#include<Core/Utils/Console.h>

#include<Hook/def.h>
#include<limits>

void Pitaya::Render::RenderPipeline::Execute(Pitaya::Core::PassKey<Pitaya::Engine::Engine> passkey, Pitaya::Render::Renderer* renderer)
{
	INVOKE_PRERENDERPIPELINEEXECUTE_HOOK(passkey, this)
#if defined(PITAYA_RENDER_TRACE)
	Pitaya::Core::Print(Pitaya::Core::Color::Green, "Begin Render Frame");
#endif
	renderer->BeginRenderFrame(Pitaya::Core::PassKey<Pitaya::Render::RenderPipeline>()); // Clear the write buffer for this frame.

	// Build shadow data for this frame.
	BuildShadowData(renderer);

	// Submit the render graph.
	SubmitRenderGraph(renderer);

	// Swap buffers and wake the render thread to consume the commands and SSBO data.
	renderer->EndRenderFrame(Pitaya::Core::PassKey<Pitaya::Render::RenderPipeline>());
#if defined(PITAYA_RENDER_TRACE)
	Pitaya::Core::Print(Pitaya::Core::Color::Green, "End Render Frame\n");
#endif
}
void Pitaya::Render::RenderPipeline::BuildShadowData(Pitaya::Render::Renderer* renderer)
{
	// Count lights that cast shadows and reset each shadow slice index to -1.
	uint32_t dirCount = 0, spotCount = 0, pointCount = 0;
	for (auto& light : graph.Lights)
	{
		light.Params.w = -1.0f;
		if (light.Direction.w <= 0.0f) { continue; }
		switch (static_cast<uint32_t>(light.Position_Type.w))
		{
			case 0: ++dirCount;   break;
			case 1: ++pointCount; break;
			case 2: ++spotCount;  break;
		}
	}

	graph.DirLightShadowCount = dirCount;
	graph.SpotLightShadowCount = spotCount;
	graph.PointLightShadowCount = pointCount;

	// Skip shadows if there are no passes or no lights that cast shadows.
	if ((graph.Passes.empty()) || (dirCount == 0 && spotCount == 0 && pointCount == 0)) { return; }

	// Spotlight shadows are camera-independent, so all passes share one matrix per light.
	uint32_t spotSoFar = 0;
	for (uint32_t i = 0; i < graph.Lights.size(); ++i)
	{
		auto& light = graph.Lights[i];
		if (static_cast<uint32_t>(light.Position_Type.w) != 2 ||
			light.Direction.w <= 0.0f) { continue; }

		ShadowCasterSlice slice;
		slice.LightType = 2;
		slice.LightIndex = i;
		slice.PassIndex = UINT32_MAX;
		slice.MatrixOffset = graph.ShadowMatrices.size();
		slice.MatrixCount = 1;
		slice.LayerOffset = spotSoFar;
		slice.NearPlane = 0.1f;
		slice.FarPlane = light.Params.x;

		graph.ShadowMatrices.emplace_back(1.0f);
		ComputeSpotShadowMatrix(glm::vec3(light.Position_Type), glm::normalize(glm::vec3(light.Direction)),
			light.Params.z, light.Params.x, slice.MatrixOffset);

		light.Params.w = static_cast<float>(spotSoFar);
		graph.ShadowSlices.emplace_back(slice);
		++spotSoFar;
	}

	// All camera passes share the six shadow matrices of each point light.
	uint32_t pointSoFar = 0;
	for (uint32_t i = 0; i < static_cast<uint32_t>(graph.Lights.size()); ++i)
	{
		auto& light = graph.Lights[i];
		if (static_cast<uint32_t>(light.Position_Type.w) != 1 ||
			light.Direction.w <= 0.0f) { continue; }

		ShadowCasterSlice slice;
		slice.LightType = 1;
		slice.LightIndex = i;
		slice.PassIndex = UINT32_MAX;
		slice.MatrixOffset = static_cast<uint32_t>(graph.ShadowMatrices.size());
		slice.MatrixCount = POINT_SHADOW_FACE_COUNT;
		slice.LayerOffset = pointSoFar * POINT_SHADOW_FACE_COUNT;
		slice.NearPlane = 0.1f;
		slice.FarPlane = light.Params.x;

		for (uint32_t f = 0; f < POINT_SHADOW_FACE_COUNT; ++f)
		{
			graph.ShadowMatrices.emplace_back(1.0f);
		}

		ComputePointShadowMatrices(glm::vec3(light.Position_Type), light.Params.x, slice.MatrixOffset);
		light.Params.w = static_cast<float>(pointSoFar);
		graph.ShadowSlices.emplace_back(slice);
		++pointSoFar;
	}

	// Build cascades for each directional light in each camera pass.
	for (uint32_t passIdx = 0; passIdx < graph.Passes.size(); ++passIdx)
	{
		const auto& pass = graph.Passes[passIdx];
		uint32_t dirSoFar = 0;

		for (uint32_t i = 0; i < static_cast<uint32_t>(graph.Lights.size()); ++i)
		{
			const auto& light = graph.Lights[i];
			if (static_cast<uint32_t>(light.Position_Type.w) != 0 ||
				light.Direction.w <= 0.0f) { continue; }

			ShadowCasterSlice slice;
			slice.LightType = 0;
			slice.LightIndex = i;
			slice.PassIndex = passIdx;
			slice.MatrixOffset = static_cast<uint32_t>(graph.ShadowMatrices.size());
			slice.MatrixCount = CSM_CASCADE_COUNT;
			slice.NearPlane = pass.NearClip;
			slice.FarPlane = pass.FarClip;
			slice.LayerOffset = (passIdx * dirCount + dirSoFar) * CSM_CASCADE_COUNT;

			for (uint32_t c = 0; c < CSM_CASCADE_COUNT; ++c)
			{
				graph.ShadowMatrices.emplace_back(1.0f);
			}

			ComputeCSMCascades(pass.CameraSnapshot, pass.NearClip, pass.FarClip, glm::normalize(glm::vec3(light.Direction)), slice.MatrixOffset);

			graph.ShadowSlices.emplace_back(slice);
			++dirSoFar;
		}
	}
}
void Pitaya::Render::RenderPipeline::SubmitRenderGraph(Pitaya::Render::Renderer* renderer)
{
	// Submit the scene environment.
	renderer->SubmitSceneEnv(Pitaya::Core::PassKey<Pitaya::Render::RenderPipeline>(), graph.SceneEnv);

	// Submit shadow slices, matrices, and cascade splits.
	renderer->SubmitLightShadow(Pitaya::Core::PassKey<Pitaya::Render::RenderPipeline>(), { graph.ShadowSlices, graph.ShadowMatrices,
		graph.CascadeSplits, graph.DirLightShadowCount, graph.SpotLightShadowCount, graph.PointLightShadowCount });

	// Submit shadow casters visible to each light.
	for (const auto& slice : graph.ShadowSlices)
	{
		for (uint32_t m = 0; m < slice.MatrixCount; ++m)
		{
			uint32_t layer = slice.LayerOffset + m;
			const glm::mat4& shadowVP = graph.ShadowMatrices[slice.MatrixOffset + m];
			Pitaya::Core::Frustum lightFrustum{ shadowVP };
#if defined(PITAYA_RENDER_TRACE)
			Pitaya::Core::Print(Pitaya::Core::Color::Yellow, "Begin Shadow Pass");
#endif
			renderer->BeginShadowPass(Pitaya::Core::PassKey<Pitaya::Render::RenderPipeline>(), { slice.LightType, layer, shadowVP });
			[[maybe_unused]] uint32_t submitCount = 0;
			for (const auto& item : graph.Items)
			{
				if (item.EnableShadowCast && lightFrustum.IsVisible(item.Mesh ? item.Mesh->BoundingBox.ToWorld(item.Model)
					: Pitaya::Core::AABB({ glm::vec3(-0.5f), glm::vec3(0.5f) }).ToWorld(item.Model)))
				{
					renderer->SubmitCastShadowItem(Pitaya::Core::PassKey<Pitaya::Render::RenderPipeline>(), item);
					++submitCount;
				}
			}
#if defined(PITAYA_RENDER_TRACE)
			Pitaya::Core::Print(Pitaya::Core::Color::Blue, "Shadow Cast Commit Count:%u", submitCount);
#endif
			renderer->EndShadowPass(Pitaya::Core::PassKey<Pitaya::Render::RenderPipeline>());
#if defined(PITAYA_RENDER_TRACE)
			Pitaya::Core::Print(Pitaya::Core::Color::Yellow, "End Shadow Pass");
#endif
		}
	}

	// Use the light counts to compute the starting index of each shadow slice group.
	uint32_t spotCount = graph.SpotLightShadowCount;
	uint32_t pointCount = graph.PointLightShadowCount;
	uint32_t dirCount = graph.DirLightShadowCount;

	// Submit each camera pass.
	for (uint32_t passIdx = 0; passIdx < static_cast<uint32_t>(graph.Passes.size()); ++passIdx)
	{
#if defined(PITAYA_RENDER_TRACE)
		Pitaya::Core::Print(Pitaya::Core::Color::Yellow, "Begin Pass");
#endif
		auto& pass = graph.Passes[passIdx];
		pass.LightCount = static_cast<uint32_t>(graph.Lights.size());	// Record the light count for this pass.
		uint32_t dirSoFar = 0, spotSoFar = 0, pointSoFar = 0;			// Track slice indices for the light snapshot of this pass.
		for (const auto& sceneLight : graph.Lights)
		{
			LightInfo localLight = sceneLight; // Keep the shared light unchanged.
			if (sceneLight.Direction.w > 0.0f)	// Assign a slice only if the light casts shadows.
			{
				uint32_t type = static_cast<uint32_t>(localLight.Position_Type.w);
				switch (type)
				{
					case 0:	// Each pass has its own directional light cascades.
						localLight.Params.w = static_cast<float>(spotCount + pointCount + passIdx * dirCount + dirSoFar);
						++dirSoFar;
						break;

					case 1:	// Point light slices follow the spotlight slices and are shared across passes.
						localLight.Params.w = static_cast<float>(spotCount + pointSoFar);
						++pointSoFar;
						break;

					case 2:	// All passes share spotlight slices.
						localLight.Params.w = static_cast<float>(spotSoFar);
						++spotSoFar;
						break;
				}
			}
			renderer->SubmitLight(Pitaya::Core::PassKey<Pitaya::Render::RenderPipeline>(), localLight);
		}
		renderer->BeginPass(Pitaya::Core::PassKey<Pitaya::Render::RenderPipeline>(), pass);	// BeginPass updates the camera UBO for this pass.
		if (graph.SceneEnv.SkyBox) { renderer->SubmitDrawSkybox(Pitaya::Core::PassKey<Pitaya::Render::RenderPipeline>()); }
		Pitaya::Core::Frustum frustum = pass.CameraSnapshot.CreateFrustum();
		[[maybe_unused]] uint32_t submitCount = 0;
		for (auto& item : graph.Items)	// Cull render items against the layer mask and camera frustum.
		{
			if (pass.CullingMask.HasBits(item.LayerMask.GetEnum()) &&
				frustum.IsVisible(item.Mesh ? item.Mesh->BoundingBox.ToWorld(item.Model) :
					Pitaya::Core::AABB({ glm::vec3(-0.5f), glm::vec3(0.5f) }).ToWorld(item.Model)))
			{
				renderer->Submit(Pitaya::Core::PassKey<Pitaya::Render::RenderPipeline>(), item);
				++submitCount;
			}
		}
#if defined(PITAYA_RENDER_TRACE)
		Pitaya::Core::Print(Pitaya::Core::Color::Blue, "Commit Count:%u", submitCount);
#endif
		renderer->EndPass(Pitaya::Core::PassKey<Pitaya::Render::RenderPipeline>()); // Sort and batch the draws into instanced commands in the write buffer.
		const std::span<const PostProcessStep> steps(graph.PostProcessSteps.data(), graph.PostProcessSteps.size());
		renderer->SubmitPostProcess(Pitaya::Core::PassKey<Pitaya::Render::RenderPipeline>(), pass,
			steps.subspan(pass.PostProcessOffset, pass.PostProcessCount));
#if defined(PITAYA_RENDER_TRACE)
		Pitaya::Core::Print(Pitaya::Core::Color::Yellow, "End Pass");
#endif
	}

	if (INVOKE_SHOULDSKIPFINALBLIT_HOOK)
		return;

	renderer->SubmitBlitToScreen(Pitaya::Core::PassKey<Pitaya::Render::RenderPipeline>());
#if defined(PITAYA_RENDER_TRACE)
	Pitaya::Core::Print(Pitaya::Core::Color::Red, "Blit Main To Screen Back Buffer");
#endif
}
void Pitaya::Render::RenderPipeline::ComputeCSMCascades(const Pitaya::Core::CameraSnapshot& cameraSnap, float nearClip, float farClip, glm::vec3 lightDir, uint32_t matrixOffset)
{
	// Blend logarithmic and linear spacing for the cascade splits.
	constexpr const float lambda = 0.75f;
	float splits[CSM_CASCADE_COUNT + 1] = {};
	splits[0] = nearClip;
	for (uint32_t i = 1; i <= CSM_CASCADE_COUNT; ++i)
	{
		float p = static_cast<float>(i) / static_cast<float>(CSM_CASCADE_COUNT);
		float logSplit = nearClip * std::pow(farClip / nearClip, p);
		float linSplit = nearClip + (farClip - nearClip) * p;
		splits[i] = lambda * logSplit + (1.0f - lambda) * linSplit;
	}

	// Store the far distance of each cascade.
	CascadeSplitInfo splitInfo;
	splitInfo.Distances = glm::vec4(splits[1], splits[2], splits[3], splits[4]);
	graph.CascadeSplits.emplace_back(splitInfo);

	// Extract the eight corners of the full camera frustum.
	glm::mat4 invCamVP = glm::inverse(cameraSnap.ViewProjection);
	ExtractFrustumCorners(invCamVP);

	for (uint32_t c = 0; c < CSM_CASCADE_COUNT; ++c)
	{
		// Interpolate along each frustum edge to locate the near and far planes of this cascade.
		float tNear = (splits[c] - nearClip) / (farClip - nearClip);
		float tFar = (splits[c + 1] - nearClip) / (farClip - nearClip);

		glm::vec3 cascadeCorners[8];
		for (uint32_t i = 0; i < 4; ++i)
		{
			glm::vec3 ray = graph.FrustumCorners[i + 4] - graph.FrustumCorners[i];
			cascadeCorners[i] = graph.FrustumCorners[i] + ray * tNear;
			cascadeCorners[i + 4] = graph.FrustumCorners[i] + ray * tFar;
		}

		// Find the center of the cascade frustum.
		glm::vec3 center(0.0f);
		for (uint32_t i = 0; i < 8; ++i)
		{
			center += cascadeCorners[i];
		}
		center /= 8.0f;

		// Build the light view matrix with an up vector that avoids the light axis.
		glm::vec3 up = (std::abs(glm::dot(glm::normalize(lightDir), glm::vec3(0, 1, 0))) > 0.999f)
			? glm::vec3(0, 0, 1) : glm::vec3(0, 1, 0);
		glm::mat4 lightView = glm::lookAt(center - lightDir, center, up);

		// Compute the cascade bounds in light space.
		glm::vec3 minBB(std::numeric_limits<float>::max());
		glm::vec3 maxBB(std::numeric_limits<float>::lowest());
		for (uint32_t i = 0; i < 8; ++i)
		{
			glm::vec3 ls = glm::vec3(lightView * glm::vec4(cascadeCorners[i], 1.0f));
			minBB = glm::min(minBB, ls);
			maxBB = glm::max(maxBB, ls);
		}

		// Snap the bounds to shadow texels to reduce shimmering as the camera moves.
		float texelSize = (maxBB.x - minBB.x) / static_cast<float>(Pitaya::Render::Renderer::RenderKit::ShadowAtlas::CSMResolution);
		minBB.x = std::floor(minBB.x / texelSize) * texelSize;
		maxBB.x = std::floor(maxBB.x / texelSize) * texelSize;
		minBB.y = std::floor(minBB.y / texelSize) * texelSize;
		maxBB.y = std::floor(maxBB.y / texelSize) * texelSize;

		// Extend the depth range toward the light to include off-camera shadow casters.
		float zExtend = maxBB.z - minBB.z;
		float zNear = -maxBB.z - zExtend * 5.0f;  // Move the near plane back by five times the cascade depth.
		float zFar = -minBB.z;

		// Fit an orthographic projection to the cascade.
		glm::mat4 lightProj = glm::ortho(minBB.x, maxBB.x, minBB.y, maxBB.y, zNear, zFar);
		graph.ShadowMatrices[matrixOffset + c] = lightProj * lightView;
	}
}
void Pitaya::Render::RenderPipeline::ComputeSpotShadowMatrix(glm::vec3 lightPos, glm::vec3 lightDir, float outerAngleCos, float radius, uint32_t matrixOffset)
{
	float outerAngle = glm::acos(glm::clamp(outerAngleCos, -1.0f, 1.0f));
	float fov = outerAngle * 2.0f;
	fov = glm::clamp(fov, glm::radians(1.0f), glm::radians(179.0f));

	glm::mat4 proj = glm::perspective(fov, 1.0f, 0.1f, radius);
	glm::vec3 up = (std::abs(glm::dot(lightDir, glm::vec3(0, 1, 0))) > 0.999f)
		? glm::vec3(0, 0, 1) : glm::vec3(0, 1, 0);
	glm::mat4 view = glm::lookAt(lightPos, lightPos + lightDir, up);

	graph.ShadowMatrices[matrixOffset] = proj * view;
}
void Pitaya::Render::RenderPipeline::ComputePointShadowMatrices(glm::vec3 lightPos, float radius, uint32_t matrixOffset)
{
	glm::mat4 proj = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, radius);

	// Face directions and up vectors in cubemap face order.
	static constexpr const glm::vec3 dirs[6] = { { 1,0,0}, {-1,0,0}, {0, 1,0}, {0,-1,0}, {0,0, 1}, {0,0,-1} };
	static constexpr const glm::vec3 ups[6] = { {0,-1,0}, { 0,-1,0}, {0,0,1}, { 0,0,-1}, {0,-1,0}, {0,-1,0} };

	for (uint32_t f = 0; f < 6; ++f)
	{
		glm::mat4 view = glm::lookAt(lightPos, lightPos + dirs[f], ups[f]);
		graph.ShadowMatrices[matrixOffset + f] = proj * view;
	}
}
void Pitaya::Render::RenderPipeline::ExtractFrustumCorners(glm::mat4 invViewProj)
{
	static constexpr const glm::vec4 ndcCorners[8] =
	{
		{ -1, -1, -1, 1 }, {  1, -1, -1, 1 },
		{  1,  1, -1, 1 }, { -1,  1, -1, 1 },
		{ -1, -1,  1, 1 }, {  1, -1,  1, 1 },
		{  1,  1,  1, 1 }, { -1,  1,  1, 1 },
	};

	for (uint32_t i = 0; i < 8; ++i)
	{
		glm::vec4 world = invViewProj * ndcCorners[i];
		graph.FrustumCorners[i] = glm::vec3(world) / world.w;
	}
}
