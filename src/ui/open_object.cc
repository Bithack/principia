#include "imgui.hh"
#include "game.hh"
#include "main.hh"
#include "pkgman.hh"

namespace UiOpenObject {
    struct Entry {
        uint32_t id;
        std::string name;
        std::string modified;
    };

    static bool do_open = false;
    static bool multiemitter_mode = false;

    static std::vector<Entry> entries;

    static uint32_t pending_delete_id = 0;
    static bool pending_reload = false;

    static void refresh() {
        entries.clear();

        lvlfile *level = pkgman::get_levels(LEVEL_PARTIAL);

        while (level) {
            entries.push_back({
                level->id,
                level->name,
                level->modified_date,
            });

            lvlfile *next = level->next;
            delete level;
            level = next;
        }
    }

    static void confirm_import(uint32_t level_id) {
        if (multiemitter_mode)
            P.add_action(ACTION_MULTIEMITTER_SET, level_id);
        else
            P.add_action(ACTION_SELECT_IMPORT_OBJECT, level_id);

        ImGui::CloseCurrentPopup();
    }

    void open(bool _multiemitter_mode) {
        multiemitter_mode = _multiemitter_mode;
        do_open = true;

        refresh();
        pending_reload = false;
        pending_delete_id = -1;
    }

    void layout() {
        handle_do_open(&do_open, "Import object###open_object");

        ImGui_CenterNextWindow();

        ImGuiViewport *viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowSize(
            ImVec2(
                std::min(viewport->WorkSize.x * 0.98f, UI(600.)),
                std::min(viewport->WorkSize.y * 0.98f, UI(600.))),
            ImGuiCond_Always);
        if (ImGui::BeginPopupModal(multiemitter_mode ? "Select object###open_object" : "Import object###open_object", REF_TRUE, MODAL_FLAGS)) {
            ImGui_CloseOnEsc();

            if (pending_reload) {
                refresh();
                pending_reload = false;
            }

            ImGui::BeginChild("object_list_child", UI(0.f, 0.f), ImGuiChildFlags_NavFlattened, FRAME_FLAGS);

            if (ImGui::BeginTable("object_list", 4, ImGuiTableFlags_Borders)) {
                ImGui::TableSetupColumn("ID", ImGuiTableColumnFlags_WidthFixed);
                ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableSetupColumn("Last modified", ImGuiTableColumnFlags_WidthFixed);
                ImGui::TableSetupColumn("Actions", ImGuiTableColumnFlags_WidthFixed);

                ImGui::TableHeadersRow();

                bool any_found = false;

                for (const Entry &entry : entries) {
                    any_found = true;

                    ImGui::PushID(entry.id);

                    ImGui::TableNextRow();

                    // ID
                    ImGui::TableNextColumn();
                    ImGui::AlignTextToFramePadding();
                    ImGui::Text("%u", entry.id);

                    // Name
                    ImGui::TableNextColumn();
                    ImGui::TextUnformatted(entry.name.c_str());

                    // Modified
                    ImGui::TableNextColumn();
                    ImGui::TextUnformatted(entry.modified.c_str());

                    ImGui::TableNextColumn();

                    if (ImGui::Button(pending_delete_id == entry.id ? "Confirm?##delete-sandbox-level" : "Delete##delete-sandbox-level", UI(70., 0.))) {
                        if (pending_delete_id != entry.id) {
                            pending_delete_id = entry.id;
                        } else {
                            pending_delete_id = -1;

                            if (G->delete_partial(entry.id)) {
                                pending_reload = true;
                            }
                        }
                    }

                    ImGui::SameLine();

                    if (ImGui::Button(multiemitter_mode ? "Select object" : "Import object"))
                        confirm_import(entry.id);

                    ImGui::PopID();
                }

                ImGui::EndTable();

                if (!any_found)
                    ImGui::TextDisabled("No objects found.");
            }

            ImGui::EndChild();

            ImGui::EndPopup();
        }
    }
}
