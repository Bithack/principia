#include <SDL3/SDL.h>

#if defined(SDL_PLATFORM_ANDROID)

#include "game.hh"
#include "main.hh"
#include "object_factory.hh"
#include "soundmanager.hh"
#include <tms/cpp.hh>
#include "network.hh"
#include <jni.h>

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

JNI_FUNC(void, addActionAsInt)(JNIEnv *env, jclass jcls, jint action_id, jlong action_data) {
    uint64_t d = (uint64_t)((int64_t)action_data);
    P.add_action(action_id, d);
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

}

#endif
