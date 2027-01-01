// Test tool, never part of a release: opens the playback device the way raylib does and either logs the
// WASAPI device notifications or replays those of an output that goes away and comes back, which crashed
// miniaudio 0.11.21. It uses miniaudio's internals and plays silence on the default output.
//
//   gcc -O1 -g -I<build>/_deps/raylib-src/src/external tools/qa/audio_reroute.c -o audio_reroute.exe -lole32
//   audio_reroute watch <seconds>             real notifications, logged
//   audio_reroute storm <seconds> [threads]   replayed notifications; exit code 0 means no crash
//   audio_reroute lost 0                      start after a failed reroute; 0 means it was refused
//
// Build against _deps/raylib-src/src/external to test what the port ships.
#define MA_NO_JACK
#define MA_NO_WAV
#define MA_NO_FLAC
#define MA_NO_MP3
#define MA_NO_RESOURCE_MANAGER
#define MA_NO_NODE_GRAPH
#define MA_NO_ENGINE
#define MA_NO_GENERATION
#define MA_COINIT_VALUE 2
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static ma_context context;
static ma_device device;
static volatile LONG callbacks, deadline_passed;
static ma_IMMNotificationClientVtbl logged, *original;

static void data(ma_device *d, void *out, const void *in, ma_uint32 frames) {
    (void)in;
    memset(out, 0, frames * ma_get_bytes_per_frame(d->playback.format, d->playback.channels));
    InterlockedIncrement(&callbacks);
}

static void stamp(const char *what) {
    printf("%10lu tid=%-6lu state=%d cb=%ld %s\n", GetTickCount(), GetCurrentThreadId(),
           (int)ma_device_get_state(&device), callbacks, what);
}

static HRESULT STDMETHODCALLTYPE onState(ma_IMMNotificationClient *p, const WCHAR *id, DWORD state) {
    char line[256];
    snprintf(line, sizeof line, "> stateChanged new=%lu mine=%d", state, wcscmp(id, device.playback.id.wasapi) == 0);
    stamp(line);
    HRESULT hr = original->OnDeviceStateChanged(p, id, state);
    stamp("< stateChanged");
    return hr;
}

static HRESULT STDMETHODCALLTYPE onDefault(ma_IMMNotificationClient *p, ma_EDataFlow flow, ma_ERole role, const WCHAR *id) {
    char line[256];
    snprintf(line, sizeof line, "> defaultChanged flow=%d role=%d id=%ls", flow, role, id ? id : L"(null)");
    stamp(line);
    HRESULT hr = original->OnDefaultDeviceChanged(p, flow, role, id);
    stamp("< defaultChanged");
    return hr;
}

static HRESULT STDMETHODCALLTYPE ignoreState(ma_IMMNotificationClient *p, const WCHAR *id, DWORD state) {
    (void)p; (void)id; (void)state;
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE ignoreDefault(ma_IMMNotificationClient *p, ma_EDataFlow flow, ma_ERole role, const WCHAR *id) {
    (void)p; (void)flow; (void)role; (void)id;
    return S_OK;
}

static LONG cycles;

static void defaults(ma_IMMNotificationClient *client, const WCHAR *id) {
    for (int role = 0; role < 3; role++)
        original->OnDefaultDeviceChanged(client, ma_eRender, (ma_ERole)role, id);
}

/* The sequence "watch" recorded when the TV's endpoint went away and came back. */
static DWORD WINAPI storm(void *arg) {
    unsigned seed = (unsigned)(uintptr_t)arg;
    ma_IMMNotificationClient *client = &device.wasapi.notificationClient;
    CoInitializeEx(NULL, COINIT_MULTITHREADED); /* Windows calls these from MTA pool threads */
    while (!deadline_passed) {
        WCHAR id[64];
        wcscpy(id, device.playback.id.wasapi);
        seed = seed * 1103515245u + 12345u;
        original->OnDeviceStateChanged(client, id, MA_MM_DEVICE_STATE_NOTPRESENT);
        defaults(client, id);
        Sleep((seed >> 8) % 40);
        original->OnDeviceStateChanged(client, L"other", MA_MM_DEVICE_STATE_ACTIVE);
        defaults(client, id);
        Sleep((seed >> 4) % 40);
        InterlockedIncrement(&cycles);
    }
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    setvbuf(stdout, NULL, _IONBF, 0);
    int seconds = atoi(argv[2]), threads = argc > 3 ? atoi(argv[3]) : 1;
    if (threads < 1 || threads > 8) return 2;

    ma_context_config cc = ma_context_config_init();
    if (ma_context_init(NULL, 0, &cc, &context) != MA_SUCCESS) return 3;
    ma_device_config config = ma_device_config_init(ma_device_type_playback);
    config.playback.format = ma_format_f32;
    config.playback.channels = 2;
    config.capture.format = ma_format_s16;
    config.capture.channels = 1;
    config.sampleRate = 0;
    config.dataCallback = data;
    if (ma_device_init(&context, &config, &device) != MA_SUCCESS) return 4;
    if (ma_device_start(&device) != MA_SUCCESS) return 5;
    printf("playing on %s (%ls)\n", device.playback.name, device.playback.id.wasapi);

    original = (ma_IMMNotificationClientVtbl *)device.wasapi.notificationClient.lpVtbl;
    logged = *original;
    logged.OnDeviceStateChanged = onState;
    logged.OnDefaultDeviceChanged = onDefault;

    if (!strcmp(argv[1], "lost")) { /* what a failed reroute leaves behind */
        ma_device_stop(&device);
        device.wasapi.pAudioClientPlayback = NULL;
        device.wasapi.pRenderClient = NULL;
        ma_result result = ma_device_start(&device);
        printf("start returned %s\n", ma_result_description(result));
        return result != MA_FAILED_TO_START_BACKEND_DEVICE;
    }

    if (!strcmp(argv[1], "watch")) {
        device.wasapi.notificationClient.lpVtbl = &logged;
        for (int i = 0; i < seconds; i++) Sleep(1000);
    } else {
        /* Windows must not call in at the same time: miniaudio expects one notification at a time. */
        logged.OnDeviceStateChanged = ignoreState;
        logged.OnDefaultDeviceChanged = ignoreDefault;
        device.wasapi.notificationClient.lpVtbl = &logged;
        HANDLE h[8];
        for (int i = 0; i < threads; i++)
            if (!(h[i] = CreateThread(NULL, 0, storm, (void *)(uintptr_t)(i + 1), 0, NULL))) return 7;
        for (int i = 0; i < seconds; i++) {
            Sleep(1000);
            if (i % 5 == 0) printf("t=%d cycles=%ld callbacks=%ld state=%d\n", i, cycles, callbacks, (int)ma_device_get_state(&device));
        }
        InterlockedExchange(&deadline_passed, 1);
        if (WaitForMultipleObjects(threads, h, TRUE, 30000) != WAIT_OBJECT_0) {
            stamp("TIMEOUT: a notification thread is stuck");
            if (IsDebuggerPresent()) DebugBreak();
            return 6; /* the device is still in use, so do not tear it down */
        }
    }
    stamp("end");
    ma_device_uninit(&device);
    ma_context_uninit(&context);
    puts("clean exit");
    return 0;
}
