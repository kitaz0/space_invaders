#pragma once
#include <imgui/imgui.h>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <span>
namespace Desktop {
struct MemoryViewStats {
    unsigned submittedRows = 0;
    bool lastRowSubmitted = false;
};
inline MemoryViewStats drawMemoryViewer(bool& open, uint32_t& address,
                                        std::span<const uint8_t> memory, bool requestJump = false) {
    MemoryViewStats stats;
    ImGui::SetNextWindowSize(ImVec2(640, 320), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Memory Viewer", &open)) {
        ImGui::SetNextItemWidth(100);
        bool jump = ImGui::InputScalar(
            "Address", ImGuiDataType_U32, &address, nullptr, nullptr, "%04X",
            ImGuiInputTextFlags_CharsHexadecimal | ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::SameLine();
        jump |= ImGui::Button("Go");
        jump |= requestJump;
        address = std::min(address, 0xffffu);
        const auto flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                           ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingFixedFit;
        if (ImGui::BeginTable("MemoryTable", 17, flags, ImVec2(0, 0))) {
            ImGui::TableSetupScrollFreeze(1, 1);
            ImGui::TableSetupColumn("Address");
            for (int col = 0; col < 16; ++col) {
                char label[3];
                std::snprintf(label, sizeof(label), "%X", col);
                ImGui::TableSetupColumn(label);
            }
            ImGui::TableHeadersRow();
            ImGuiListClipper clipper;
            clipper.Begin(static_cast<int>((memory.size() + 15) / 16));
            const int jumpRow = static_cast<int>(address / 16);
            if (jump)
                clipper.IncludeItemByIndex(jumpRow);
            while (clipper.Step()) {
                for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
                    ++stats.submittedRows;
                    stats.lastRowSubmitted |= row == 4095;
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("%04X", row * 16);
                    for (int col = 0; col < 16; ++col) {
                        ImGui::TableSetColumnIndex(col + 1);
                        const size_t cellAddress = size_t(row) * 16 + col;
                        if (cellAddress < memory.size())
                            ImGui::Text("%02X", unsigned(memory[cellAddress]));
                    }
                    if (jump && row == jumpRow)
                        ImGui::SetScrollHereY(0.5f);
                }
            }
            ImGui::EndTable();
        }
    }
    ImGui::End();

    return stats;
}
} // namespace Desktop
