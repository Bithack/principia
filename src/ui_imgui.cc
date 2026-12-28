#include "game.hh"
#include "main.hh"
#include "ui.hh"
#include <SDL3/SDL.h>
#include <tms/cpp.hh>

#if !defined(NO_UI)

#include "imgui_internal.h"
#include "imgui.hh"
#include "ui_imgui.hh"

static ImguiDriver imgui_driver;

void ui::init() {
    imgui_driver = ImguiDriver();
    imgui_driver.init();
}

#ifdef SDL_PLATFORM_ANDROID

#include <jni.h>

static void jni_open_dialog(int num) {
    JNIEnv *env = (JNIEnv *) SDL_GetAndroidJNIEnv();
    jobject activity = (jobject) SDL_GetAndroidActivity();
    jclass cls = env->GetObjectClass(activity);
    jmethodID mid = env->GetStaticMethodID(cls, "open_dialog", "(I)V");
    if (mid)
        env->CallStaticVoidMethod(cls, mid, (jint)num);
}

#define _NOANDR(enum, num, name) \
    case enum: jni_open_dialog(num); break;
#else
#define _NOANDR(enum, num, name) \
    case enum: name; break;
#endif

#define _DIALOG(enum, name) \
    case enum: name; break;

void ui::open_dialog(Dialog num, void *data/*=0*/) {
    switch (num) {
        _DIALOG(DIALOG_ANIMAL, UiAnimal::open())
        _DIALOG(DIALOG_BEAM_COLOR, UiObjColorPicker::open())
        _DIALOG(DIALOG_CAMTARGETER, UiCamTargeter::open())
        _DIALOG(DIALOG_COMMUNITY, UiCommunity::open())
        _DIALOG(DIALOG_CONFIRM_QUIT, UiConfirmQuit::open())
        _DIALOG(DIALOG_CURSORFIELD, UiCursorField::open())
        _DIALOG(DIALOG_DECORATION, UiDecoration::open())
        _DIALOG(DIALOG_DIGITALDISPLAY, UiDigitalDisplay::open())
        _DIALOG(DIALOG_EMITTER, UiEmitter::open())
        _DIALOG(DIALOG_EVENTLISTENER, UiEventListener::open())
        _DIALOG(DIALOG_EXPORT, UiExport::open())
        _DIALOG(DIALOG_FACTORY, UiFactory::open())
        _DIALOG(DIALOG_FXEMITTER, UiFXEmitter::open())
        _DIALOG(DIALOG_ITEM, UiItem::open())
        _DIALOG(DIALOG_JUMPER, UiJumper::open())
        _DIALOG(DIALOG_KEY_LISTENER, UiKeyListener::open())
        _DIALOG(DIALOG_LEVEL_INFO, UiMessage::open((char *)data, MessageType::LevelInfo))
        _DIALOG(DIALOG_LEVEL_PROPERTIES, UiLevelProperties::open())
        _DIALOG(DIALOG_MULTIEMITTER, UiOpenObject::open(true))
        _DIALOG(DIALOG_MULTI_CONFIG, UiMultiConfig::open())
        _DIALOG(DIALOG_NEW_LEVEL, UiNewLevel::open())
        _DIALOG(DIALOG_OPEN, UiLevelManager::open())
        _DIALOG(DIALOG_OPEN_OBJECT, UiOpenObject::open(false))
        _DIALOG(DIALOG_OPEN_STATE, UiOpenState::open(data && VOID_TO_UINT8(data) == 1))
        _DIALOG(DIALOG_PIXEL_COLOR, UiObjColorPicker::open())
        _DIALOG(DIALOG_PLAY_MENU, UiPlayMenu::open())
        _DIALOG(DIALOG_POLYGON, UiPolygon::open())
        _DIALOG(DIALOG_POLYGON_COLOR, UiObjColorPicker::open())
        _DIALOG(DIALOG_PROMPT, if (G) { G->reset_touch(false); } UiPrompt::open())
        _DIALOG(DIALOG_PROMPT_SETTINGS, UiPromptSettings::open())
        _DIALOG(DIALOG_PUBLISH, UiPublish::open())
        _DIALOG(DIALOG_PUBLISHED, UiPublished::open())
        _DIALOG(DIALOG_QUICKADD, UiQuickadd::open())
        _DIALOG(DIALOG_RESOURCE, UiResource::open())
        _DIALOG(DIALOG_ROBOT, UiRobot::open())
        _DIALOG(DIALOG_RUBBER, UiRubber::open())
        _DIALOG(DIALOG_SANDBOX_MENU, UiSandboxMenu::open())
        _DIALOG(DIALOG_SANDBOX_MODE, UiSandboxMode::open())
        _DIALOG(DIALOG_SANDBOX_TIPS, UiTips::open())
        _DIALOG(DIALOG_SAVE, UiSave::open(false))
        _DIALOG(DIALOG_SAVE_COPY, UiSave::open(true))
        _DIALOG(DIALOG_SEQUENCER, UiSequencer::open())
        _DIALOG(DIALOG_SETTINGS, UiSettings::open())
        _DIALOG(DIALOG_SET_COMMAND, UiCommandPad::open())
        _DIALOG(DIALOG_SET_FACTION, UiSetFaction::open())
        _DIALOG(DIALOG_SET_FREQUENCY, UiFrequency::open(false))
        _DIALOG(DIALOG_SET_FREQ_RANGE, UiFrequency::open(true))
        _DIALOG(DIALOG_SET_PKG_LEVEL, UiPkgLvlSelector::open())
        _DIALOG(DIALOG_SFXEMITTER, UiSfxEmitterLegacy::open())
        _DIALOG(DIALOG_SFXEMITTER_2, UiSfxEmitter::open())
        _DIALOG(DIALOG_SHAPEEXTRUDER, UiShapeExtruder::open())
        _DIALOG(DIALOG_SOUNDMAN, UiSoundManager::open())
        _DIALOG(DIALOG_STICKY, UiSticky::open())
        _DIALOG(DIALOG_SYNTHESIZER, UiSynthesizer::open())
        _DIALOG(DIALOG_TIMER, UiTimer::open())
        _DIALOG(DIALOG_TREASURE_CHEST, UiTreasureChest::open())
        _DIALOG(DIALOG_VARIABLE, UiVariable::open())
        _DIALOG(DIALOG_VENDOR, UiVendor::open())

        // Special dialogs with Android-specific implementation
        _NOANDR(DIALOG_LOGIN, AND_DIALOG_LOGIN, UiLogin::open())
        _NOANDR(DIALOG_LUASCRIPT, AND_DIALOG_LUASCRIPT, UiLuaEditor::open())

#ifdef SDL_PLATFORM_ANDROID
        case CLOSE_REGISTER_DIALOG:
            jni_open_dialog(AND_CLOSE_REGISTER_DIALOG);
            break;
        case DISABLE_REGISTER_LOADER:
            jni_open_dialog(AND_DISABLE_REGISTER_LOADER);
            break;
#endif

        case CLOSE_ALL_DIALOGS:
            ImGui::ClosePopupsOverWindow(nullptr, true);
            break;

        default:
#ifdef SDL_PLATFORM_ANDROID
            jni_open_dialog(num);
#else
            tms_warnf("Unhandled dialog ID: %d", num);
#endif
            break;
    }
}

void ui::set_next_action(int action_id) {
    ui::next_action = action_id;
}

void ui::emit_signal(DialogSignal num, void *data/*=0*/) {
    switch (num) {
        case SIGNAL_LOGIN_SUCCESS:
#ifndef SDL_PLATFORM_ANDROID
            UiLogin::complete_login(num);
#endif
            P.add_action(ui::next_action, 0);
            break;

        case SIGNAL_REGISTER_SUCCESS:
            ui::open_dialog(CLOSE_REGISTER_DIALOG);
            break;

        case SIGNAL_REGISTER_FAILED:
            ui::open_dialog(DISABLE_REGISTER_LOADER);
            break;

        case SIGNAL_LOGIN_FAILED:
#ifndef SDL_PLATFORM_ANDROID
            ui::next_action = ACTION_IGNORE;
            UiLogin::complete_login(num);
#endif
            break;

        case SIGNAL_REFRESH_BORDERS:
            UiLevelProperties::reload_border_sizes();
            break;
    }

    ui::next_action = ACTION_IGNORE;
}

void ui::quit() {
    /* TODO: add proper quit stuff here */
    _tms.state = TMS_STATE_QUITTING;

    imgui_driver.quit();
}

void ui::open_error_dialog(const char *error_msg) {
#ifdef SDL_PLATFORM_ANDROID
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", error_msg, NULL);
#else
    UiMessage::open(error_msg, MessageType::Error);
#endif
}

void ui::confirm(const char *text,
        const char *button1, principia_action action1,
        const char *button2, principia_action action2,
        const char *button3/*=0*/, principia_action action3/*=ACTION_IGNORE*/,
        struct confirm_data _confirm_data/*=none*/
        ) {

    UiConfirm::open(text, button1, action1, button2, action2, button3, action3, _confirm_data);
}

void ui::alert(const char *text, uint8_t alert_type/*=ALERT_INFORMATION*/) {
#ifdef SDL_PLATFORM_ANDROID
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "Principia", text, NULL);
#else
    UiMessage::open(text, MessageType::Message);
#endif
}

void ui::render() {
    imgui_driver.pre_render();

    UiAnimal::layout();
    UiCamTargeter::layout();
    UiCommandPad::layout();
    UiCommunity::layout();
    UiConfirm::layout();
    UiConfirmQuit::layout();
    UiCursorField::layout();
    UiDecoration::layout();
    UiDigitalDisplay::layout();
    UiEmitter::layout();
    UiEventListener::layout();
    UiExport::layout();
    UiFXEmitter::layout();
    UiFactory::layout();
    UiFrequency::layout();
    UiItem::layout();
    UiJumper::layout();
    UiKeyListener::layout();
    UiLevelManager::layout();
    UiLevelProperties::layout();
    UiLogin::layout();
    UiLuaEditor::layout();
    UiMessage::layout();
    UiMultiConfig::layout();
    UiNewLevel::layout();
    UiObjColorPicker::layout();
    UiOpenObject::layout();
    UiOpenState::layout();
    UiPkgLvlSelector::layout();
    UiPlayMenu::layout();
    UiPolygon::layout();
    UiPrompt::layout();
    UiPromptSettings::layout();
    UiPublish::layout();
    UiPublished::layout();
    UiQuickadd::layout();
    UiResource::layout();
    UiRobot::layout();
    UiRubber::layout();
    UiSandboxMenu::layout();
    UiSandboxMode::layout();
    UiSave::layout();
    UiSequencer::layout();
    UiSetFaction::layout();
    UiSettings::layout();
    UiSfxEmitter::layout();
    UiSfxEmitterLegacy::layout();
    UiShapeExtruder::layout();
    UiSoundManager::layout();
    UiSticky::layout();
    UiSynthesizer::layout();
    UiTimer::layout();
    UiTips::layout();
    UiTreasureChest::layout();
    UiVariable::layout();
    UiVendor::layout();

    imgui_driver.post_render();
}

bool ui::is_blocking() {
#ifdef SDL_PLATFORM_ANDROID
    return false;
#else
    ImGuiIO& io = ImGui::GetIO();
    return io.WantCaptureKeyboard || io.WantCaptureMouse;
#endif
}

#endif
