#include <SDL3/SDL.h>

#if defined(SDL_PLATFORM_ANDROID)

#include "game.hh"
#include "main.hh"
#include "menu-play.hh"
#include "object_factory.hh"
#include "pkgman.hh"
#include "settings.hh"
#include "soundmanager.hh"
#include "ui.hh"
#include <sstream>
#include <tms/cpp.hh>
#include "network.hh"
#include <jni.h>
#include <sstream>

/** ++Generic **/

extern "C" {

#define JNI_FUNC(type, name) __attribute__((visibility("default"), used, retain)) type Java_com_bithack_principia_PrincipiaBackend_##name


JNI_FUNC(jstring, getCommunityHost)(JNIEnv *env, jclass jcls) {
    return env->NewStringUTF(P.community_host);
}

JNI_FUNC(jstring, getCookies)(JNIEnv *env, jclass jcls) {
    char *token;
    P_get_cookie_data(&token);

    return env->NewStringUTF(token);
}

JNI_FUNC(void, addAction)(JNIEnv *env, jclass jcls, jint action_id, jstring action_string) {
    SDL_LockMutex(P.action_mutex);
    if (P.num_actions < MAX_ACTIONS) {
        P.actions[P.num_actions].id = (int)action_id;

        const char *str = env->GetStringUTFChars(action_string, 0);
        P.actions[P.num_actions].id = (int)action_id;
        P.actions[P.num_actions].data = INT_TO_VOID(atoi(str));
        P.num_actions ++;

        env->ReleaseStringUTFChars(action_string, str);
    }
    SDL_UnlockMutex(P.action_mutex);
}

JNI_FUNC(void, addActionAsInt)(JNIEnv *env, jclass jcls, jint action_id, jlong action_data) {
    uint64_t d = (uint64_t)((int64_t)action_data);
    P.add_action(action_id, d);
}

JNI_FUNC(void, addActionAsTriple)(JNIEnv *env, jclass jcls, jint action_id, jlong data0, jlong data1, jlong data2) {
    uint32_t *vec = (uint32_t*)malloc(sizeof(uint32_t)*3);
    vec[0] = data0;
    vec[1] = data1;
    vec[2] = data2;
    P.add_action(action_id, (void*)vec);
}

JNI_FUNC(jstring, getPropertyString)(JNIEnv *env, jclass _jcls, jint property_index) {
    char *nm = 0;
    entity *e = G->selection.e;

    if (e && property_index < e->num_properties && e->properties[property_index].type == P_STR) {
        nm = e->properties[property_index].v.s.buf;
    }

    if (nm == 0) {
        return env->NewStringUTF("");
    }

    return env->NewStringUTF(nm);
}

JNI_FUNC(void, setPropertyString)(JNIEnv *env, jclass _jcls, jint property_index, jstring value) {
    entity *e = G->selection.e;

    if (e && property_index < e->num_properties && e->properties[property_index].type == P_STR) {
        const char *tmp = env->GetStringUTFChars(value, 0);
        e->set_property(property_index, tmp);
        env->ReleaseStringUTFChars(value, tmp);
    } else {
        tms_errorf("Invalid set_property string");
    }
}

JNI_FUNC(void, setPropertyInt)(JNIEnv *env, jclass _jcls, jint property_index, jlong value) {
    entity *e = G->selection.e;

    if (e && property_index < e->num_properties && e->properties[property_index].type == P_INT)
        e->properties[property_index].v.i = (uint32_t)value;
    else
        tms_errorf("Invalid set_property int");
}

JNI_FUNC(void, setSetting)(JNIEnv *env, jclass _jcls, jstring setting_name, jboolean value) {
    const char *str = env->GetStringUTFChars(setting_name, 0);
    tms_infof("Setting setting %s to %s", str, value ? "TRUE" : "FALSE");
    settings[str]->v.b = (bool)value;

    env->ReleaseStringUTFChars(setting_name, str);
}

JNI_FUNC(jboolean, getSettingBool)(JNIEnv *env, jclass _jcls, jstring setting_name) {
    const char *str = env->GetStringUTFChars(setting_name, 0);
    jboolean ret = (jboolean)settings[str]->v.b;
    env->ReleaseStringUTFChars(setting_name, str);

    return ret;
}

JNI_FUNC(void, login)(JNIEnv *env, jclass _jcls, jstring username, jstring password) {
    const char *tmp_username = env->GetStringUTFChars(username, 0);
    const char *tmp_password = env->GetStringUTFChars(password, 0);
    struct login_data *data = (struct login_data*)malloc(sizeof(struct login_data));

    snprintf(data->username, 256, "%s", tmp_username);
    snprintf(data->password, 256, "%s", tmp_password);

    env->ReleaseStringUTFChars(username, tmp_username);
    env->ReleaseStringUTFChars(password, tmp_password);

    P.add_action(ACTION_LOGIN, (void*)data);
}

JNI_FUNC(void, register)(JNIEnv *env, jclass _jcls, jstring username, jstring email, jstring password) {
    const char *tmp_username = env->GetStringUTFChars(username, 0);
    const char *tmp_email = env->GetStringUTFChars(email, 0);
    const char *tmp_password = env->GetStringUTFChars(password, 0);
    struct register_data *data = (struct register_data*)malloc(sizeof(struct register_data));

    snprintf(data->username, 256, "%s", tmp_username);
    snprintf(data->email,    256, "%s", tmp_email);
    snprintf(data->password, 256, "%s", tmp_password);

    env->ReleaseStringUTFChars(username, tmp_username);
    env->ReleaseStringUTFChars(email, tmp_email);
    env->ReleaseStringUTFChars(password, tmp_password);

    P.add_action(ACTION_REGISTER, (void*)data);
}

JNI_FUNC(void, focusGL)(JNIEnv *env, jclass _jcls, jboolean focus) {
    P.focused = (int)(bool)focus;
    if (P.focused)
        sm::resume_all();
    else
        sm::pause_all();

    tms_infof("received focus event: %d", (int)(bool)focus);
}

JNI_FUNC(jboolean, isPaused)(JNIEnv *env, jclass _cls) {
    return (jboolean)(_tms.is_paused == true);
}

JNI_FUNC(void, setPaused)(JNIEnv *env, jclass _cls, jboolean b) {
    _tms.is_paused = (b ? true : false);
}

/** ++Prompt **/
JNI_FUNC(void, setPromptPropertyString)(JNIEnv *env, jclass _jcls, jint property_index, jstring value) {
    if (G->current_prompt) {
        const char *tmp = env->GetStringUTFChars(value, 0);
        G->current_prompt->set_property(property_index, tmp);
        env->ReleaseStringUTFChars(value, tmp);
    }
}

JNI_FUNC(jstring, getPromptPropertyString)(JNIEnv *env, jclass _jcls, jint property_index) {
    char *nm = 0;

    if (G->current_prompt) {
        tms_infof("Current prompt is set!");
        nm = G->current_prompt->properties[property_index].v.s.buf;
    } else {
        tms_infof("Current prompt is not set!");
    }

    if (nm == 0)
        return env->NewStringUTF("");

    return env->NewStringUTF(nm);
}

JNI_FUNC(void, refreshPrompt)(JNIEnv *env, jclass _jcls) {
    if (G->current_prompt) {
        ui::message("Prompt properties saved!");
        G->current_prompt = 0;
    }
}

JNI_FUNC(void, fixed)(JNIEnv *env, jclass _jcls) {
    if (G->selection.e) {
        entity *e = G->selection.e;

        P.add_action(ACTION_HIGHLIGHT_SELECTED, 0);
        P.add_action(ACTION_RESELECT, 0);
    }
}

/** ++++++++++++++++++++++++++ **/

static char *_tmp_args[2];
static char _tmp_arg1[256];

JNI_FUNC(void, setarg)(JNIEnv *env, jclass _jcls, jstring arg) {
    _tmp_args[0] = 0;
    _tmp_args[1] = _tmp_arg1;

    const char *tmp = env->GetStringUTFChars(arg, 0);
    int len = env->GetStringUTFLength(arg);

    if (len > 255)
        len = 255;

    memcpy(&_tmp_arg1, tmp, len);
    _tmp_arg1[len] = '\0';

    tproject_set_args(2, _tmp_args);

    env->ReleaseStringUTFChars(arg, tmp);
}

JNI_FUNC(void, setLevelName)(JNIEnv *env, jclass _jcls, jstring name) {
    const char *tmp = env->GetStringUTFChars(name, 0);
    int len = env->GetStringUTFLength(name);

    if (len > LEVEL_NAME_MAX_LEN) {
        len = LEVEL_NAME_MAX_LEN;
    }

    memcpy(W->level.name, tmp, len);
    W->level.name_len = len;

    env->ReleaseStringUTFChars(name, tmp);
}

JNI_FUNC(jstring, getLevelName)(JNIEnv *env, jclass _jcls) {
    jstring str;
    char tmp[257];

    char *nm = W->level.name;
    memcpy(tmp, nm, W->level.name_len);

    tmp[W->level.name_len] = '\0';

    str = env->NewStringUTF(tmp);
    return str;
}

JNI_FUNC(jstring, getLevels)(JNIEnv *env, jclass _jcls, jint level_type) {
    std::stringstream b("", std::ios_base::app | std::ios_base::out);

    lvlfile *level = pkgman::get_levels((int)level_type);

    while (level) {
        b << level->id << ',';
        b << level->save_id << ',';
        b << level->id_type << ',';
        b << level->name;
        b << '\n';
        lvlfile *next = level->next;
        delete level;
        level = next;
    }

    tms_infof("getLevels: %s", b.str().c_str());

    jstring str;
    str = env->NewStringUTF(b.str().c_str());
    return str;
}

JNI_FUNC(jint, getLevelType)(JNIEnv *env, jclass _jcls) {
    tms_infof("Level type: %d", W->level.type);
    return (jint)W->level.type;
}

JNI_FUNC(void, setLevelType)(JNIEnv *env, jclass _jcls, jint type) {
    if (type >= LCAT_PUZZLE && type <= LCAT_CUSTOM) {
        P.add_action(ACTION_SET_LEVEL_TYPE, (void*)type);
    }
}

JNI_FUNC(jstring, getAvailableBgs)(JNIEnv *env, jclass _jcls) {
    std::stringstream b("", std::ios_base::app | std::ios_base::out);

    for (int x=0; x<num_bgs; ++x) {
        b << available_bgs[x];
        b << '\n';
    }

    jstring str;
    str = env->NewStringUTF(b.str().c_str());
    return str;
}

JNI_FUNC(jstring, getLevelDescription)(JNIEnv *env, jclass _jcls) {
    char *descr = W->level.descr;
    if (descr == 0 || W->level.descr_len == 0) {
        return env->NewStringUTF("");
    }

    return env->NewStringUTF(descr);
}

JNI_FUNC(void, setLevelDescription)(JNIEnv *env, jclass _jcls, jstring descr) {
    lvlinfo *l = &W->level;
    const char *tmp = env->GetStringUTFChars(descr, 0);
    int len = env->GetStringUTFLength(descr);

    if (len > LEVEL_DESCR_MAX_LEN)
        len = LEVEL_DESCR_MAX_LEN;

    if (len == 0) {
        l->descr = 0;
    } else {
        l->descr = (char*)realloc(l->descr, len+1);

        memcpy(l->descr, tmp, len);
        l->descr[len] = '\0';
    }

    l->descr_len = len;

    env->ReleaseStringUTFChars(descr, tmp);

    tms_debugf("New description: '%s'", l->descr);
}

JNI_FUNC(jstring, getLevelInfo)(JNIEnv *env, jclass _jcls) {
    char info[2048];

    lvlinfo *l = &W->level;

    /**
     * int bg,
     * int left_border, int right_border, int bottom_border, int top_border,
     * float gravity_x, float gravity_y,
     * int position_iterations, int velocity_iterations,
     * int final_score,
     * boolean pause_on_win, boolean display_score,
     * float prismatic_tolerance, float pivot_tolerance,
     * int color,
     * float linear_damping,
     * float angular_damping,
     * float joint_friction,
     * float creature_absorb_time
     **/

    sprintf(info,
            "%u,"
            "%u,"
            "%u,"
            "%u,"
            "%u,"
            "%.1f,"
            "%.1f,"
            "%u,"
            "%u,"
            "%u,"
            "%s,"
            "%s,"
            "%f,"
            "%f,"
            "%d,"
            "%f,"
            "%f,"
            "%f,"
            "%f,"
            "%f,"
            ,
                l->bg,
                l->size_x[0], l->size_x[1], l->size_y[0], l->size_y[1],
                l->gravity_x, l->gravity_y,
                l->position_iterations, l->velocity_iterations,
                l->final_score,
                l->pause_on_finish ? "true" : "false",
                l->show_score ? "true" : "false",
                l->prismatic_tolerance, l->pivot_tolerance,
                l->bg_color,
                l->linear_damping,
                l->angular_damping,
                l->joint_friction,
                l->dead_enemy_absorb_time,
                l->time_before_player_can_respawn
            );

    jstring str;
    str = env->NewStringUTF(info);
    return str;
}

JNI_FUNC(jint, getLevelVersion)(JNIEnv *env, jclass _jcls) {
    lvlinfo *l = &W->level;

    return (jint)l->version;
}

JNI_FUNC(jint, getMaxLevelVersion)(JNIEnv *env, jclass _jcls) {
    return (jint)LEVEL_VERSION;
}


JNI_FUNC(void, setLevelLocked)(JNIEnv *env, jclass _jcls, jboolean locked) {
    lvlinfo *l = &W->level;

    l->visibility = ((bool)locked ? LEVEL_LOCKED : LEVEL_VISIBLE);
}

JNI_FUNC(void, setLevelInfo)(
        JNIEnv *env, jclass _jcls,
        jint bg,
        jint border_left, jint border_right, jint border_bottom, jint border_top,
        jfloat gravity_x, jfloat gravity_y,
        jint position_iterations, jint velocity_iterations,
        jint final_score,
        jboolean pause_on_win, jboolean display_score,
        jfloat prismatic_tolerance, jfloat pivot_tolerance,
        jint bg_color,
        jfloat linear_damping,
        jfloat angular_damping,
        jfloat joint_friction,
        jfloat dead_enemy_absorb_time,
        jfloat time_before_player_can_respawn
        ) {
    lvlinfo *l = &W->level;

    /**
      * int bg,
      * int left_border, int right_border, int bottom_border, int top_border,
      * float gravity_x, float gravity_y,
      * int position_iterations, int velocity_iterations,
      * int final_score,
      * boolean pause_on_win,
      * boolean display_score
      **/
    l->bg = (uint8_t)bg;

    uint16_t left  = (uint16_t)border_left;
    uint16_t right = (uint16_t)border_right;
    uint16_t down  = (uint16_t)border_bottom;
    uint16_t up    = (uint16_t)border_top;

    float w = (float)left + (float)right;
    float h = (float)down + (float)up;

    bool resized = false;

    if (w < 5.f) {
        resized = true;
        left += 6-(uint16_t)w;
    }
    if (h < 5.f) {
        resized = true;
        down += 6-(uint16_t)w;
    }

    if (resized) {
        ui::message("Your level size was increased to the minimum allowed.");
    }

    l->size_x[0] = left;
    l->size_x[1] = right;
    l->size_y[0] = down;
    l->size_y[1] = up;
    l->gravity_x = (float)gravity_x;
    l->gravity_y = (float)gravity_y;
    l->final_score = (uint32_t)final_score;
    l->position_iterations = (uint8_t)position_iterations;
    l->velocity_iterations = (uint8_t)velocity_iterations;
    l->pause_on_finish = (bool)pause_on_win;
    l->show_score = (bool)display_score;
    l->prismatic_tolerance = (float)prismatic_tolerance;
    l->pivot_tolerance = (float)pivot_tolerance;
    l->bg_color = (int)bg_color;
    l->linear_damping = (float)linear_damping;
    l->angular_damping = (float)angular_damping;
    l->joint_friction = (float)joint_friction;
    l->dead_enemy_absorb_time = (float)dead_enemy_absorb_time;
    l->time_before_player_can_respawn = (float)time_before_player_can_respawn;

    P.add_action(ACTION_RELOAD_LEVEL, 0);
}

JNI_FUNC(void, resetLevelFlags)(JNIEnv *env, jclass _jcls, jlong flag) {
    lvlinfo *l = &W->level;

    l->flags = 0;
}

JNI_FUNC(void, setLevelFlag)(JNIEnv *env, jclass _jcls, jlong _flag) {
    lvlinfo *l = &W->level;

    uint32_t flag = (uint32_t)_flag;

    //tms_infof("x: %d", flag);
    uint64_t f = (uint64_t)(1ULL << flag);
    //tms_infof("f: %llu", f);

    //tms_infof("Flags before: %llu", l->flags);
    l->flags |= f;
    //tms_infof("Flags after: %llu", l->flags);
}

JNI_FUNC(jboolean, getLevelFlag)(JNIEnv *env, jclass _jcls, jlong _flag) {
    lvlinfo *l = &W->level;

    uint32_t flag = (uint32_t)_flag;
    uint64_t f = (1ULL << flag);

    return (jboolean)(l->flag_active(f));
}

}

#endif
