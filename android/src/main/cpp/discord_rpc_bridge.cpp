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

struct Discord_AuthorizationArgs {
    void* opaque;
};

struct Discord_AuthorizationCodeChallenge {
    void* opaque;
};

struct Discord_AuthorizationCodeVerifier {
    void* opaque;
};

struct Discord_UserHandle {
    void* opaque;
};

struct Discord_ClientResult;

using FreeFn = void (*)(void*);
using UpdateRpcCb = void (*)(Discord_ClientResult*, void*);
using AuthCb = void (*)(Discord_ClientResult*, Discord_String, Discord_String, void*);
using TokenCb = void (*)(Discord_ClientResult*, Discord_String, Discord_String, int32_t, int32_t, Discord_String, void*);
using ResultCb = void (*)(Discord_ClientResult*, void*);
using StatusCb = void (*)(int32_t, int32_t, int32_t, void*);
using LogCb = void (*)(Discord_String, int32_t, void*);

struct DiscordApi {
    void* handle = nullptr;

    void (*discordFree)(void*) = nullptr;
    void (*runCallbacks)() = nullptr;

    void (*clientInit)(Discord_Client*) = nullptr;
    void (*clientDrop)(Discord_Client*) = nullptr;
    void (*clientSetApplicationId)(Discord_Client*, uint64_t) = nullptr;
    void (*clientAddLogCallback)(Discord_Client*, LogCb, FreeFn, void*, int32_t) = nullptr;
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
    void (*resultError)(Discord_ClientResult*, Discord_String*) = nullptr;

    void (*getDefaultPresenceScopes)(Discord_String*) = nullptr;
    void (*createCodeVerifier)(Discord_Client*, Discord_AuthorizationCodeVerifier*) = nullptr;
    void (*verifierChallenge)(Discord_AuthorizationCodeVerifier*, Discord_AuthorizationCodeChallenge*) = nullptr;
    void (*verifierString)(Discord_AuthorizationCodeVerifier*, Discord_String*) = nullptr;
    void (*verifierDrop)(Discord_AuthorizationCodeVerifier*) = nullptr;
    void (*challengeDrop)(Discord_AuthorizationCodeChallenge*) = nullptr;

    void (*authArgsInit)(Discord_AuthorizationArgs*) = nullptr;
    void (*authArgsDrop)(Discord_AuthorizationArgs*) = nullptr;
    void (*authArgsSetClientId)(Discord_AuthorizationArgs*, uint64_t) = nullptr;
    void (*authArgsSetScopes)(Discord_AuthorizationArgs*, Discord_String) = nullptr;
    void (*authArgsSetCodeChallenge)(Discord_AuthorizationArgs*, Discord_AuthorizationCodeChallenge*) = nullptr;
    void (*authArgsSetCustomSchemeParam)(Discord_AuthorizationArgs*, Discord_String*) = nullptr;

    void (*clientAuthorize)(Discord_Client*, Discord_AuthorizationArgs*, AuthCb, FreeFn, void*) = nullptr;
    void (*clientGetToken)(Discord_Client*, uint64_t, Discord_String, Discord_String, Discord_String, TokenCb, FreeFn, void*) = nullptr;
    void (*clientRefreshToken)(Discord_Client*, uint64_t, Discord_String, TokenCb, FreeFn, void*) = nullptr;
    void (*clientUpdateToken)(Discord_Client*, int32_t, Discord_String, ResultCb, FreeFn, void*) = nullptr;
    void (*clientConnect)(Discord_Client*) = nullptr;
    void (*clientDisconnect)(Discord_Client*) = nullptr;
    void (*clientRevokeToken)(Discord_Client*, uint64_t, Discord_String, ResultCb, FreeFn, void*) = nullptr;
    int32_t (*clientGetStatus)(Discord_Client*) = nullptr;
    void (*clientSetStatusChangedCallback)(Discord_Client*, StatusCb, FreeFn, void*) = nullptr;

    bool (*clientGetCurrentUserV2)(Discord_Client*, Discord_UserHandle*) = nullptr;
    void (*userDrop)(Discord_UserHandle*) = nullptr;
    uint64_t (*userId)(Discord_UserHandle*) = nullptr;
    void (*userUsername)(Discord_UserHandle*, Discord_String*) = nullptr;
    bool (*userGlobalName)(Discord_UserHandle*, Discord_String*) = nullptr;
    void (*userDisplayName)(Discord_UserHandle*, Discord_String*) = nullptr;
    void (*userAvatarUrl)(Discord_UserHandle*, int32_t, int32_t, Discord_String*) = nullptr;
};

template <typename T>
bool loadSym(void* handle, const char* name, T& out, bool required = true) {
    out = reinterpret_cast<T>(dlsym(handle, name));
    if (!out && required) {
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

std::string fromDiscordString(Discord_String s) {
    std::string out;
    if (s.ptr && s.size > 0) {
        out.assign(reinterpret_cast<const char*>(s.ptr), s.size);
    }
    return out;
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
std::mutex gListenerMutex;
DiscordApi gApi;
Discord_Client gClient{};
bool gClientReady = false;
uint64_t gApplicationId = 0;
bool gNeedsAppIdBind = false;
JavaVM* gJvm = nullptr;
jobject gStatusListener = nullptr;
std::atomic<bool> gPumpRunning{false};
std::thread gPumpThread;

std::string takeOwnedString(Discord_String s) {
    std::string out = fromDiscordString(s);
    if (s.ptr && gApi.discordFree) {
        gApi.discordFree(s.ptr);
    }
    return out;
}

std::string readResultError(Discord_ClientResult* result) {
    if (!result || !gApi.resultError) return "Discord SDK error";
    Discord_String err{};
    gApi.resultError(result, &err);
    std::string msg = takeOwnedString(err);
    return msg.empty() ? "Discord SDK error" : msg;
}

JNIEnv* getEnv(bool& didAttach) {
    didAttach = false;
    if (!gJvm) return nullptr;
    JNIEnv* env = nullptr;
    if (gJvm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) == JNI_OK) {
        return env;
    }
#ifdef __ANDROID__
    if (gJvm->AttachCurrentThread(&env, nullptr) == JNI_OK) {
#else
    if (gJvm->AttachCurrentThread(reinterpret_cast<void**>(&env), nullptr) == JNI_OK) {
#endif
        didAttach = true;
        return env;
    }
    return nullptr;
}

void releaseEnv(bool didAttach) {
    if (didAttach && gJvm) {
        gJvm->DetachCurrentThread();
    }
}

struct CallbackRef {
    jobject obj = nullptr;
    std::string verifier;
};

void freeCallbackRef(void* ptr) {
    auto* ref = static_cast<CallbackRef*>(ptr);
    if (!ref) return;
    if (ref->obj) {
        bool didAttach = false;
        if (JNIEnv* env = getEnv(didAttach)) {
            env->DeleteGlobalRef(ref->obj);
            releaseEnv(didAttach);
        }
    }
    delete ref;
}

void onStatusChanged(int32_t status, int32_t, int32_t, void*) {
    bool didAttach = false;
    JNIEnv* env = nullptr;
    jobject listener = nullptr;
    {
        std::lock_guard<std::mutex> lock(gListenerMutex);
        if (!gStatusListener) return;
        env = getEnv(didAttach);
        if (!env) return;
        listener = env->NewLocalRef(gStatusListener);
    }
    if (!listener) {
        releaseEnv(didAttach);
        return;
    }
    jclass cls = env->GetObjectClass(listener);
    jmethodID method = env->GetMethodID(cls, "onStatusChanged", "(I)V");
    if (method) {
        env->CallVoidMethod(listener, method, static_cast<jint>(status));
    }
    env->DeleteLocalRef(cls);
    env->DeleteLocalRef(listener);
    releaseEnv(didAttach);
}

void onAuthorizeComplete(Discord_ClientResult* result, Discord_String code, Discord_String redirectUri, void* userData) {
    auto* ref = static_cast<CallbackRef*>(userData);
    if (!ref || !ref->obj) return;
    bool didAttach = false;
    JNIEnv* env = getEnv(didAttach);
    if (!env) return;

    jclass cls = env->GetObjectClass(ref->obj);
    if (gApi.resultSuccessful && result && gApi.resultSuccessful(result)) {
        jmethodID okMethod = env->GetMethodID(cls, "onSuccess", "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)V");
        if (okMethod) {
            jstring jCode = env->NewStringUTF(fromDiscordString(code).c_str());
            jstring jRedirect = env->NewStringUTF(fromDiscordString(redirectUri).c_str());
            jstring jVerifier = env->NewStringUTF(ref->verifier.c_str());
            env->CallVoidMethod(ref->obj, okMethod, jCode, jRedirect, jVerifier);
            env->DeleteLocalRef(jCode);
            env->DeleteLocalRef(jRedirect);
            env->DeleteLocalRef(jVerifier);
        }
    } else {
        jmethodID errMethod = env->GetMethodID(cls, "onError", "(Ljava/lang/String;)V");
        if (errMethod) {
            jstring jErr = env->NewStringUTF(readResultError(result).c_str());
            env->CallVoidMethod(ref->obj, errMethod, jErr);
            env->DeleteLocalRef(jErr);
        }
    }
    env->DeleteLocalRef(cls);
    releaseEnv(didAttach);
}

void onTokenComplete(
    Discord_ClientResult* result,
    Discord_String accessToken,
    Discord_String refreshToken,
    int32_t tokenType,
    int32_t expiresIn,
    Discord_String scopes,
    void* userData
) {
    auto* ref = static_cast<CallbackRef*>(userData);
    if (!ref || !ref->obj) return;
    bool didAttach = false;
    JNIEnv* env = getEnv(didAttach);
    if (!env) return;

    jclass cls = env->GetObjectClass(ref->obj);
    if (gApi.resultSuccessful && result && gApi.resultSuccessful(result)) {
        jmethodID okMethod = env->GetMethodID(cls, "onSuccess", "(Ljava/lang/String;Ljava/lang/String;IILjava/lang/String;)V");
        if (okMethod) {
            jstring jAccess = env->NewStringUTF(fromDiscordString(accessToken).c_str());
            jstring jRefresh = env->NewStringUTF(fromDiscordString(refreshToken).c_str());
            jstring jScopes = env->NewStringUTF(fromDiscordString(scopes).c_str());
            env->CallVoidMethod(ref->obj, okMethod, jAccess, jRefresh, tokenType, expiresIn, jScopes);
            env->DeleteLocalRef(jAccess);
            env->DeleteLocalRef(jRefresh);
            env->DeleteLocalRef(jScopes);
        }
    } else {
        jmethodID errMethod = env->GetMethodID(cls, "onError", "(Ljava/lang/String;)V");
        if (errMethod) {
            jstring jErr = env->NewStringUTF(readResultError(result).c_str());
            env->CallVoidMethod(ref->obj, errMethod, jErr);
            env->DeleteLocalRef(jErr);
        }
    }
    env->DeleteLocalRef(cls);
    releaseEnv(didAttach);
}

void onResultComplete(Discord_ClientResult* result, void* userData) {
    auto* ref = static_cast<CallbackRef*>(userData);
    if (!ref || !ref->obj) return;
    bool didAttach = false;
    JNIEnv* env = getEnv(didAttach);
    if (!env) return;

    jclass cls = env->GetObjectClass(ref->obj);
    if (gApi.resultSuccessful && result && gApi.resultSuccessful(result)) {
        jmethodID okMethod = env->GetMethodID(cls, "onSuccess", "()V");
        if (okMethod) {
            env->CallVoidMethod(ref->obj, okMethod);
        }
    } else {
        jmethodID errMethod = env->GetMethodID(cls, "onError", "(Ljava/lang/String;)V");
        if (errMethod) {
            jstring jErr = env->NewStringUTF(readResultError(result).c_str());
            env->CallVoidMethod(ref->obj, errMethod, jErr);
            env->DeleteLocalRef(jErr);
        }
    }
    env->DeleteLocalRef(cls);
    releaseEnv(didAttach);
}

void onUpdateTokenAndConnectComplete(Discord_ClientResult* result, void* userData) {
    if (gApi.resultSuccessful && result && gApi.resultSuccessful(result) && gApi.clientConnect && gClientReady) {
        gApi.clientConnect(&gClient);
    }
    onResultComplete(result, userData);
}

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
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    });
}

void stopCallbackPump() {
    if (!gPumpRunning.exchange(false)) return;
    if (gPumpThread.joinable()) {
        gPumpThread.join();
    }
}

void onSdkLog(Discord_String message, int32_t severity, void*) {
    const std::string text = fromDiscordString(message);
    if (text.empty()) return;
    int prio = ANDROID_LOG_INFO;
    if (severity == 3) {
        prio = ANDROID_LOG_WARN;
    } else if (severity >= 4) {
        prio = ANDROID_LOG_ERROR;
    } else if (severity <= 1) {
        prio = ANDROID_LOG_DEBUG;
    }
    __android_log_print(prio, LOG_TAG, "%s", text.c_str());
}

void onUpdateRpcResult(Discord_ClientResult* result, void*) {
    if (gApi.resultSuccessful && result && !gApi.resultSuccessful(result)) {
        const std::string err = readResultError(result);
        LOGE("UpdateRichPresence failed: %s", err.c_str());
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
    loadSym(handle, "Discord_Free", api.discordFree, false);
    ok &= loadSym(handle, "Discord_RunCallbacks", api.runCallbacks);
    ok &= loadSym(handle, "Discord_Client_Init", api.clientInit);
    ok &= loadSym(handle, "Discord_Client_Drop", api.clientDrop);
    ok &= loadSym(handle, "Discord_Client_SetApplicationId", api.clientSetApplicationId);
    loadSym(handle, "Discord_Client_AddLogCallback", api.clientAddLogCallback, false);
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

    loadSym(handle, "Discord_ClientResult_Successful", api.resultSuccessful, false);
    loadSym(handle, "Discord_ClientResult_Error", api.resultError, false);

    loadSym(handle, "Discord_Client_GetDefaultPresenceScopes", api.getDefaultPresenceScopes, false);
    loadSym(handle, "Discord_Client_CreateAuthorizationCodeVerifier", api.createCodeVerifier, false);
    loadSym(handle, "Discord_AuthorizationCodeVerifier_Challenge", api.verifierChallenge, false);
    loadSym(handle, "Discord_AuthorizationCodeVerifier_Verifier", api.verifierString, false);
    loadSym(handle, "Discord_AuthorizationCodeVerifier_Drop", api.verifierDrop, false);
    loadSym(handle, "Discord_AuthorizationCodeChallenge_Drop", api.challengeDrop, false);

    loadSym(handle, "Discord_AuthorizationArgs_Init", api.authArgsInit, false);
    loadSym(handle, "Discord_AuthorizationArgs_Drop", api.authArgsDrop, false);
    loadSym(handle, "Discord_AuthorizationArgs_SetClientId", api.authArgsSetClientId, false);
    loadSym(handle, "Discord_AuthorizationArgs_SetScopes", api.authArgsSetScopes, false);
    loadSym(handle, "Discord_AuthorizationArgs_SetCodeChallenge", api.authArgsSetCodeChallenge, false);
    loadSym(handle, "Discord_AuthorizationArgs_SetCustomSchemeParam", api.authArgsSetCustomSchemeParam, false);

    loadSym(handle, "Discord_Client_Authorize", api.clientAuthorize, false);
    loadSym(handle, "Discord_Client_GetToken", api.clientGetToken, false);
    loadSym(handle, "Discord_Client_RefreshToken", api.clientRefreshToken, false);
    loadSym(handle, "Discord_Client_UpdateToken", api.clientUpdateToken, false);
    loadSym(handle, "Discord_Client_Connect", api.clientConnect, false);
    loadSym(handle, "Discord_Client_Disconnect", api.clientDisconnect, false);
    loadSym(handle, "Discord_Client_RevokeToken", api.clientRevokeToken, false);
    loadSym(handle, "Discord_Client_GetStatus", api.clientGetStatus, false);
    loadSym(handle, "Discord_Client_SetStatusChangedCallback", api.clientSetStatusChangedCallback, false);

    loadSym(handle, "Discord_Client_GetCurrentUserV2", api.clientGetCurrentUserV2, false);
    loadSym(handle, "Discord_UserHandle_Drop", api.userDrop, false);
    loadSym(handle, "Discord_UserHandle_Id", api.userId, false);
    loadSym(handle, "Discord_UserHandle_Username", api.userUsername, false);
    loadSym(handle, "Discord_UserHandle_GlobalName", api.userGlobalName, false);
    loadSym(handle, "Discord_UserHandle_DisplayName", api.userDisplayName, false);
    loadSym(handle, "Discord_UserHandle_AvatarUrl", api.userAvatarUrl, false);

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

JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void*) {
    gJvm = vm;
    return JNI_VERSION_1_6;
}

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

JNIEXPORT void JNICALL
Java_com_roshancodespace_discord_1social_1rpc_NativeBridge_nativeSetStatusListener(
    JNIEnv* env,
    jobject,
    jobject listener
) {
    {
        std::lock_guard<std::mutex> listenerLock(gListenerMutex);
        if (gStatusListener) {
            env->DeleteGlobalRef(gStatusListener);
            gStatusListener = nullptr;
        }
        if (listener) {
            gStatusListener = env->NewGlobalRef(listener);
        }
    }
    std::lock_guard<std::mutex> lock(gMutex);
    if (gApi.handle && gClientReady && gApi.clientSetStatusChangedCallback) {
        gApi.clientSetStatusChangedCallback(&gClient, onStatusChanged, nullptr, nullptr);
    }
}

JNIEXPORT jboolean JNICALL
Java_com_roshancodespace_discord_1social_1rpc_NativeBridge_nativeInitialize(
    JNIEnv*,
    jobject,
    jlong applicationId,
    jboolean hasActivity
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
        if (gApi.clientAddLogCallback) {
            gApi.clientAddLogCallback(&gClient, onSdkLog, nullptr, nullptr, 2);
        }
        gApplicationId = static_cast<uint64_t>(applicationId);
        gNeedsAppIdBind = (hasActivity != JNI_TRUE);
        gApi.clientSetApplicationId(&gClient, gApplicationId);
        if (gApi.clientSetStatusChangedCallback) {
            gApi.clientSetStatusChangedCallback(&gClient, onStatusChanged, nullptr, nullptr);
        }
        gClientReady = true;
    }
    startCallbackPump();
    return JNI_TRUE;
}

JNIEXPORT void JNICALL
Java_com_roshancodespace_discord_1social_1rpc_NativeBridge_nativeReapplyApplicationId(
    JNIEnv*,
    jobject
) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (!gApi.handle || !gClientReady || !gNeedsAppIdBind || gApplicationId == 0) {
        return;
    }
    gNeedsAppIdBind = false;
    gApi.clientSetApplicationId(&gClient, gApplicationId);
}

JNIEXPORT jstring JNICALL
Java_com_roshancodespace_discord_1social_1rpc_NativeBridge_nativeGetDefaultPresenceScopes(
    JNIEnv* env,
    jobject
) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (!gApi.getDefaultPresenceScopes) {
        return env->NewStringUTF("openid sdk.social_layer_presence");
    }
    Discord_String ds{};
    gApi.getDefaultPresenceScopes(&ds);
    return env->NewStringUTF(takeOwnedString(ds).c_str());
}

JNIEXPORT jboolean JNICALL
Java_com_roshancodespace_discord_1social_1rpc_NativeBridge_nativeAuthorize(
    JNIEnv* env,
    jobject,
    jlong applicationId,
    jstring scopes,
    jstring customSchemeParam,
    jobject callback
) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (!gApi.handle || !gClientReady || !gApi.clientAuthorize || !gApi.createCodeVerifier ||
        !gApi.verifierChallenge || !gApi.verifierString || !gApi.authArgsInit ||
        !gApi.authArgsSetClientId || !gApi.authArgsSetScopes || !gApi.authArgsSetCodeChallenge) {
        return JNI_FALSE;
    }

    Discord_AuthorizationCodeVerifier verifier{};
    gApi.createCodeVerifier(&gClient, &verifier);

    Discord_String verifierStr{};
    gApi.verifierString(&verifier, &verifierStr);
    std::string verifierValue = takeOwnedString(verifierStr);

    Discord_AuthorizationCodeChallenge challenge{};
    gApi.verifierChallenge(&verifier, &challenge);

    std::string scopeValue = toStdString(env, scopes);
    if (scopeValue.empty() && gApi.getDefaultPresenceScopes) {
        Discord_String ds{};
        gApi.getDefaultPresenceScopes(&ds);
        scopeValue = takeOwnedString(ds);
    }

    Discord_AuthorizationArgs args{};
    gApi.authArgsInit(&args);
    gApi.authArgsSetClientId(&args, static_cast<uint64_t>(applicationId));
    gApi.authArgsSetScopes(&args, toDiscordString(scopeValue));
    gApi.authArgsSetCodeChallenge(&args, &challenge);

    const std::string schemeParam = toStdString(env, customSchemeParam);
    if (!schemeParam.empty() && gApi.authArgsSetCustomSchemeParam) {
        Discord_String ds = toDiscordString(schemeParam);
        gApi.authArgsSetCustomSchemeParam(&args, &ds);
    }

    auto* ref = new CallbackRef{env->NewGlobalRef(callback), verifierValue};
    gApi.clientAuthorize(&gClient, &args, onAuthorizeComplete, freeCallbackRef, ref);

    gApi.authArgsDrop(&args);
    gApi.challengeDrop(&challenge);
    gApi.verifierDrop(&verifier);
    return JNI_TRUE;
}

JNIEXPORT jboolean JNICALL
Java_com_roshancodespace_discord_1social_1rpc_NativeBridge_nativeGetToken(
    JNIEnv* env,
    jobject,
    jlong applicationId,
    jstring code,
    jstring codeVerifier,
    jstring redirectUri,
    jobject callback
) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (!gApi.handle || !gClientReady || !gApi.clientGetToken) return JNI_FALSE;

    const std::string codeStr = toStdString(env, code);
    const std::string verifierStr = toStdString(env, codeVerifier);
    const std::string redirectStr = toStdString(env, redirectUri);

    auto* ref = new CallbackRef{env->NewGlobalRef(callback), {}};
    gApi.clientGetToken(
        &gClient,
        static_cast<uint64_t>(applicationId),
        toDiscordString(codeStr),
        toDiscordString(verifierStr),
        toDiscordString(redirectStr),
        onTokenComplete,
        freeCallbackRef,
        ref
    );
    return JNI_TRUE;
}

JNIEXPORT jboolean JNICALL
Java_com_roshancodespace_discord_1social_1rpc_NativeBridge_nativeRefreshToken(
    JNIEnv* env,
    jobject,
    jlong applicationId,
    jstring refreshToken,
    jobject callback
) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (!gApi.handle || !gClientReady || !gApi.clientRefreshToken) return JNI_FALSE;

    const std::string tokenStr = toStdString(env, refreshToken);
    auto* ref = new CallbackRef{env->NewGlobalRef(callback), {}};
    gApi.clientRefreshToken(
        &gClient,
        static_cast<uint64_t>(applicationId),
        toDiscordString(tokenStr),
        onTokenComplete,
        freeCallbackRef,
        ref
    );
    return JNI_TRUE;
}

JNIEXPORT jboolean JNICALL
Java_com_roshancodespace_discord_1social_1rpc_NativeBridge_nativeUpdateTokenAndConnect(
    JNIEnv* env,
    jobject,
    jint tokenType,
    jstring token,
    jobject callback
) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (!gApi.handle || !gClientReady || !gApi.clientUpdateToken) return JNI_FALSE;

    const std::string tokenStr = toStdString(env, token);
    auto* ref = new CallbackRef{env->NewGlobalRef(callback), {}};
    gApi.clientUpdateToken(
        &gClient,
        static_cast<int32_t>(tokenType),
        toDiscordString(tokenStr),
        onUpdateTokenAndConnectComplete,
        freeCallbackRef,
        ref
    );
    return JNI_TRUE;
}

JNIEXPORT void JNICALL
Java_com_roshancodespace_discord_1social_1rpc_NativeBridge_nativeDisconnect(
    JNIEnv*,
    jobject
) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (!gApi.handle || !gClientReady || !gApi.clientDisconnect) return;
    gApi.clientDisconnect(&gClient);
}

JNIEXPORT jboolean JNICALL
Java_com_roshancodespace_discord_1social_1rpc_NativeBridge_nativeRevokeToken(
    JNIEnv* env,
    jobject,
    jlong applicationId,
    jstring token,
    jobject callback
) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (!gApi.handle || !gClientReady || !gApi.clientRevokeToken) return JNI_FALSE;

    const std::string tokenStr = toStdString(env, token);
    auto* ref = new CallbackRef{env->NewGlobalRef(callback), {}};
    gApi.clientRevokeToken(
        &gClient,
        static_cast<uint64_t>(applicationId),
        toDiscordString(tokenStr),
        onResultComplete,
        freeCallbackRef,
        ref
    );
    return JNI_TRUE;
}

JNIEXPORT jint JNICALL
Java_com_roshancodespace_discord_1social_1rpc_NativeBridge_nativeGetStatus(
    JNIEnv*,
    jobject
) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (!gApi.handle || !gClientReady || !gApi.clientGetStatus) return 0;
    return static_cast<jint>(gApi.clientGetStatus(&gClient));
}

JNIEXPORT jobjectArray JNICALL
Java_com_roshancodespace_discord_1social_1rpc_NativeBridge_nativeGetCurrentUser(
    JNIEnv* env,
    jobject
) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (!gApi.handle || !gClientReady || !gApi.clientGetCurrentUserV2 || !gApi.userDrop) {
        return nullptr;
    }

    Discord_UserHandle user{};
    if (!gApi.clientGetCurrentUserV2(&gClient, &user)) {
        return nullptr;
    }

    const std::string idStr = gApi.userId ? std::to_string(gApi.userId(&user)) : "";

    std::string username;
    if (gApi.userUsername) {
        Discord_String ds{};
        gApi.userUsername(&user, &ds);
        username = takeOwnedString(ds);
    }

    std::string globalName;
    if (gApi.userGlobalName) {
        Discord_String ds{};
        if (gApi.userGlobalName(&user, &ds)) {
            globalName = takeOwnedString(ds);
        }
    }

    std::string displayName;
    if (gApi.userDisplayName) {
        Discord_String ds{};
        gApi.userDisplayName(&user, &ds);
        displayName = takeOwnedString(ds);
    }

    std::string avatarUrl;
    if (gApi.userAvatarUrl) {
        Discord_String ds{};
        gApi.userAvatarUrl(&user, 2, 2, &ds);
        avatarUrl = takeOwnedString(ds);
    }

    gApi.userDrop(&user);

    jclass stringClass = env->FindClass("java/lang/String");
    jobjectArray result = env->NewObjectArray(5, stringClass, nullptr);
    env->SetObjectArrayElement(result, 0, env->NewStringUTF(idStr.c_str()));
    env->SetObjectArrayElement(result, 1, env->NewStringUTF(username.c_str()));
    env->SetObjectArrayElement(result, 2, globalName.empty() ? nullptr : env->NewStringUTF(globalName.c_str()));
    env->SetObjectArrayElement(result, 3, env->NewStringUTF(displayName.c_str()));
    env->SetObjectArrayElement(result, 4, avatarUrl.empty() ? nullptr : env->NewStringUTF(avatarUrl.c_str()));
    return result;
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
    gApplicationId = 0;
    gNeedsAppIdBind = false;
}

}  // extern "C"
