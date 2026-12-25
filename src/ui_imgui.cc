#include "game.hh"
#include "main.hh"
#include "ui.hh"
#include <SDL3/SDL.h>
#include <tms/cpp.hh>

#ifdef SDL_PLATFORM_ANDROID
#include <jni.h>
#endif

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
#define _NOANDR(enum, name)
#else
#define _NOANDR(enum, name) \
    case enum: name; break;
#endif

#define _DIALOG(enum, name) \
    case enum: name; break;

void ui::open_dialog(int num, void *data/*=0*/) {
#ifdef SDL_PLATFORM_ANDROID
    JNIEnv *env = (JNIEnv *) SDL_GetAndroidJNIEnv();
    jobject activity = (jobject) SDL_GetAndroidActivity();
    jclass cls = env->GetObjectClass(activity);
#endif

    switch (num) {
        _DIALOG(DIALOG_SANDBOX_MENU, UiSandboxMenu::open())
        _NOANDR(DIALOG_LEVEL_PROPERTIES, UiLevelProperties::open())
        _DIALOG(DIALOG_EXPORT, UiExport::open())
        _DIALOG(DIALOG_PLAY_MENU, UiPlayMenu::open())
        _DIALOG(DIALOG_QUICKADD, UiQuickadd::open())
        _DIALOG(DIALOG_SHAPEEXTRUDER, UiShapeExtruder::open())
        _DIALOG(DIALOG_CURSORFIELD, UiCursorField::open())
        _NOANDR(DIALOG_LUASCRIPT, UiLuaEditor::open())
        _DIALOG(DIALOG_JUMPER, UiJumper::open())
        _DIALOG(DIALOG_BEAM_COLOR, UiObjColorPicker::open())
        _DIALOG(DIALOG_PIXEL_COLOR, UiObjColorPicker::open())
        _DIALOG(DIALOG_POLYGON_COLOR, UiObjColorPicker::open())
        _DIALOG(DIALOG_SAVE, UiSave::open(false))
        _DIALOG(DIALOG_SAVE_COPY, UiSave::open(true))
        _NOANDR(DIALOG_OPEN, UiLevelManager::open())
        _NOANDR(DIALOG_OPEN_STATE, UiOpenState::open(data && VOID_TO_UINT8(data) == 1))
        _NOANDR(DIALOG_OPEN_OBJECT, UiOpenObject::open(false))
        _NOANDR(DIALOG_MULTIEMITTER, UiOpenObject::open(true))
        _DIALOG(DIALOG_EMITTER, UiEmitter::open())
        _DIALOG(DIALOG_NEW_LEVEL, UiNewLevel::open())
        _DIALOG(DIALOG_SANDBOX_MODE, UiSandboxMode::open())
        _DIALOG(DIALOG_SET_FREQUENCY, UiFrequency::open(false))
        _DIALOG(DIALOG_CONFIRM_QUIT, UiConfirmQuit::open())
        _DIALOG(DIALOG_SET_COMMAND, UiCommandPad::open())
        _NOANDR(DIALOG_STICKY, UiSticky::open())
        _DIALOG(DIALOG_DIGITALDISPLAY, UiDigitalDisplay::open())
        _DIALOG(DIALOG_FXEMITTER, UiFXEmitter::open())
        _DIALOG(DIALOG_EVENTLISTENER, UiEventListener::open())
        _DIALOG(DIALOG_SFXEMITTER, UiSfxEmitterLegacy::open())
        _DIALOG(DIALOG_SFXEMITTER_2, UiSfxEmitter::open())
        _DIALOG(DIALOG_CAMTARGETER, UiCamTargeter::open())
        _DIALOG(DIALOG_SET_FREQ_RANGE, UiFrequency::open(true))
        _DIALOG(DIALOG_SET_PKG_LEVEL, UiPkgLvlSelector::open())
        _NOANDR(DIALOG_ROBOT, UiRobot::open())
        _DIALOG(DIALOG_TIMER, UiTimer::open())
        _DIALOG(DIALOG_SYNTHESIZER, UiSynthesizer::open())
        _DIALOG(DIALOG_SEQUENCER, UiSequencer::open())
        _DIALOG(DIALOG_SETTINGS, UiSettings::open())
        _DIALOG(DIALOG_VARIABLE, UiVariable::open())
        _DIALOG(DIALOG_ITEM, UiItem::open())
        _DIALOG(DIALOG_DECORATION, UiDecoration::open())
        _DIALOG(DIALOG_SET_FACTION, UiSetFaction::open())
        _DIALOG(DIALOG_RESOURCE, UiResource::open())
        _DIALOG(DIALOG_VENDOR, UiVendor::open())
        _NOANDR(DIALOG_FACTORY, UiFactory::open())
        _DIALOG(DIALOG_TREASURE_CHEST, UiTreasureChest::open())
        _DIALOG(DIALOG_RUBBER, UiRubber::open())
        _DIALOG(DIALOG_PUBLISHED, UiPublished::open())
        _DIALOG(DIALOG_COMMUNITY, UiCommunity::open())
        _DIALOG(DIALOG_ANIMAL, UiAnimal::open())
        _DIALOG(DIALOG_SOUNDMAN, UiSoundManager::open())
        _DIALOG(DIALOG_POLYGON, UiPolygon::open())
        _DIALOG(DIALOG_KEY_LISTENER, UiKeyListener::open())
        _DIALOG(DIALOG_MULTI_CONFIG, UiMultiConfig::open())
        _NOANDR(DIALOG_PUBLISH, UiPublish::open())
        _NOANDR(DIALOG_LOGIN, UiLogin::open())
        _DIALOG(DIALOG_LEVEL_INFO, UiMessage::open((char *)data, MessageType::LevelInfo))
        _DIALOG(DIALOG_PROMPT, if (G) { G->reset_touch(false); } UiPrompt::open())
        _NOANDR(DIALOG_PROMPT_SETTINGS, UiPromptSettings::open())
        _DIALOG(DIALOG_SANDBOX_TIPS, UiTips::open())

        case CLOSE_ABSOLUTELY_ALL_DIALOGS:
        case CLOSE_ALL_DIALOGS:
            ImGui::ClosePopupsOverWindow(nullptr, true);
            break;

        default:
#ifdef SDL_PLATFORM_ANDROID
            jmethodID mid = env->GetStaticMethodID(cls, "open_dialog", "(IZ)V");
            if (mid)
                env->CallStaticVoidMethod(cls, mid, (jvalue*)(jint)num, (jboolean)(data ? true : false));
#else
            tms_warnf("Unhandled dialog ID: %d", num);
#endif
            break;
    }
}

void ui::set_next_action(int action_id) {
    ui::next_action = action_id;
}

void ui::emit_signal(int num, void *data/*=0*/) {

    switch (num) {
        case SIGNAL_LOGIN_SUCCESS:
#ifndef SDL_PLATFORM_ANDROID
            UiLogin::complete_login(num);
#endif
            P.add_action(ui::next_action, 0);
            break;

#ifdef SDL_PLATFORM_ANDROID
        case SIGNAL_REGISTER_SUCCESS:
            ui::open_dialog(CLOSE_REGISTER_DIALOG);
            break;

        case SIGNAL_REGISTER_FAILED:
            ui::open_dialog(DISABLE_REGISTER_LOADER);
            break;
#else
        case SIGNAL_LOGIN_FAILED:
            ui::next_action = ACTION_IGNORE;
            UiLogin::complete_login(num);
            break;

        case SIGNAL_REFRESH_BORDERS:
            UiLevelProperties::reload_border_sizes();
            break;
#endif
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

#ifdef SDL_PLATFORM_ANDROID
    JNIEnv *env = (JNIEnv *) SDL_GetAndroidJNIEnv();
    jobject activity = (jobject) SDL_GetAndroidActivity();
    jclass cls = env->GetObjectClass(activity);

    jmethodID mid = env->GetStaticMethodID(cls, "confirm", "(Ljava/lang/String;Ljava/lang/String;IJLjava/lang/String;IJLjava/lang/String;IJZ)V");

    if (!mid)
        return;

    jstring _text = env->NewStringUTF(text);
    jstring _button1 = env->NewStringUTF(button1);
    jstring _button2 = env->NewStringUTF(button2);
    jstring _button3 = env->NewStringUTF(button3 ? button3 : "");
    env->CallStaticVoidMethod(cls, mid,
            _text,
            _button1, (jint)action1.action_id, (jlong)action1.action_data,
            _button2, (jint)action2.action_id, (jlong)action2.action_data,
            _button3, (jint)action3.action_id, (jlong)action3.action_data,
            (jboolean)_confirm_data.confirm_type == CONFIRM_TYPE_BACK_SANDBOX);
#else
    UiConfirm::open(text, button1, action1, button2, action2, button3, action3, _confirm_data);
#endif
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

    UiSandboxMenu::layout();
    UiSandboxMode::layout();
    UiQuickadd::layout();
    UiPlayMenu::layout();
    UiNewLevel::layout();
    UiLogin::layout();
    UiAnimal::layout();
    UiRubber::layout();
    UiObjColorPicker::layout();
    UiPolygon::layout();
    UiVariable::layout();
    UiSticky::layout();
    UiJumper::layout();
    UiDecoration::layout();
    UiEmitter::layout();
    UiCommandPad::layout();
    UiFrequency::layout();
    UiPkgLvlSelector::layout();
    UiEventListener::layout();
    UiResource::layout();
    UiItem::layout();
    UiSave::layout();
    UiLevelManager::layout();
    UiShapeExtruder::layout();
    UiCursorField::layout();
    UiSettings::layout();
    UiSetFaction::layout();
    UiConfirm::layout();
    UiMessage::layout();
    UiKeyListener::layout();
    UiTips::layout();
    UiPublish::layout();
    UiPublished::layout();
    UiTimer::layout();
    UiCommunity::layout();
    UiConfirmQuit::layout();
    UiLuaEditor::layout();
    UiCamTargeter::layout();
    UiVendor::layout();
    UiFXEmitter::layout();
    UiPrompt::layout();
    UiPromptSettings::layout();
    UiSoundManager::layout();
    UiSequencer::layout();
    UiExport::layout();
    UiTreasureChest::layout();
    UiLevelProperties::layout();
    UiRobot::layout();
    UiDigitalDisplay::layout();
    UiFactory::layout();
    UiSfxEmitter::layout();
    UiSfxEmitterLegacy::layout();
    UiSynthesizer::layout();
    UiMultiConfig::layout();
    UiOpenState::layout();
    UiOpenObject::layout();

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
