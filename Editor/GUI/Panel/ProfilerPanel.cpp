#include<Editor/GUI/Panel/ProfilerPanel.h>
#include<Editor/Editor.h>

void Pitaya::Editor::ProfilerPanel::OnImGuiRender()
{
    // Frame timing and frame rate
    if (ImGui::CollapsingHeader("CPU Time", ImGuiTreeNodeFlags_DefaultOpen))
    {
        Pitaya::Editor::TimeState state = Pitaya::Editor::Editor::Instance().GetProfiler().GetTimeState();

        float rawMsPerFrame = state.UnscaledDeltaTime * 1000.0f;
        if (rawMsPerFrame <= 0.0f) { rawMsPerFrame = 0.1f; }

        static float smoothedMs = 0.0f;
        if (smoothedMs == 0.0f) { smoothedMs = rawMsPerFrame; }
        smoothedMs = smoothedMs + (rawMsPerFrame - smoothedMs) * 0.1f;
        float displayFps = 1000.0f / smoothedMs;

        ImGui::TextWrapped("FPS: %.1f", displayFps);
        ImGui::TextWrapped("Average Frame: %.3f ms", smoothedMs);
        ImGui::TextWrapped("Current Frame: %.3f ms", rawMsPerFrame);
        ImGui::TextWrapped("TimeScale %.2f", state.TimeScale);
        ImGui::TextWrapped("Seconds %.1f", state.Seconds);

        constexpr const int frameCount = 150;
        static float values[frameCount] = {};
        static int valueOffset = 0;
        values[valueOffset] = rawMsPerFrame;
        valueOffset = (valueOffset + 1) % frameCount;

        const ImVec2 graphSize(ImMax(1.0f, ImGui::GetContentRegionAvail().x), 80.0f);
        ImGui::InvisibleButton("##GraphRect", graphSize);
        if (ImGui::IsItemVisible())
        {
            ImDrawList* drawList = ImGui::GetWindowDrawList();
            ImVec2 p0 = ImGui::GetItemRectMin(); // Top-left graph corner
            ImVec2 p1 = ImGui::GetItemRectMax(); // Bottom-right graph corner

            // Draw the graph background.
            drawList->AddRectFilled(p0, p1, IM_COL32(40, 40, 40, 255));
            drawList->AddRect(p0, p1, IM_COL32(100, 100, 100, 255)); // Graph border

            float maxMs = 33.3f; // Fixed upper limit of the time axis in milliseconds
            const float barWidth = graphSize.x / frameCount;
            const float gap = barWidth >= 2.0f ? 1.0f : 0.0f;
            for (int i = 0; i < frameCount; ++i)
            {
                // Read the ring buffer from the oldest sample to the newest.
                int index = (valueOffset + i) % frameCount;
                float v = values[index];

                float barHeight = (v / maxMs) * graphSize.y;
                if (barHeight > graphSize.y) barHeight = graphSize.y; // Clip bars to the top of the graph.

                // Compute the corners of this bar.
                ImVec2 barP0 = ImVec2(p0.x + i * barWidth, p1.y - barHeight);
                ImVec2 barP1 = ImVec2(p0.x + (i + 1) * barWidth - gap, p1.y);

                // Color each bar by its frame time.
                // Green up to 20 ms, yellow up to 33.4 ms, red above 33.4 ms.
                ImU32 barColor = v <= 20.0f ? IM_COL32(50, 205, 50, 255) :
                    (v <= 33.4f ? IM_COL32(255, 215, 0, 255) : IM_COL32(220, 20, 60, 255));

                // Draw one bar per frame.
                if (barHeight > 1.0f) { drawList->AddRectFilled(barP0, barP1, barColor); }
            }

            // Draw the 20 ms reference line for 50 FPS.
            float line50y = p1.y - (20.0f / maxMs) * graphSize.y;
            drawList->AddLine(ImVec2(p0.x, line50y), ImVec2(p1.x, line50y), IM_COL32(255, 255, 255, 100));
        }
    }

    ImGui::Separator();

    if (ImGui::CollapsingHeader("GPU Time", ImGuiTreeNodeFlags_DefaultOpen))
    {
        // TODO Measure GPU frame time.
    }

    ImGui::Separator();

    // Renderer statistics
    if (ImGui::CollapsingHeader("Renderer", ImGuiTreeNodeFlags_DefaultOpen))
    {
        // TODO Track rendered triangle counts and other draw statistics.

        // TODO Move these settings to the monitoring section in Preferences.

    }

    ImGui::Separator();

    // System information
    if (ImGui::CollapsingHeader("System", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::TextWrapped("Hardware: Pitaya Engine Core");
        ImGui::TextWrapped("Pitaya Version: %s", PITAYA_VERSION);
        ImGui::TextWrapped("ImGui Version: %s", IMGUI_VERSION);
    }
}