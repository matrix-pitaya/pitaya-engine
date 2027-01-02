#pragma once

#include<Core/PassKey/PassKey.h>
#include<Window/Common/FuncTable.h>
#include<Editor/GUI/Panel/HierarchyPanel.h>
#include<Editor/GUI/Panel/SceneViewportPanel.h>
#include<Editor/GUI/Panel/GameViewportPanel.h>
#include<Editor/GUI/Panel/InspectorPanel.h>
#include<Editor/GUI/Panel/ConsolePanel.h>
#include<Editor/GUI/Panel/ProfilerPanel.h>
#include<Editor/GUI//Panel/PreferencesPanel.h>
#include<Editor/GUI/Panel/ProjectPanel.h>
#include<Editor/GUI/Panel/UtilsPanel.h>
#include<Editor/Common/TransformTool.h>

#include<array>
#include<filesystem>
#include<atomic>
#include<cstring>
#include<glm.hpp>

namespace Pitaya::Editor
{
	class Editor;
	class GUI
	{
		friend class Pitaya::Editor::Editor;
	private:
		class Drawer
		{
			friend class Pitaya::Editor::GUI;
		private:
			struct Buffer
			{
				ImDrawData DrawData;
				ImVector<ImDrawList*> DrawLists;
				glm::uvec2 WindowSize;
			};

		private:
			Drawer() = default;
			~Drawer() = default;

		public:
			Drawer(const Drawer&) = delete;
			Drawer& operator=(const Drawer&) = delete;
			Drawer(Drawer&&) = delete;
			Drawer& operator=(Drawer&&) = delete;

		private:
			inline bool Initialize(void* nativeWindow)
			{
				this->nativeWindow = nativeWindow;
				glm::uvec2 windowSize = Pitaya::Window::GetWindowSize();
				buffers[0].WindowSize = windowSize;
				buffers[1].WindowSize = windowSize;
				return true;
			}
			inline void Release()
			{
				for (auto& buffer : buffers)
				{
					buffer.DrawData.Clear();
					buffer.DrawData.CmdLists.clear();
					buffer.DrawLists.clear_delete();
				}
				textureUploadPending.store(false, std::memory_order_relaxed);
				this->nativeWindow = nullptr;
			}
			inline void WaitForTextureUpload() const noexcept
			{
				if (textureUploadPending.load(std::memory_order_acquire))
					textureUploadPending.wait(true, std::memory_order_acquire);
			}

		public:
			void Draw(Pitaya::Core::PassKey<Editor>);	//MOUNT_POSTRENDERPACKETPARSECOMMAND_HOOK first step

		public:
			inline void SwapBuffer(Pitaya::Core::PassKey<Editor>) noexcept	//MOUNT_POSTRENDERPACKETSWAPBUFFER_HOOK
			{
				if (buffers[writeIndex].DrawData.Textures)
					textureUploadPending.store(true, std::memory_order_release);
				writeIndex = 1 - writeIndex;
			}
			inline void CreateFrontDrawData(Pitaya::Core::PassKey<Editor>)	//MOUNT_PRERENDERERENDRENDERFRAME_HOOK
			{
				CreateDrawData(writeIndex);
			}
			inline void ReleaseFrontDrawData(Pitaya::Core::PassKey<Editor>)	//MOUNT_POSTRENDERERBEGINRENDERFRAME_HOOK
			{
				buffers[writeIndex].DrawData.Clear();
			}
			inline void ReleaseBackDrawData(Pitaya::Core::PassKey<Editor>)	//MOUNT_POSTRENDERPACKETPARSECOMMAND_HOOK invoke after Draw
			{
				auto& data = buffers[1 - writeIndex].DrawData;
				if (data.Textures)
				{
					textureUploadPending.store(false, std::memory_order_release);
					textureUploadPending.notify_one();
				}
				data.Clear();
			}
			inline bool HasRenderDrawData(Pitaya::Core::PassKey<Editor>)	//MOUNT_HASADDITIONALDRAWDATA_HOOK
			{
				return buffers[1 - writeIndex].DrawData.CmdLists.Size > 0;
			}

		private:
			template<typename T>
			inline static void CopyBuffer(ImVector<T>& destination, const ImVector<T>& source)
			{
				// ImVector assignment frees the previous allocation. Resize keeps its capacity.
				destination.resize(source.Size);
				if (!source.empty())
					std::memcpy(destination.Data, source.Data, static_cast<std::size_t>(source.Size) * sizeof(T));
			}
			inline static void CopyDrawList(ImDrawList* destination, const ImDrawList* source)
			{
				destination->Flags = source->Flags;
				CopyBuffer(destination->CmdBuffer, source->CmdBuffer);
				CopyBuffer(destination->IdxBuffer, source->IdxBuffer);
				CopyBuffer(destination->VtxBuffer, source->VtxBuffer);
				CopyBuffer(destination->_CallbacksDataBuf, source->_CallbacksDataBuf);
				if (destination->_CallbacksDataBuf.empty())
					return;

				// Inline callback data must point into this frame's own storage.
				for (auto& command : destination->CmdBuffer)
				{
					if (command.UserCallback && command.UserCallbackDataOffset >= 0 && command.UserCallbackDataSize > 0)
						command.UserCallbackData = destination->_CallbacksDataBuf.Data + command.UserCallbackDataOffset;
				}
			}
			inline void CreateDrawData(uint32_t index)
			{
				auto& buffer = buffers[index];
				auto& data = buffer.DrawData;
				data.Clear();
				const auto* src = ImGui::GetDrawData();
				if (!src || src->CmdListsCount == 0 || src->TotalVtxCount == 0) { return; }

				data.Valid = src->Valid;
				data.CmdListsCount = src->CmdListsCount;
				data.TotalIdxCount = src->TotalIdxCount;
				data.TotalVtxCount = src->TotalVtxCount;
				data.DisplayPos = src->DisplayPos;
				data.DisplaySize = src->DisplaySize;
				data.FramebufferScale = src->FramebufferScale;
				data.OwnerViewport = src->OwnerViewport;

				// ImGui rebuilds the texture list each frame. Share it only while the backend has work.
				if (src->Textures)
				{
					for (const auto* texture : *src->Textures)
					{
						if (texture->Status == ImTextureStatus_OK)
							continue;

						data.Textures = src->Textures;
						break;
					}
				}

				// Each frame buffer owns its lists. Only expose those used by the current frame.
				data.CmdLists.resize(src->CmdListsCount);
				for (int i = 0; i < src->CmdListsCount; ++i)
				{
					if (i == buffer.DrawLists.Size)
						buffer.DrawLists.push_back(IM_NEW(ImDrawList)(nullptr));

					data.CmdLists[i] = buffer.DrawLists[i];
					CopyDrawList(data.CmdLists[i], src->CmdLists[i]);
				}
				buffer.WindowSize = Pitaya::Window::GetWindowSize();
			}

		private:
			std::atomic<bool> textureUploadPending = false;
			std::array<Buffer, 2> buffers;	// double buffer, [writeIndex] = write by main thread, [1-writeIndex] = read by render thread
			uint32_t writeIndex = 0;		// write by main thread
			void* nativeWindow = nullptr;
		};
		class Panels
		{
			friend class Pitaya::Editor::GUI;
			friend class Pitaya::Editor::Editor;
		private:
			Panels() = default;
			~Panels() = default;

		public:
			Panels(const Panels&) = delete;
			Panels& operator=(const Panels&) = delete;
			Panels(Panels&&) = delete;
			Panels& operator=(Panels&&) = delete;

		public:
			inline constexpr auto Each() noexcept
			{
				return std::to_array<Panel*>({ &hierarchyPanel, &inspectorPanel, &profilerPanel, &preferencesPanel,
									&projectPanel, &sceneViewportPanel, &gameViewportPanel, &consolePanel, &utilsPanel });
			}

		private:
			HierarchyPanel hierarchyPanel;
			InspectorPanel inspectorPanel;
			ConsolePanel consolePanel;
			ProfilerPanel profilerPanel;
			PreferencesPanel preferencesPanel;
			ProjectPanel projectPanel;
			SceneViewportPanel sceneViewportPanel;
			GameViewportPanel gameViewportPanel;
			UtilsPanel utilsPanel;
		};

	public:
		struct Context
		{
			struct ToolState
			{
				TransformTool ActiveTool = TransformTool::Translate;
				bool IsLocal = true;
			} ToolState;
			struct GizmoState
			{
				bool ShowCameraGizmo = true;  // Camera icons
				bool ShowLightGizmo = true;   // Light icons
				bool ShowGrid = true;         // Ground grid
				bool ShowColliders = false;   // Collider wireframes
			} GizmoState;
			struct Selection
			{
				enum class Type : uint8_t
				{
					Entity = 0,
					File
				};

				entt::entity SelectedEntity = entt::null;       // Currently selected entity
				Pitaya::Core::GUID SelectedMaterial;
				Type Type = Type::Entity;
			} Selection;
		};

	private:
		GUI() = default;
		~GUI() = default;

	public:
		GUI(const GUI&) = delete;
		GUI& operator=(const GUI&) = delete;
		GUI(GUI&&) = delete;
		GUI& operator=(GUI&&) = delete;

	private:
		bool Initialize_Main(void* nativeWindow);
		bool Initialize_Render(Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle gameRtHandle, Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle editorRtHandle);
		void Release_Main();
		void Release_Render();

	private:
		void SetStyle();

	private:
		void NewFrame();

	private:
		void BeginFrame();
		void SetupDockSpace();
		void DrawMenuBar();
		void RequestSceneFile(bool save);
		void ApplySceneRequest();
		void DrawToolbar();
		void DrawStatusBar();
		void DrawPanels();
		void EndFrame();

	public:
		inline Pitaya::Editor::GUI::Context& GetContext() noexcept
		{
			return context;
		}
	
	private:
		Pitaya::Editor::GUI::Drawer drawer;
		Pitaya::Editor::GUI::Panels panels;
		Pitaya::Editor::GUI::Context context;

		std::filesystem::path scenePath;
		std::filesystem::path pendingScene;
		ImGuiContext* imGuiContext = nullptr;
		bool saveRequested = false;
	};
}
