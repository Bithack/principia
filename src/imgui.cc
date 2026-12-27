#include "imgui.hh"
#include "misc.hh"
#include "settings.hh"
#include <algorithm>
#include <vector>
#include <SDL3/SDL.h>

#if defined(PRINCIPIA_BACKEND_IMGUI)

// imgui_impl_tms.cc
IMGUI_IMPL_API bool ImGui_ImplSDL3_Init();
IMGUI_IMPL_API void ImGui_ImplSDL3_Shutdown();
IMGUI_IMPL_API void ImGui_ImplSDL3_NewFrame();

#include "imgui_impl_opengl3.h"
#include "imgui_internal.h"

bool lax_search(const std::string& where, const std::string& what) {
    return std::search(
        where.begin(), where.end(),
        what.begin(), what.end(),
        [](char lhs, char rhs) { return std::tolower(lhs) == std::tolower(rhs); }
    ) != where.end();
}

void ImGui_CenterNextWindow() {
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
}

bool ImGui_TappingOutside() {
    if (!_tms.touch_controls)
        return false;

    if (ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId))
        return false;

    ImVec2 min = ImGui::GetWindowPos();
    ImVec2 max = ImVec2(
        min.x + ImGui::GetWindowSize().x,
        min.y + ImGui::GetWindowSize().y
    );

    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        ImVec2 mouse = ImGui::GetMousePos();

        if (mouse.x < min.x || mouse.x > max.x ||
            mouse.y < min.y || mouse.y > max.y) {
            return true;
        }
    }

    return false;
}

void handle_do_open(bool *do_open, const char* name) {
    if (*do_open) {
        *do_open = false;
        ImGui::OpenPopup(name);
    }
}

// ANDROID NATIVE TEXT EDIT //

// This code handles opening a native Android text input dialog for multiline text input
// for more user friendly UX

#ifdef SDL_PLATFORM_ANDROID
#define IMGUI_NATIVE_EDIT true
extern void ui_android_open_text_edit(const char *text);
#else
#define IMGUI_NATIVE_EDIT false
void ui_android_open_text_edit(const char *text) {}
#endif

#include <cstring>
#include <mutex>

struct MaxLengthData {
    size_t max_length;
};

static int MaxLengthCallback(ImGuiInputTextCallbackData *data) {
    auto *max = static_cast<MaxLengthData *>(data->UserData);

    if (data->BufTextLen > (int)max->max_length)
        data->DeleteChars((int)max->max_length, data->BufTextLen - (int)max->max_length);

    return 0;
}

static bool nte_open = false;
static std::string *nte_str = nullptr;

static std::mutex nte_result_mutex;
static std::string nte_result;
static bool nte_result_ready = false;
static bool nte_result_cancelled = false;

/// Write a pending result back into the buffer, returns true if the buffer changed
static bool nte_commit(std::string *str, size_t max_length) {
    std::string result;
    bool cancelled;

    {
        std::lock_guard<std::mutex> lock(nte_result_mutex);

        if (!nte_result_ready)
            return false;

        result = std::move(nte_result);
        cancelled = nte_result_cancelled;
        nte_result_ready = false;
    }

    nte_open = false;

    if (cancelled || str != nte_str) {
        nte_str = nullptr;
        return false;
    }

    if (result.size() > max_length)
        result.resize(max_length);

    *str = std::move(result);
    nte_str = nullptr;

    return true;
}

bool ImGui_NativeTextEdit_Active() {
    return nte_open;
}

void ImGui_NativeTextEdit_Result(const char *text) {
    std::lock_guard<std::mutex> lock(nte_result_mutex);

    nte_result_cancelled = (text == nullptr);

    if (text)
        nte_result = text;

    nte_result_ready = true;
}

bool ImGui_InputTextMultiline(const char *label, std::string *buf,
        const ImVec2 &size, ImGuiInputTextFlags flags,
        size_t max_length,
        ImGuiInputTextCallback callback, void *user_data) {

    bool changed = false;

    if (IMGUI_NATIVE_EDIT)
        changed = nte_commit(buf, max_length);

    MaxLengthData max_data { max_length };
    if (max_length != std::string::npos) {
        flags |= ImGuiInputTextFlags_CallbackEdit;
        callback = MaxLengthCallback;
        user_data = &max_data;
    }

    changed |= ImGui::InputTextMultiline(label, buf, size, flags, callback, user_data);

    if (IMGUI_NATIVE_EDIT && !(flags & ImGuiInputTextFlags_ReadOnly) && !nte_open && ImGui::IsItemActivated()) {
        // Hand the editing over to the native Android text edit dialog

        {
            std::lock_guard<std::mutex> lock(nte_result_mutex);
            nte_result_ready = false;
            nte_result.clear();
        }

        nte_str = buf;
        nte_open = true;

        ImGui::ClearActiveID();
        ui_android_open_text_edit(buf->c_str());
    }

    return changed;
}

// FILE LOADING //
std::vector<uint8_t> *load_ass(const char *path) {
    tms_infof("(imgui-backend) loading asset from %s...", path);

    FILE_IN_ASSET(true);
    FILE *file = (FILE*) _fopen(path, "rb");
    tms_assertf(file, "file not found");

    _fseek(file, 0, SDL_IO_SEEK_END);
    size_t size = _ftell(file);
    tms_debugf("buf size %d", (int) size);
    void *buffer = malloc(size + 1);

    _fseek(file, 0, SDL_IO_SEEK_SET);
    _fread(buffer, 1, size, file);
    _fclose(file);

    uint8_t *typed_buffer = (uint8_t*) buffer;
    std::vector<uint8_t> *vec = new std::vector<uint8_t>(typed_buffer, typed_buffer + size);
    free(buffer);

    return vec;
}

/// PFONT ///

static struct PFont im_load_ttf(const char *path, float size_pixels) {
    std::vector<uint8_t>* buf = load_ass(path);

    ImFontConfig font_cfg;
    font_cfg.FontDataOwnedByAtlas = false;
    if (size_pixels <= 16.) {
        font_cfg.OversampleH = 3;
    }

    ImFont *font = ImGui::GetIO().Fonts->AddFontFromMemoryTTF(buf->data(), buf->size(), size_pixels, &font_cfg);

    struct PFont pfont;
    pfont.fontbuffer = buf;
    pfont.font = font;

    return pfont;
}

struct PFont ui_font;
struct PFont ui_font_mono;

float imgui_ui_scale = 1.f;

static void load_fonts() {
    //TODO free existing fonts

    float content_scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
    float size_pixels = roundf(14.f * settings["uiscale"]->v.f * content_scale);

    tms_infof("font size %fpx", size_pixels);

    ui_font = im_load_ttf("data/fonts/Roboto-Bold.ttf", size_pixels);
    ui_font_mono = im_load_ttf("data/fonts/SourceCodePro-Medium.ttf", size_pixels + 2);
}

static void update_imgui_ui_scale() {
    float scale_factor = settings["uiscale"]->v.f;
    float content_scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
    ImGui::GetStyle().ScaleAllSizes(scale_factor * content_scale);
    imgui_ui_scale = scale_factor * content_scale;
}

static void principia_style() {
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;

    colors[ImGuiCol_ModalWindowDimBg]       = ImVec4(0.05f, 0.05f, 0.05f, 0.25f);

    // old dark Imgui style colours
    colors[ImGuiCol_TextDisabled]           = ImVec4(0.50f, 0.50f, 0.50f, 1.00f);
    colors[ImGuiCol_WindowBg]               = ImVec4(0.06f, 0.06f, 0.06f, 0.94f);
    colors[ImGuiCol_ChildBg]                = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_PopupBg]                = ImVec4(0.08f, 0.08f, 0.08f, 0.94f);

    colors[ImGuiCol_FrameBg]                = ImVec4(0.16f, 0.29f, 0.48f, 0.54f);
    colors[ImGuiCol_FrameBgHovered]         = ImVec4(0.26f, 0.59f, 0.98f, 0.40f);
    colors[ImGuiCol_FrameBgActive]          = ImVec4(0.26f, 0.59f, 0.98f, 0.67f);

    colors[ImGuiCol_TableHeaderBg]          = ImVec4(0.19f, 0.19f, 0.20f, 1.00f);
    colors[ImGuiCol_TableBorderStrong]      = ImVec4(0.31f, 0.31f, 0.35f, 1.00f);   // Prefer using Alpha=1.0 here
    colors[ImGuiCol_TableBorderLight]       = ImVec4(0.23f, 0.23f, 0.25f, 1.00f);   // Prefer using Alpha=1.0 here

    colors[ImGuiCol_CheckboxSelectedBg]     = ImLerp(colors[ImGuiCol_FrameBg], colors[ImGuiCol_FrameBgHovered], 0.65f);

    //Rounding
    style.FramePadding = ImVec2(10, 6);
    style.ItemSpacing  = ImVec2(10, 8);
    style.CellPadding  = ImVec2(10, 4);
    style.WindowTitleAlign = ImVec2(0.5f, 0.5f);
    style.SeparatorTextBorderSize = style.SeparatorSize = 1.0f;
    style.FrameRounding  = style.GrabRounding  = 2.3f;
    style.WindowRounding = style.PopupRounding = style.ChildRounding = 3.0f;
}

//On debug builds, open imgui demo window by pressing Shift+F9
#ifdef DEBUG
static bool show_demo = false;
static void ui_demo_layout() {
    if (ImGui::IsKeyPressed(ImGuiKey::ImGuiKey_F9) && ImGui::GetIO().KeyShift) {
        show_demo ^= 1;
    }
    if (show_demo) {
        ImGui::ShowDemoWindow(&show_demo);
    }
}
#endif

void ImguiDriver::init() {

    //create context
#ifdef DEBUG
    IMGUI_CHECKVERSION();
#endif
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();

    //set flags
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
    //io.ConfigInputTrickleEventQueue = false;
    io.ConfigWindowsMoveFromTitleBarOnly = true;
    io.ConfigWindowsResizeFromEdges = true; //XXX: not active until custom cursors are implemented...
    io.ConfigDragClickToInputText = true;
    io.ConfigDragScroll = _tms.touch_controls;

    //Disable saving state/logging
    io.IniFilename = NULL;
    io.LogFilename = NULL;

    principia_style();
    update_imgui_ui_scale();
    load_fonts();

    if (!ImGui_ImplOpenGL3_Init()) {
        tms_fatalf("(imgui-backend) gl impl init failed");
    }

    ImGui_ImplSDL3_Init();
}

void ImguiDriver::pre_render() {
    tms_assertf(GImGui != NULL, "gimgui is null. is imgui ready?");

    ImGuiIO& io = ImGui::GetIO();

    //start frame
    ImGui_ImplSDL3_NewFrame();
    ImGui_ImplOpenGL3_NewFrame();
    ImGui::NewFrame();

    ImGui::PushFont(ui_font.font, 0.0f);

#ifdef DEBUG
    ui_demo_layout();
#endif
}

void ImguiDriver::post_render() {
    ImGui::PopFont();

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void ImguiDriver::quit() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
}

#endif
