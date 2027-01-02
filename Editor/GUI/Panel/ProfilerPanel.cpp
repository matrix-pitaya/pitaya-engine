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

    if (ImGui::CollapsingHeader("Memory", ImGuiTreeNodeFlags_DefaultOpen))
        DrawMemory();

    ImGui::Separator();

    if (ImGui::CollapsingHeader("GPU Time", ImGuiTreeNodeFlags_DefaultOpen))
    {
        // TODO Measure GPU frame time.
    }

    ImGui::Separator();

    // Renderer statistics
    if (ImGui::CollapsingHeader("Renderer", ImGuiTreeNodeFlags_DefaultOpen))
    {
        const auto& io = ImGui::GetIO();
        ImGui::SeparatorText("ImGui");
        ImGui::TextWrapped("%d visible windows / %d active", io.MetricsRenderWindows, io.MetricsActiveWindows);
        ImGui::TextWrapped("%d vertices / %d triangles", io.MetricsRenderVertices, io.MetricsRenderIndices / 3);
        ImGui::SetItemTooltip("ImGui geometry from the previous frame. Scene geometry is excluded.");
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
void Pitaya::Editor::ProfilerPanel::DrawMemory()
{
    const auto& memory = Pitaya::Editor::Editor::Instance().GetProfiler().GetMemoryState();
    const bool compact = ImGui::GetContentRegionAvail().x < ImGui::GetFontSize() * 16.0f;
    if (ImGui::BeginTable("##Memory", compact ? 1 : 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp))
    {
        ImGui::TableSetupColumn("Metric", ImGuiTableColumnFlags_WidthStretch, 1.6f);
        if (!compact)
        {
            ImGui::TableSetupColumn("Current", ImGuiTableColumnFlags_WidthStretch, 1.0f);
            ImGui::TableSetupColumn("Peak", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        }

        const auto drawHeader = [compact](const char* title)
        {
            ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(title);
            if (!compact)
            {
                ImGui::TableNextColumn();
                ImGui::TextUnformatted("Current");
                ImGui::TableNextColumn();
                ImGui::TextUnformatted("Peak");
            }
        };
        const auto drawUsage = [compact](const char* label, const MemoryState::Usage& usage, const char* hint)
        {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(label);
            ImGui::SetItemTooltip("%s", hint);
            if (!compact)
                ImGui::TableNextColumn();

            if (!usage.Peak)
            {
                ImGui::TextDisabled("N/A");
                return;
            }

            const double current = usage.Current / MemoryState::BytesPerMiB;
            const double peak = usage.Peak / MemoryState::BytesPerMiB;
            if (compact)
            {
                ImGui::TextWrapped("%.2f current / %.2f peak", current, peak);
            }
            else
            {
                ImGui::Text("%.2f", current);
                ImGui::TableNextColumn();
                ImGui::Text("%.2f", peak);
            }
        };

        drawHeader("Process (MiB)");
        drawUsage("Working set", memory.WorkingSet, "Physical memory resident in the process, including shared pages.");
        drawUsage("Private commit", memory.ProcessCommit, "Private memory committed for the entire process, including its heaps.");
        drawHeader("mimalloc (MiB)");
        drawUsage("Committed", memory.MimallocCommit, "Memory committed by mimalloc, including cached pages.");
        drawUsage("Reserved", memory.MimallocReserved, "Virtual address space reserved by mimalloc, including committed pages.");
        drawHeader("ImGui (MiB)");
        drawUsage("Live capacity", memory.ImGuiCapacity, "Usable capacity of live ImGui blocks, including allocator rounding.\nAlready included in mimalloc memory.");
        ImGui::EndTable();
    }
    ImGui::TextWrapped("ImGui blocks  %zu", memory.ImGuiLiveBlocks);
    ImGui::TextWrapped("Last frame  %zu allocs / %zu frees", memory.ImGuiFrameAllocations, memory.ImGuiFrameFrees);
    ImGui::SetItemTooltip("ImGui allocator calls between frame starts, including draw list copies.");

    if (memory.MimallocCommit.Peak)
    {
        const float peak = static_cast<float>(memory.MimallocCommit.Peak / MemoryState::BytesPerMiB);
        ImGui::TextWrapped("mimalloc committed (MiB)");
        ImGui::SetItemTooltip("Last %zu samples. Sampling pauses while Memory is collapsed.", memory.CommitHistoryMiB.size());
        ImGui::PlotLines("##MimallocCommit", memory.CommitHistoryMiB.data(), memory.HistoryCount, memory.HistoryOffset,
            memory.HistoryCount < 2 ? "Sampling..." : nullptr, 0.0f, peak * 1.05f,
            ImVec2(ImMax(2.0f, ImGui::GetContentRegionAvail().x), ImGui::GetFontSize() * 3.0f));
    }

    ImGui::SeparatorText("Mono managed heap");
    ImGui::TextWrapped("%.2f MiB used / %.2f MiB total", memory.Managed.UsedBytes / MemoryState::BytesPerMiB,
        memory.Managed.HeapBytes / MemoryState::BytesPerMiB);
    ImGui::Text("Full GC total  %llu", static_cast<unsigned long long>(memory.Managed.Collections));
}
