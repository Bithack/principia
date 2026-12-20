#include "main.hh"
#include "misc.hh"
#include "pipe.hh"
#include "settings.hh"
#include "version.hh"
#include <SDL3/SDL.h>
#include <clocale>
#include <glad/gl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>
#include <tms/cpp.hh>
#include <unistd.h>

// Include for SDL's main function wrapper
#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL_main.h>

FILE *_f_out = stdout;

int keys[235];
int mouse_down;

static int T_intercept_input(SDL_Event ev);

static void _catch_signal(int signal) {
    tms_errorf("Segmentation fault!");

    if (_f_out != stdout) {
        fflush(_f_out);
        fclose(_f_out);
    }

    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Principia",
R"(An unrecoverable error has occurred and Principia will now close.

Please report this crash to the issue tracker with the relevant steps
to reproduce it, if possible.
)", 0);

    exit(1);
}

void redirect_log_output() {
#if defined(SDL_PLATFORM_SWITCH) || (!defined(DEBUG) && !defined(SDL_PLATFORM_EMSCRIPTEN))
    char logfile[1024];
    snprintf(logfile, 1023, "%s/run.log", tms_storage_path());

    tms_infof("Redirecting log output to %s", logfile);
    FILE *log = fopen(logfile, "w+");
    if (log) {
        _f_out = log;
    } else {
        tms_errorf("Could not open log file for writing! Nevermind.");
    }
#endif
}

void print_log_header() {
    tms_printf( \
        "            _            _       _       \n"
        " _ __  _ __(_)_ __   ___(_)_ __ (_) __ _ \n"
        "| '_ \\| '__| | '_ \\ / __| | '_ \\| |/ _` |\n"
        "| |_) | |  | | | | | (__| | |_) | | (_| |\n"
        "| .__/|_|  |_|_| |_|\\___|_| .__/|_|\\__,_|\n"
        "|_|                       |_|            \n"
        "Version %s, commit %s\n", principia_version_string(), principia_version_hash());
}

static void find_data_dir() {
#if !defined(SDL_PLATFORM_ANDROID) && !defined(SDL_PLATFORM_SWITCH)
    // Check if we're in the right place
    struct stat st{};
    if (stat("data", &st) != 0) {
        // We're in the build dir, go up
        tms_infof("chdirring to ../");
        chdir("../");

        // How about now?
        if (stat("data", &st) != 0) {
            // If that doesn't work we're assuming a system install.
            tms_infof("chdirring to ./share/principia/");
            chdir("./share/principia/");

            if (stat("data", &st) != 0) {
                // We're doomed, better just fail.
                tms_fatalf("Could not find data directories.");
            }
        }
    }
#endif
}

static int do_step = 1;

#ifdef GLAD_OPTION_GL_DEBUG
void postGLCall(void *ret, const char* name, GLADapiproc apiproc, int len_args, ...) {
    GLenum error = glad_glGetError();
    if (error != GL_NO_ERROR)
        tms_errorf("GL Error: %u in %s", error, name);
}
#endif

SDL_AppResult SDL_AppInit(void **appstate, int argc, char **argv) {

#ifndef SDL_PLATFORM_ANDROID
    signal(SIGSEGV, _catch_signal);

#ifdef SDL_PLATFORM_WINDOWS
    setlocale(LC_ALL, "C");
#endif

    bool ignore_pipe = false;
    if (argc > 1 && strncmp(argv[1], "--ignore-pipe", 14) == 0) {
        tms_infof("Ignoring IPC pipe.");
        ignore_pipe = true;
    } else
        setup_pipe(argc, argv);

    const char* exedir = SDL_GetBasePath();
    tms_infof("chdirring to %s", exedir);
    chdir(exedir);
#endif

    // Switch to portable if ./portable.txt exists next to binary
    if (access("portable.txt", F_OK) == 0) {
        tms_infof("We're becoming portable!");
        tms_storage_set_portable(true);
    }

    tms_storage_create_dirs();

    // The Android app ID is com.bithack.principia because it has always been like that, but for e.g.
    // Linux we want to use se.principia_web.principia as it's a domain we have better access to for
    // e.g. Flatpak domain verification and such. SDL does not actually use the app ID currently, but
    // if they do we want to report something that's consistent with the APK itself.
#if SDL_PLATFORM_ANDROID
    #define PRINCIPIA_ID "com.bithack.principia"
#else
    #define PRINCIPIA_ID "se.principia_web.principia"
#endif
    SDL_SetAppMetadata("Principia", principia_version_string(), PRINCIPIA_ID);

    SDL_SetHint(SDL_HINT_VIDEO_WAYLAND_SCALE_TO_DISPLAY, "1");

    redirect_log_output();

    print_log_header();

    find_data_dir();

    const int compiled = SDL_VERSION;
    const int linked = SDL_GetVersion();

    tms_infof("Compiled against SDL v%d.%d.%d",
            SDL_VERSIONNUM_MAJOR(compiled),
            SDL_VERSIONNUM_MINOR(compiled),
            SDL_VERSIONNUM_MICRO(compiled));

    tms_infof("Linked against SDL v%d.%d.%d",
            SDL_VERSIONNUM_MAJOR(linked),
            SDL_VERSIONNUM_MINOR(linked),
            SDL_VERSIONNUM_MICRO(linked));

    tms_infof("Initializing SDL...");
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD);

#ifdef SDL_PLATFORM_EMSCRIPTEN
    _tms.window_width = 1280;
    _tms.window_height = 720;

#elif !defined(SDL_PLATFORM_IOS) && !defined(SDL_PLATFORM_ANDROID) && !defined(SDL_PLATFORM_SWITCH)
    const SDL_DisplayMode *mode = SDL_GetCurrentDisplayMode(SDL_GetPrimaryDisplay());
    SDL_Point screen;
    if (mode) {
        screen.x = mode->w;
        screen.y = mode->h;
    } else {
        tms_errorf("Couldn't get display mode: %s", SDL_GetError());
        screen.x = 1280;
        screen.y = 720;
    }

    _tms.window_width = 1280;

    if (mode->w <= 1280)
        _tms.window_width = (int)((double)mode->w * .9);
    else if (mode->w >= 2100 && mode->h > 1100)
        _tms.window_width = 1920;

    _tms.window_height = (int)((double)_tms.window_width * .5625);

    tms_infof("set initial res to %dx%d", _tms.window_width, _tms.window_height);
#endif

    tproject_set_args(argc, argv);

    tms_preinit();

    uint32_t flags = SDL_WINDOW_OPENGL | 0;

#ifdef SDL_PLATFORM_IOS
    flags |= SDL_WINDOW_HIGH_PIXEL_DENSITY;
#endif

#if defined(SDL_PLATFORM_ANDROID) || defined(SDL_PLATFORM_SWITCH) || defined(SDL_PLATFORM_IOS)
    flags |= SDL_WINDOW_FULLSCREEN;
#else
    _tms.window_width = settings["window_width"]->v.i;
    _tms.window_height = settings["window_height"]->v.i;

    if (settings["window_maximized"]->v.b)
        flags |= SDL_WINDOW_MAXIMIZED;

    if (settings["window_fullscreen"]->v.b)
        flags |= SDL_WINDOW_FULLSCREEN;

    if (settings["window_resizable"]->v.b)
        flags |= SDL_WINDOW_RESIZABLE;
#endif

    tms_infof("Creating window...");
    _tms._window = SDL_CreateWindow("Principia",
        _tms.window_width, _tms.window_height, flags);

    if (_tms._window == NULL) {
        tms_infof("ERROR: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

#ifdef SDL_PLATFORM_EMSCRIPTEN
    SDL_SetWindowFillDocument(_tms._window, true);
#endif

#ifdef SDL_PLATFORM_IOS
    SDL_GetWindowSizeInPixels(_tms._window, &_tms.opengl_width, &_tms.opengl_height);

    // TODO: These probably should not be the same, but it was like this in the old iOS code
    _tms.window_width = _tms.opengl_width;
    _tms.window_height = _tms.opengl_height;

#elif defined(SDL_PLATFORM_ANDROID) || defined(SDL_PLATFORM_SWITCH)
    SDL_GetWindowSizeInPixels(_tms._window, &_tms.window_width, &_tms.window_height);
#endif

#ifdef SDL_PLATFORM_IOS
    float content_scale = SDL_GetWindowPixelDensity(_tms._window);
#else
    float content_scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
#endif

    _tms.xppcm = 108.f / 2.54f * 1.5f * content_scale;
    _tms.yppcm = 107.f / 2.54f * 1.5f * content_scale;

    tms_infof("Device dimensions: %d %d", _tms.window_width, _tms.window_height);
    tms_infof("Device PPCM: %f %f", _tms.xppcm, _tms.yppcm);
    tms_infof("Device content scale: %f", content_scale);

    if (_tms.use_gles) {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);

        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 16);
    } else {
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    }

    SDL_GLContext gl_context = SDL_GL_CreateContext(_tms._window);

    if (gl_context == NULL)
        tms_fatalf("Error creating GL Context: %s", SDL_GetError());

    int version;
    if (_tms.use_gles)
        version = gladLoadGLES2((GLADloadfunc)SDL_GL_GetProcAddress);
    else
        version = gladLoadGL((GLADloadfunc)SDL_GL_GetProcAddress);
    tms_infof("Loaded GL version %d.%d", GLAD_VERSION_MAJOR(version), GLAD_VERSION_MINOR(version));

#ifdef GLAD_OPTION_GL_DEBUG
    gladSetGLPostCallback(postGLCall);
#endif

    tms_infof("GL Info: %s/%s/%s", glGetString(GL_VENDOR), glGetString(GL_RENDERER), glGetString(GL_VERSION));
    tms_infof("GLSL Version: %s", glGetString(GL_SHADING_LANGUAGE_VERSION));
    tms_infof("GL Extensions: %s", glGetString(GL_EXTENSIONS));

#ifdef SDL_PLATFORM_WINDOWS

    if (!GLAD_GL_VERSION_1_2) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Principia",
R"(Your graphics driver does not support OpenGL >1.1 and as such Principia will not start.
Most likely this is because you do not have any graphics drivers installed and are using
Windows' software rendering driver. Please install the necessary driver for your
graphics card.

If you are on a VM for testing purposes, then you can use Mesa's software renderer to
get Principia running. (place the Mesa opengl32.dll library next to principia.exe))", 0);

        return SDL_APP_FAILURE;
    }

#endif

    tms_init();

    if (_tms.screen == 0) {
        tms_fatalf("Context has no initial screen!");
    }

    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result) {
    tproject_quit();
    SDL_Quit();
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *ev) {
    switch (ev->type) {
#ifdef SDL_PLATFORM_MACOS
        case SDL_EVENT_DROP_FILE: {
            char *args[2] = {0,0};
            args[1] = (char*)ev->drop.data;
            tproject_set_args(2, args);
            break;
        }
#endif

        #if defined(SDL_PLATFORM_ANDROID) || defined(SDL_PLATFORM_IOS)
            case SDL_EVENT_WINDOW_MINIMIZED:
                tproject_soft_pause();
                do_step = 0;
                break;

            case SDL_EVENT_WINDOW_RESTORED:
                tproject_soft_resume();
                do_step = 1;
                break;
        #else
            case SDL_EVENT_WINDOW_RESIZED: {
                tms_infof("Window %d resized to %dx%d",
                        ev->window.windowID, ev->window.data1,
                        ev->window.data2);
                int w = ev->window.data1;
                int h = ev->window.data2;

                _tms.window_width  = _tms.opengl_width  = w;
                _tms.window_height = _tms.opengl_height = h;

                tproject_window_size_changed();
            } break;
            case SDL_EVENT_WINDOW_MAXIMIZED:
                settings["window_maximized"]->v.b = true;
                break;
            case SDL_EVENT_WINDOW_RESTORED:
                settings["window_maximized"]->v.b = false;
                break;
        #endif

        case SDL_EVENT_QUIT:
            _tms.state = TMS_STATE_QUITTING;
            break;

        case SDL_EVENT_KEY_DOWN:
            T_intercept_input(*ev);
            keys[ev->key.scancode] = 1;
            break;

        case SDL_EVENT_KEY_UP:
            T_intercept_input(*ev);
            keys[ev->key.scancode] = 0;
            break;

        case SDL_EVENT_FINGER_DOWN:
        case SDL_EVENT_FINGER_UP:
        case SDL_EVENT_FINGER_MOTION:
        case SDL_EVENT_MOUSE_WHEEL:
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
        case SDL_EVENT_MOUSE_MOTION:
        case SDL_EVENT_TEXT_INPUT:
            T_intercept_input(*ev);
        break;
    }
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate) {

    if (do_step) {
        for (int i = 0; i < 235; ++i) {
            if (keys[i] == 1) {
                struct tms_event spec;
                spec.type = TMS_EV_KEY_DOWN;
                spec.data.key.keycode = i;

                tms_event_push(spec);
            }
        }
    }

    if (_tms.state == TMS_STATE_QUITTING) {
        return SDL_APP_SUCCESS;
    }

    if (_tms.is_paused) {
        SDL_Delay(100);
        return SDL_APP_CONTINUE;
    }

    tms_step();
    tms_begin_frame();
    tms_render();
    SDL_GL_SwapWindow(_tms._window);
    tms_end_frame();

    return SDL_APP_CONTINUE;
}

int mouse_button_to_pointer_id(int button) {
    switch (button) {
        case SDL_BUTTON_LEFT: return 0;
        case SDL_BUTTON_RIGHT: return 1;
        case SDL_BUTTON_MIDDLE: return 2;
        default: return 4;
    }
}

static uint64_t finger_ids[MAX_P];

static int finger_to_pointer(uint64_t finger, bool create) {
    for (int x = 0; x < MAX_P; x++) {
        // If create=true, find first empty slot
        // else, find the slot that matches the finger ID returned from SDL
        if ((finger_ids[x] == 0 && create) || finger_ids[x] == finger) {
            finger_ids[x] = finger;
            return x;
        }
    }

    // No slot found... Who has more than ten fingers?

    // Just replace the last one with this new finger ID.
    finger_ids[MAX_P-1] = finger;
    return MAX_P-1;
}

int T_intercept_input(SDL_Event ev) {
    struct tms_event spec;
    spec.type = -1;

    int motion_y = _tms.window_height-ev.motion.y;
    int button_y = _tms.window_height-ev.button.y;

    int f;

    switch (ev.type) {
        case SDL_EVENT_KEY_DOWN:
            if (ev.key.repeat)
                spec.type = TMS_EV_KEY_REPEAT;
            else
                spec.type = TMS_EV_KEY_PRESS;

            spec.data.key.keycode = ev.key.scancode;

            spec.data.key.mod = ev.key.mod;
            switch (spec.data.key.keycode) {
                case TMS_KEY_LEFT_CTRL: spec.data.key.mod |= TMS_MOD_LCTRL; break;
                case TMS_KEY_RIGHT_CTRL: spec.data.key.mod |= TMS_MOD_RCTRL; break;
                case TMS_KEY_LEFT_SHIFT: spec.data.key.mod |= TMS_MOD_LSHIFT; break;
                case TMS_KEY_RIGHT_SHIFT: spec.data.key.mod |= TMS_MOD_RSHIFT; break;
            }
            break;

        case SDL_EVENT_KEY_UP:
            spec.type = TMS_EV_KEY_UP;
            spec.data.key.keycode = ev.key.scancode;

            spec.data.key.mod = ev.key.mod;
            break;

        case SDL_EVENT_FINGER_DOWN:
            spec.type = TMS_EV_POINTER_DOWN;
            spec.data.button.pointer_id = finger_to_pointer(ev.tfinger.fingerID, true);
            spec.data.button.x = (int)(ev.tfinger.x*(float)_tms.window_width);
            spec.data.button.y = _tms.window_height-(int)(ev.tfinger.y*(float)_tms.window_height);
            break;

        case SDL_EVENT_FINGER_UP:
            spec.type = TMS_EV_POINTER_UP;
            f = finger_to_pointer(ev.tfinger.fingerID, false);
            spec.data.button.pointer_id = f;
            spec.data.button.x = (int)(ev.tfinger.x*(float)_tms.window_width);
            spec.data.button.y = _tms.window_height-(int)(ev.tfinger.y*(float)_tms.window_height);

            // Free up the slot for this finger ID
            finger_ids[SDL_min(f, MAX_P - 1)] = 0;
            break;

        case SDL_EVENT_FINGER_MOTION:
            spec.type = TMS_EV_POINTER_DRAG;
            spec.data.button.pointer_id = finger_to_pointer(ev.tfinger.fingerID, false);
            spec.data.button.x = (int)(ev.tfinger.x*(float)_tms.window_width);
            spec.data.button.y = _tms.window_height-(int)(ev.tfinger.y*(float)_tms.window_height);
            break;

        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (ev.button.which == SDL_TOUCH_MOUSEID)
                return T_OK;

            spec.type = TMS_EV_POINTER_DOWN;
            spec.data.button.pointer_id = mouse_button_to_pointer_id(ev.button.button);
            spec.data.button.x = ev.button.x;
            spec.data.button.y = button_y;
            spec.data.button.button = ev.button.button;

            if (mouse_down == 0)
                mouse_down = ev.button.button;

            break;

        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (ev.button.which == SDL_TOUCH_MOUSEID)
                return T_OK;

            spec.type = TMS_EV_POINTER_UP;
            spec.data.button.pointer_id = mouse_button_to_pointer_id(ev.button.button);
            spec.data.button.x = ev.button.x;
            spec.data.button.y = button_y;
            spec.data.button.button = ev.button.button;

            if (mouse_down == ev.button.button)
                mouse_down = 0;

            break;

        case SDL_EVENT_MOUSE_MOTION:
            if (ev.button.which == SDL_TOUCH_MOUSEID)
                return T_OK;

            spec.data.button.pointer_id = mouse_button_to_pointer_id(ev.button.button);

            if (mouse_down) {
                spec.type = TMS_EV_POINTER_DRAG;
                spec.data.button.x = ev.motion.x;
                spec.data.button.y = button_y;
                spec.data.button.button = mouse_down;
            } else {
                spec.type = TMS_EV_POINTER_MOVE;
                spec.data.button.x = ev.motion.x;
                spec.data.button.y = motion_y;
            }

            break;

        case SDL_EVENT_MOUSE_WHEEL:
            spec.type = TMS_EV_POINTER_SCROLL;
            spec.data.scroll.x = ev.wheel.x;
            spec.data.scroll.y = ev.wheel.y;
            float mx, my;
            SDL_GetMouseState(&mx, &my);
            spec.data.scroll.mouse_x = (int)mx;
            spec.data.scroll.mouse_y = (int)my;
            break;

        case SDL_EVENT_TEXT_INPUT:
            spec.type = TMS_EV_TEXT_INPUT;
            spec.data.text.text = ev.text.text;
            break;
    }

    tms_event_push(spec);

    return T_OK;
}
