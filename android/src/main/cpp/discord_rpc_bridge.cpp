#include <android/log.h>
#include <dlfcn.h>
#include <jni.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>

#define LOG_TAG "DiscordSocialRpc"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

namespace {

// Minimal ABI definitions matching Discord Social SDK 1.11 cdiscord.h.
struct Discord_String {
    uint8_t* ptr;
    size_t size;
};

struct Discord_Client {
    void* opaque;
};

struct Discord_Activity {
    void* opaque;
};

struct Discord_ActivityAssets {
    void* opaque;
};

struct Discord_ActivityTimestamps {
    void* opaque;
};

struct Discord_ActivityButton {
    void* opaque;
};

struct Discord_ClientResult;

using FreeFn = void (*)(void*);
using UpdateRpcCb = void (*)(Discord_ClientResult*, void*);

struct DiscordApi {
    void* handle = nullptr;

    void (*runCallbacks)() = nullptr;

    void (*clientInit)(Discord_Client*) = nullptr;
    void (*clientDrop)(Discord_Client*) = nullptr;
    void (*clientSetApplicationId)(Discord_Client*, uint64_t) = nullptr;
    void (*clientUpdateRichPresence)(Discord_Client*, Discord_Activity*, UpdateRpcCb, FreeFn, void*) = nullptr;
    void (*clientClearRichPresence)(Discord_Client*) = nullptr;

    void (*activityInit)(Discord_Activity*) = nullptr;
    void (*activityDrop)(Discord_Activity*) = nullptr;
    void (*activitySetName)(Discord_Activity*, Discord_String) = nullptr;
    void (*activitySetType)(Discord_Activity*, int32_t) = nullptr;
    void (*activitySetStatusDisplayType)(Discord_Activity*, int32_t*) = nullptr;
    void (*activitySetState)(Discord_Activity*, Discord_String*) = nullptr;
    void (*activitySetStateUrl)(Discord_Activity*, Discord_String*) = nullptr;
    void (*activitySetDetails)(Discord_Activity*, Discord_String*) = nullptr;
    void (*activitySetDetailsUrl)(Discord_Activity*, Discord_String*) = nullptr;
    void (*activitySetAssets)(Discord_Activity*, Discord_ActivityAssets*) = nullptr;
    void (*activitySetTimestamps)(Discord_Activity*, Discord_ActivityTimestamps*) = nullptr;
    void (*activityAddButton)(Discord_Activity*, const Discord_ActivityButton*) = nullptr;

    void (*assetsInit)(Discord_ActivityAssets*) = nullptr;
    void (*assetsDrop)(Discord_ActivityAssets*) = nullptr;
    void (*assetsSetLargeImage)(Discord_ActivityAssets*, Discord_String*) = nullptr;
    void (*assetsSetLargeText)(Discord_ActivityAssets*, Discord_String*) = nullptr;
    void (*assetsSetLargeUrl)(Discord_ActivityAssets*, Discord_String*) = nullptr;
    void (*assetsSetSmallImage)(Discord_ActivityAssets*, Discord_String*) = nullptr;
    void (*assetsSetSmallText)(Discord_ActivityAssets*, Discord_String*) = nullptr;
    void (*assetsSetSmallUrl)(Discord_ActivityAssets*, Discord_String*) = nullptr;

    void (*timestampsInit)(Discord_ActivityTimestamps*) = nullptr;
    void (*timestampsDrop)(Discord_ActivityTimestamps*) = nullptr;
    void (*timestampsSetStart)(Discord_ActivityTimestamps*, uint64_t) = nullptr;
    void (*timestampsSetEnd)(Discord_ActivityTimestamps*, uint64_t) = nullptr;

    void (*buttonInit)(Discord_ActivityButton*) = nullptr;
    void (*buttonDrop)(Discord_ActivityButton*) = nullptr;
    void (*buttonSetLabel)(Discord_ActivityButton*, Discord_String) = nullptr;
    void (*buttonSetUrl)(Discord_ActivityButton*, Discord_String) = nullptr;

    bool (*resultSuccessful)(Discord_ClientResult*) = nullptr;
};

template <typename T>
bool loadSym(void* handle, const char* name, T& out) {
    out = reinterpret_cast<T>(dlsym(handle, name));
    if (!out) {
        LOGE("Missing symbol: %s", name);
        return false;
    }
    return true;
}

Discord_String toDiscordString(const std::string& s) {
    return Discord_String{
        reinterpret_cast<uint8_t*>(const_cast<char*>(s.data())),
        s.size(),
    };
}

std::string toStdString(JNIEnv* env, jstring value) {
    if (!value) return {};
    const char* chars = env->GetStringUTFChars(value, nullptr);
    if (!chars) return {};
    std::string out(chars);
    env->ReleaseStringUTFChars(value, chars);
    return out;
}

std::mutex gMutex;
DiscordApi gApi;
Discord_Client gClient{};
bool gClientReady = false;
std::atomic<bool> gPumpRunning{false};
std::thread gPumpThread;

void startCallbackPump() {
    if (gPumpRunning.exchange(true)) return;
    gPumpThread = std::thread([] {
        while (gPumpRunning.load()) {
            {
                std::lock_guard<std::mutex> lock(gMutex);
                if (gApi.runCallbacks && gClientReady) {
                    gApi.runCallbacks();
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(250));
        }
    });
}

void stopCallbackPump() {
    if (!gPumpRunning.exchange(false)) return;
    if (gPumpThread.joinable()) {
        gPumpThread.join();
    }
}

void onUpdateRpcResult(Discord_ClientResult* result, void*) {
    if (gApi.resultSuccessful && result && !gApi.resultSuccessful(result)) {
        LOGI("UpdateRichPresence returned non-success");
    }
}

bool loadLibraryLocked(const char* path) {
    if (gApi.handle) return true;

    void* handle = dlopen(path, RTLD_NOW);
    if (!handle) {
        LOGE("dlopen(%s) failed: %s", path, dlerror());
        return false;
    }

    DiscordApi api;
    api.handle = handle;

    bool ok = true;
    ok &= loadSym(handle, "Discord_RunCallbacks", api.runCallbacks);
    ok &= loadSym(handle, "Discord_Client_Init", api.clientInit);
    ok &= loadSym(handle, "Discord_Client_Drop", api.clientDrop);
    ok &= loadSym(handle, "Discord_Client_SetApplicationId", api.clientSetApplicationId);
    ok &= loadSym(handle, "Discord_Client_UpdateRichPresence", api.clientUpdateRichPresence);
    ok &= loadSym(handle, "Discord_Client_ClearRichPresence", api.clientClearRichPresence);

    ok &= loadSym(handle, "Discord_Activity_Init", api.activityInit);
    ok &= loadSym(handle, "Discord_Activity_Drop", api.activityDrop);
    ok &= loadSym(handle, "Discord_Activity_SetName", api.activitySetName);
    ok &= loadSym(handle, "Discord_Activity_SetType", api.activitySetType);
    ok &= loadSym(handle, "Discord_Activity_SetStatusDisplayType", api.activitySetStatusDisplayType);
    ok &= loadSym(handle, "Discord_Activity_SetState", api.activitySetState);
    ok &= loadSym(handle, "Discord_Activity_SetStateUrl", api.activitySetStateUrl);
    ok &= loadSym(handle, "Discord_Activity_SetDetails", api.activitySetDetails);
    ok &= loadSym(handle, "Discord_Activity_SetDetailsUrl", api.activitySetDetailsUrl);
    ok &= loadSym(handle, "Discord_Activity_SetAssets", api.activitySetAssets);
    ok &= loadSym(handle, "Discord_Activity_SetTimestamps", api.activitySetTimestamps);
    ok &= loadSym(handle, "Discord_Activity_AddButton", api.activityAddButton);

    ok &= loadSym(handle, "Discord_ActivityAssets_Init", api.assetsInit);
    ok &= loadSym(handle, "Discord_ActivityAssets_Drop", api.assetsDrop);
    ok &= loadSym(handle, "Discord_ActivityAssets_SetLargeImage", api.assetsSetLargeImage);
    ok &= loadSym(handle, "Discord_ActivityAssets_SetLargeText", api.assetsSetLargeText);
    ok &= loadSym(handle, "Discord_ActivityAssets_SetLargeUrl", api.assetsSetLargeUrl);
    ok &= loadSym(handle, "Discord_ActivityAssets_SetSmallImage", api.assetsSetSmallImage);
    ok &= loadSym(handle, "Discord_ActivityAssets_SetSmallText", api.assetsSetSmallText);
    ok &= loadSym(handle, "Discord_ActivityAssets_SetSmallUrl", api.assetsSetSmallUrl);

    ok &= loadSym(handle, "Discord_ActivityTimestamps_Init", api.timestampsInit);
    ok &= loadSym(handle, "Discord_ActivityTimestamps_Drop", api.timestampsDrop);
    ok &= loadSym(handle, "Discord_ActivityTimestamps_SetStart", api.timestampsSetStart);
    ok &= loadSym(handle, "Discord_ActivityTimestamps_SetEnd", api.timestampsSetEnd);

    ok &= loadSym(handle, "Discord_ActivityButton_Init", api.buttonInit);
    ok &= loadSym(handle, "Discord_ActivityButton_Drop", api.buttonDrop);
    ok &= loadSym(handle, "Discord_ActivityButton_SetLabel", api.buttonSetLabel);
    ok &= loadSym(handle, "Discord_ActivityButton_SetUrl", api.buttonSetUrl);

    loadSym(handle, "Discord_ClientResult_Successful", api.resultSuccessful);

    if (!ok) {
        dlclose(handle);
        return false;
    }

    gApi = api;
    LOGI("Loaded Discord Social SDK from %s", path);
    return true;
}

}  // namespace

extern "C" {

JNIEXPORT jboolean JNICALL
Java_com_roshancodespace_discord_1social_1rpc_NativeBridge_nativeLoad(
    JNIEnv* env,
    jobject,
    jstring path
) {
    std::lock_guard<std::mutex> lock(gMutex);
    const std::string libPath = toStdString(env, path);
    const char* target = libPath.empty() ? "libdiscord_partner_sdk.so" : libPath.c_str();
    return loadLibraryLocked(target) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL
Java_com_roshancodespace_discord_1social_1rpc_NativeBridge_nativeIsLoaded(
    JNIEnv*,
    jobject
) {
    std::lock_guard<std::mutex> lock(gMutex);
    return gApi.handle != nullptr ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL
Java_com_roshancodespace_discord_1social_1rpc_NativeBridge_nativeInitialize(
    JNIEnv*,
    jobject,
    jlong applicationId
) {
    {
        std::lock_guard<std::mutex> lock(gMutex);
        if (!gApi.handle) return JNI_FALSE;
        if (gClientReady && gClient.opaque) {
            gApi.clientDrop(&gClient);
            gClient.opaque = nullptr;
            gClientReady = false;
        }
        gApi.clientInit(&gClient);
        gApi.clientSetApplicationId(&gClient, static_cast<uint64_t>(applicationId));
        gClientReady = true;
    }
    startCallbackPump();
    return JNI_TRUE;
}

JNIEXPORT jboolean JNICALL
Java_com_roshancodespace_discord_1social_1rpc_NativeBridge_nativeUpdateActivity(
    JNIEnv* env,
    jobject,
    jstring name,
    jint type,
    jint statusDisplayType,
    jstring details,
    jstring detailsUrl,
    jstring state,
    jstring stateUrl,
    jlong startSeconds,
    jlong endSeconds,
    jstring largeImage,
    jstring largeText,
    jstring largeUrl,
    jstring smallImage,
    jstring smallText,
    jstring smallUrl,
    jstring btn1Label,
    jstring btn1Url,
    jstring btn2Label,
    jstring btn2Url
) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (!gApi.handle || !gClientReady) return JNI_FALSE;

    Discord_Activity activity{};
    gApi.activityInit(&activity);
    gApi.activitySetType(&activity, static_cast<int32_t>(type));

    const std::string nameStr = toStdString(env, name);
    if (!nameStr.empty()) {
        gApi.activitySetName(&activity, toDiscordString(nameStr));
    }

    if (statusDisplayType >= 0) {
        int32_t displayVal = static_cast<int32_t>(statusDisplayType);
        gApi.activitySetStatusDisplayType(&activity, &displayVal);
    }

    const std::string detailsStr = toStdString(env, details);
    if (!detailsStr.empty()) {
        Discord_String ds = toDiscordString(detailsStr);
        gApi.activitySetDetails(&activity, &ds);
    }

    const std::string detailsUrlStr = toStdString(env, detailsUrl);
    if (!detailsUrlStr.empty()) {
        Discord_String ds = toDiscordString(detailsUrlStr);
        gApi.activitySetDetailsUrl(&activity, &ds);
    }

    const std::string stateStr = toStdString(env, state);
    if (!stateStr.empty()) {
        Discord_String ds = toDiscordString(stateStr);
        gApi.activitySetState(&activity, &ds);
    }

    const std::string stateUrlStr = toStdString(env, stateUrl);
    if (!stateUrlStr.empty()) {
        Discord_String ds = toDiscordString(stateUrlStr);
        gApi.activitySetStateUrl(&activity, &ds);
    }

    if (startSeconds > 0 || endSeconds > 0) {
        Discord_ActivityTimestamps timestamps{};
        gApi.timestampsInit(&timestamps);
        if (startSeconds > 0) {
            gApi.timestampsSetStart(&timestamps, static_cast<uint64_t>(startSeconds));
        }
        if (endSeconds > 0) {
            gApi.timestampsSetEnd(&timestamps, static_cast<uint64_t>(endSeconds));
        }
        gApi.activitySetTimestamps(&activity, &timestamps);
        gApi.timestampsDrop(&timestamps);
    }

    const std::string lgImg = toStdString(env, largeImage);
    const std::string lgTxt = toStdString(env, largeText);
    const std::string lgUrl = toStdString(env, largeUrl);
    const std::string smImg = toStdString(env, smallImage);
    const std::string smTxt = toStdString(env, smallText);
    const std::string smUrl = toStdString(env, smallUrl);

    if (!lgImg.empty() || !lgTxt.empty() || !lgUrl.empty() ||
        !smImg.empty() || !smTxt.empty() || !smUrl.empty()) {
        Discord_ActivityAssets assets{};
        gApi.assetsInit(&assets);
        if (!lgImg.empty()) {
            Discord_String ds = toDiscordString(lgImg);
            gApi.assetsSetLargeImage(&assets, &ds);
        }
        if (!lgTxt.empty()) {
            Discord_String ds = toDiscordString(lgTxt);
            gApi.assetsSetLargeText(&assets, &ds);
        }
        if (!lgUrl.empty()) {
            Discord_String ds = toDiscordString(lgUrl);
            gApi.assetsSetLargeUrl(&assets, &ds);
        }
        if (!smImg.empty()) {
            Discord_String ds = toDiscordString(smImg);
            gApi.assetsSetSmallImage(&assets, &ds);
        }
        if (!smTxt.empty()) {
            Discord_String ds = toDiscordString(smTxt);
            gApi.assetsSetSmallText(&assets, &ds);
        }
        if (!smUrl.empty()) {
            Discord_String ds = toDiscordString(smUrl);
            gApi.assetsSetSmallUrl(&assets, &ds);
        }
        gApi.activitySetAssets(&activity, &assets);
        gApi.assetsDrop(&assets);
    }

    const std::string b1l = toStdString(env, btn1Label);
    const std::string b1u = toStdString(env, btn1Url);
    if (!b1l.empty() && !b1u.empty()) {
        Discord_ActivityButton btn{};
        gApi.buttonInit(&btn);
        gApi.buttonSetLabel(&btn, toDiscordString(b1l));
        gApi.buttonSetUrl(&btn, toDiscordString(b1u));
        gApi.activityAddButton(&activity, &btn);
        gApi.buttonDrop(&btn);
    }

    const std::string b2l = toStdString(env, btn2Label);
    const std::string b2u = toStdString(env, btn2Url);
    if (!b2l.empty() && !b2u.empty()) {
        Discord_ActivityButton btn{};
        gApi.buttonInit(&btn);
        gApi.buttonSetLabel(&btn, toDiscordString(b2l));
        gApi.buttonSetUrl(&btn, toDiscordString(b2u));
        gApi.activityAddButton(&activity, &btn);
        gApi.buttonDrop(&btn);
    }

    gApi.clientUpdateRichPresence(&gClient, &activity, onUpdateRpcResult, nullptr, nullptr);
    gApi.activityDrop(&activity);
    return JNI_TRUE;
}

JNIEXPORT void JNICALL
Java_com_roshancodespace_discord_1social_1rpc_NativeBridge_nativeClearActivity(
    JNIEnv*,
    jobject
) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (!gApi.handle || !gClientReady) return;
    gApi.clientClearRichPresence(&gClient);
}

JNIEXPORT void JNICALL
Java_com_roshancodespace_discord_1social_1rpc_NativeBridge_nativeDispose(
    JNIEnv*,
    jobject
) {
    stopCallbackPump();
    std::lock_guard<std::mutex> lock(gMutex);
    if (gApi.handle && gClientReady && gClient.opaque) {
        gApi.clientDrop(&gClient);
        gClient.opaque = nullptr;
        gClientReady = false;
    }
}

}  // extern "C"
