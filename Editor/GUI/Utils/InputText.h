#pragma once

#include<Editor/GUI/ImGui/imgui.h>
#include<eastl/string.h>

namespace Pitaya::Editor
{
    inline bool InputText(const char* label, eastl::string& text, const char* hint = nullptr, ImGuiInputTextFlags flags = ImGuiInputTextFlags_None)
    {
        return ImGui::InputTextWithHint(label, hint, text.data(), text.capacity() + 1, flags | ImGuiInputTextFlags_CallbackResize,
            [](ImGuiInputTextCallbackData* data)
            {
                if (data->EventFlag == ImGuiInputTextFlags_CallbackResize)
                {
                    auto* value = static_cast<eastl::string*>(data->UserData);
                    value->resize(static_cast<eastl::string::size_type>(data->BufTextLen));
                    data->Buf = value->data();
                }
                return 0;
            }, &text);
    }
}
