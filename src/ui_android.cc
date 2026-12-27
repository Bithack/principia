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

#include "imgui.hh"

void ui_android_open_text_edit(const char *text) {
    JNIEnv *env = (JNIEnv*) SDL_GetAndroidJNIEnv();
    jobject activity = (jobject) SDL_GetAndroidActivity();
    jclass cls = env->GetObjectClass(activity);
    jmethodID mid = env->GetStaticMethodID(cls, "open_text_edit", "(Ljava/lang/String;)V");

    jstring jtext = env->NewStringUTF(text ? text : "");
    env->CallStaticVoidMethod(cls, mid, jtext);
}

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

JNI_FUNC(void, textEditDone)(JNIEnv *env, jclass _jcls, jstring text) {
    if (!text) {
        ImGui_NativeTextEdit_Result(nullptr);
        return;
    }

    const char *tmp = env->GetStringUTFChars(text, 0);
    ImGui_NativeTextEdit_Result(tmp);
    env->ReleaseStringUTFChars(text, tmp);
}

JNI_FUNC(jboolean, isPaused)(JNIEnv *env, jclass _cls) {
    return (jboolean)(_tms.is_paused == true);
}

JNI_FUNC(void, setPaused)(JNIEnv *env, jclass _cls, jboolean b) {
    _tms.is_paused = (b ? true : false);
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

JNI_FUNC(void, setLevelLocked)(JNIEnv *env, jclass _jcls, jboolean locked) {
    lvlinfo *l = &W->level;

    l->visibility = ((bool)locked ? LEVEL_LOCKED : LEVEL_VISIBLE);
}


}

#endif
