#pragma once

#include "main.hh"

#include <stdint.h>

typedef enum {
    DIALOG_NONE = 0,
    CLOSE_ALL_DIALOGS,
    CLOSE_REGISTER_DIALOG,
    DISABLE_REGISTER_LOADER,
    DIALOG_ANIMAL,
    DIALOG_BEAM_COLOR,
    DIALOG_CAMTARGETER,
    DIALOG_COMMUNITY,
    DIALOG_CONFIRM_QUIT,
    DIALOG_CURSORFIELD,
    DIALOG_DECORATION,
    DIALOG_DIGITALDISPLAY,
    DIALOG_EMITTER,
    DIALOG_EVENTLISTENER,
    DIALOG_EXPORT,
    DIALOG_FACTORY,
    DIALOG_FXEMITTER,
    DIALOG_ITEM,
    DIALOG_JUMPER,
    DIALOG_KEY_LISTENER,
    DIALOG_LEVEL_INFO,
    DIALOG_LEVEL_PROPERTIES,
    DIALOG_LOGIN,
    DIALOG_LUASCRIPT,
    DIALOG_MULTIEMITTER,
    DIALOG_MULTI_CONFIG,
    DIALOG_NEW_LEVEL,
    DIALOG_OPEN,
    DIALOG_OPEN_AUTOSAVE,
    DIALOG_OPEN_OBJECT,
    DIALOG_OPEN_STATE,
    DIALOG_PIXEL_COLOR,
    DIALOG_PLAY_MENU,
    DIALOG_POLYGON,
    DIALOG_POLYGON_COLOR,
    DIALOG_PROMPT,
    DIALOG_PROMPT_SETTINGS,
    DIALOG_PUBLISH,
    DIALOG_PUBLISHED,
    DIALOG_PUZZLE_PLAY,
    DIALOG_QUICKADD,
    DIALOG_REGISTER,
    DIALOG_RESOURCE,
    DIALOG_ROBOT,
    DIALOG_RUBBER,
    DIALOG_SANDBOX_MENU,
    DIALOG_SANDBOX_MODE,
    DIALOG_SANDBOX_TIPS,
    DIALOG_SAVE,
    DIALOG_SAVE_COPY,
    DIALOG_SEQUENCER,
    DIALOG_SETTINGS,
    DIALOG_SET_COMMAND,
    DIALOG_SET_FACTION,
    DIALOG_SET_FREQUENCY,
    DIALOG_SET_FREQ_RANGE,
    DIALOG_SET_PKG_LEVEL,
    DIALOG_SFXEMITTER,
    DIALOG_SFXEMITTER_2,
    DIALOG_SHAPEEXTRUDER,
    DIALOG_SOUNDMAN,
    DIALOG_STICKY,
    DIALOG_SYNTHESIZER,
    DIALOG_TIMER,
    DIALOG_TREASURE_CHEST,
    DIALOG_VARIABLE,
    DIALOG_VENDOR,
} Dialog;

// Hardcoded special dialogs for the Android version
#define AND_DIALOG_LOGIN 1
#define AND_DIALOG_REGISTER 2
#define AND_DIALOG_LUASCRIPT 3
#define AND_CLOSE_REGISTER_DIALOG   4
#define AND_DISABLE_REGISTER_LOADER 5

typedef enum {
    SIGNAL_LOGIN_SUCCESS,
    SIGNAL_LOGIN_FAILED,
    SIGNAL_REFRESH_BORDERS,
    SIGNAL_REGISTER_SUCCESS,
    SIGNAL_REGISTER_FAILED
} DialogSignal;

#define SAVE_REGULAR 0
#define SAVE_COPY 1

#define MAX_GRAVITY 75.f

enum {
    ALERT_INFORMATION,
};

enum {
    CONFIRM_TYPE_DEFAULT,
    CONFIRM_TYPE_BACK_SANDBOX,
};

struct confirm_data
{
    int confirm_type;

    confirm_data(int _confirm_type)
        : confirm_type(_confirm_type)
    { }
};

class ui
{
  public:
    static int next_action;

    static void init();
    static void message(const char *str, bool long_duration=false);
    static void messagef(const char *str, ...);
    static void open_dialog(Dialog num, void *data=0);
    static void open_error_dialog(const char *error_string);
    static void open_url(const char *url);
    static void emit_signal(DialogSignal num, void *data=0);
    static void set_next_action(int action_id);
    static void set_fail_action(int action_id);
    static void set_cancel_action(int action_id);
    static void quit();
    static void confirm(const char *text,
            const char *button1, struct principia_action action1,
            const char *button2, struct principia_action action2,
            const char *button3=0, struct principia_action action3=ACTION_IGNORE,
            confirm_data cd=confirm_data(CONFIRM_TYPE_DEFAULT)
            );
    static void alert(const char *text, uint8_t alert_type=ALERT_INFORMATION);
    static void render();

    static bool is_blocking();
};

extern const char* tips_pc[];
extern const char* tips_mobile[];
extern const int num_tips_pc;
extern const int num_tips_mobile;
extern int ctip;
