#include "entity.hh"
#include "game.hh"
#include "imgui.hh"

namespace UiObjColorPicker {
    static bool do_open = false;
    static float ref_color[4];
    std::string wintitle{"Color"};

    void open() {
        do_open = true;

        entity *e = G->selection.e;
        if (!e)
            return;

        tvec4 color = e->get_color();
        ref_color[0] = color.r;
        ref_color[1] = color.g;
        ref_color[2] = color.b;
        ref_color[3] = 1.f;
        tms_infof("opening color picker for %s", e->get_name());
        wintitle = string_format("%s###beam-color", e->get_name());
    }

    void layout() {
        handle_do_open(&do_open, "###beam-color");
        ImGui_CenterNextWindow();

        if (ImGui::BeginPopupModal(wintitle.c_str(), REF_TRUE, MODAL_FLAGS)) {
            if (ImGui_EscAction() || ImGui_EnterAction())
                ImGui::CloseCurrentPopup();

            entity *e = G->selection.e;

            tvec4 color = e->get_color();
            float color_arr[4] = {color.r, color.g, color.b, 1.f};
            ImGuiColorEditFlags flags = ImGuiColorEditFlags_NoAlpha
                | ImGuiColorEditFlags_NoDragDrop
                | ImGuiColorEditFlags_PickerHueBar;

            // Make the dialog slightly smaller on mobile devices
            if (_tms.touch_controls)
                flags |= ImGuiColorEditFlags_DisplayHex;

            if (ImGui::ColorPicker4("Color", (float*) &color_arr, flags, (const float*) &ref_color)) {
                e->set_color4(color_arr[0], color_arr[1], color_arr[2], color_arr[3]);
            }

            //*SPECIAL CASE*: Pixel frequency
            //This used to be controlled by the alpha value
            //but a separate slider is more user-friendly
            if (e->g_id == O_PIXEL) {
                ImGui::Separator();
                ImGui::SliderInt("Frequency", (int*)&e->properties[4].v.i8, 0, 255,
                    (e->properties[4].v.i8 == 0) ? "<none>" : "%d",
                    ImGuiSliderFlags_AlwaysClamp);
            }

            if (_tms.touch_controls && ImGui::Button("OK", UI(70.f, 0.f)))
                ImGui::CloseCurrentPopup();

            ImGui::EndPopup();
        }
    }
}
