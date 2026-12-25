package com.roshancodespace.discord_social_rpc

import android.app.Activity
import android.content.Context
import android.content.Intent
import android.content.pm.PackageManager
import android.os.Build
import android.os.Handler
import android.os.Looper
import io.flutter.embedding.engine.plugins.FlutterPlugin
import io.flutter.embedding.engine.plugins.activity.ActivityAware
import io.flutter.embedding.engine.plugins.activity.ActivityPluginBinding
import io.flutter.plugin.common.EventChannel
import io.flutter.plugin.common.MethodCall
import io.flutter.plugin.common.MethodChannel

class DiscordSocialRpcPlugin :
    FlutterPlugin,
    MethodChannel.MethodCallHandler,
    EventChannel.StreamHandler,
    ActivityAware {

    private companion object {
        const val OFFICIAL_DISCORD_PACKAGE = "com.discord"
        const val RPC_SERVICE_ACTION = "com.discord.socialsdk.rpc.IDiscordRpcService"
    }

    private lateinit var channel: MethodChannel
    private lateinit var statusChannel: EventChannel
    private lateinit var context: Context
    private lateinit var loader: RuntimeLoader
    private val mainHandler = Handler(Looper.getMainLooper())
    private var statusSink: EventChannel.EventSink? = null
    private var activity: Activity? = null

    private val statusListener = object : StatusListener {
        override fun onStatusChanged(status: Int) {
            mainHandler.post {
                statusSink?.success(status)
            }
        }
    }

    override fun onAttachedToEngine(binding: FlutterPlugin.FlutterPluginBinding) {
        context = binding.applicationContext
        loader = RuntimeLoader(context)
        channel = MethodChannel(binding.binaryMessenger, "com.roshancodespace/discord_social_rpc")
        channel.setMethodCallHandler(this)
        statusChannel = EventChannel(binding.binaryMessenger, "com.roshancodespace/discord_social_rpc/status")
        statusChannel.setStreamHandler(this)
    }

    override fun onDetachedFromEngine(binding: FlutterPlugin.FlutterPluginBinding) {
        channel.setMethodCallHandler(null)
        statusChannel.setStreamHandler(null)
        try {
            NativeBridge.nativeSetStatusListener(null)
            NativeBridge.nativeDispose()
        } catch (_: Throwable) {}
    }

    override fun onListen(arguments: Any?, events: EventChannel.EventSink?) {
        statusSink = events
        try {
            NativeBridge.nativeSetStatusListener(statusListener)
        } catch (_: Throwable) {}
    }

    override fun onCancel(arguments: Any?) {
        statusSink = null
        try {
            NativeBridge.nativeSetStatusListener(null)
        } catch (_: Throwable) {}
    }

    override fun onAttachedToActivity(binding: ActivityPluginBinding) {
        attachCurrentActivity(binding.activity)
    }

    override fun onDetachedFromActivityForConfigChanges() {
        activity = null
    }

    override fun onReattachedToActivityForConfigChanges(binding: ActivityPluginBinding) {
        attachCurrentActivity(binding.activity)
    }

    override fun onDetachedFromActivity() {
        activity = null
    }

    private fun attachCurrentActivity(next: Activity) {
        activity = next
        if (safeIsLoaded()) {
            loader.attachActivity(next)
            try {
                NativeBridge.nativeReapplyApplicationId()
            } catch (_: Throwable) {}
        }
    }

    override fun onMethodCall(call: MethodCall, result: MethodChannel.Result) {
        when (call.method) {
            "isDiscordAppInstalled" -> result.success(isAnyDiscordClientInstalled())
            "getRpcCapability" -> {
                val rpcPackages = queryRpcServicePackages()
                val officialRpcAvailable = rpcPackages.contains(OFFICIAL_DISCORD_PACKAGE)
                val ready = if (BuildConfig.HAS_BUNDLED_DISCORD_SDK && !safeIsLoaded()) {
                    loader.loadBundled()
                } else {
                    safeIsLoaded()
                }
                result.success(
                    mapOf(
                        "isDiscordInstalled" to (isDiscordInstalled() || rpcPackages.isNotEmpty()),
                        "isOfficialRpcAvailable" to officialRpcAvailable,
                        "rpcServicePackages" to rpcPackages,
                        "isBundled" to BuildConfig.HAS_BUNDLED_DISCORD_SDK,
                        "isNativeReady" to ready,
                    ),
                )
            }
            "isBundled" -> result.success(BuildConfig.HAS_BUNDLED_DISCORD_SDK)
            "isNativeReady" -> {
                val ready = if (BuildConfig.HAS_BUNDLED_DISCORD_SDK && !safeIsLoaded()) {
                    loader.loadBundled()
                } else {
                    safeIsLoaded()
                }
                result.success(ready)
            }
            "loadRuntime" -> {
                val dir = call.argument<String>("directoryPath")
                if (dir.isNullOrBlank()) {
                    result.success(false)
                    return
                }
                val loaded = loader.loadFromDirectory(dir)
                if (loaded) {
                    activity?.let { loader.attachActivity(it) }
                }
                result.success(loaded)
            }
            "initialize" -> {
                val appId = call.argument<String>("applicationId")?.toLongOrNull()
                if (appId == null) {
                    result.error("INVALID_APP_ID", "applicationId must be numeric", null)
                    return
                }
                val currentActivity = activity
                if (currentActivity != null) {
                    loader.attachActivity(currentActivity)
                }
                val ok = try {
                    NativeBridge.nativeInitialize(appId, currentActivity != null).also {
                        if (it && statusSink != null) {
                            NativeBridge.nativeSetStatusListener(statusListener)
                        }
                    }
                } catch (_: Throwable) {
                    false
                }
                result.success(ok)
            }
            "getDefaultPresenceScopes" -> {
                val scopes = try {
                    NativeBridge.nativeGetDefaultPresenceScopes()
                } catch (_: Throwable) {
                    "openid sdk.social_layer_presence"
                }
                result.success(scopes)
            }
            "authorize" -> handleAuthorize(call, result)
            "exchangeCode" -> handleExchangeCode(call, result)
            "refreshToken" -> handleRefreshToken(call, result)
            "updateTokenAndConnect" -> handleUpdateTokenAndConnect(call, result)
            "disconnect" -> {
                try {
                    NativeBridge.nativeDisconnect()
                } catch (_: Throwable) {}
                result.success(null)
            }
            "revokeToken" -> handleRevokeToken(call, result)
            "getStatus" -> {
                val status = try {
                    NativeBridge.nativeGetStatus()
                } catch (_: Throwable) {
                    0
                }
                result.success(status)
            }
            "getCurrentUser" -> {
                val parts = try {
                    NativeBridge.nativeGetCurrentUser()
                } catch (_: Throwable) {
                    null
                }
                if (parts == null || parts.size < 5) {
                    result.success(null)
                } else {
                    result.success(
                        mapOf(
                            "id" to (parts[0] ?: ""),
                            "username" to (parts[1] ?: ""),
                            "globalName" to parts[2],
                            "displayName" to (parts[3] ?: ""),
                            "avatarUrl" to parts[4],
                        ),
                    )
                }
            }
            "updateActivity" -> result.success(handleUpdateActivity(call))
            "clearActivity" -> {
                try {
                    NativeBridge.nativeClearActivity()
                } catch (_: Throwable) {}
                result.success(null)
            }
            "dispose" -> {
                try {
                    NativeBridge.nativeSetStatusListener(null)
                    NativeBridge.nativeDispose()
                } catch (_: Throwable) {}
                result.success(null)
            }
            else -> result.notImplemented()
        }
    }

    private fun handleAuthorize(call: MethodCall, result: MethodChannel.Result) {
        val appId = call.argument<String>("applicationId")?.toLongOrNull()
        if (appId == null) {
            result.error("INVALID_APP_ID", "applicationId must be numeric", null)
            return
        }
        activity?.let { loader.attachActivity(it) }
        val started = try {
            NativeBridge.nativeAuthorize(
                applicationId = appId,
                scopes = call.argument<String>("scopes"),
                customSchemeParam = call.argument<String>("customSchemeParam"),
                callback = object : AuthCallback {
                    override fun onSuccess(code: String, redirectUri: String, codeVerifier: String) {
                        mainHandler.post {
                            result.success(
                                mapOf(
                                    "code" to code,
                                    "redirectUri" to redirectUri,
                                    "codeVerifier" to codeVerifier,
                                ),
                            )
                        }
                    }

                    override fun onError(message: String) {
                        mainHandler.post { result.error("AUTH_FAILED", message, null) }
                    }
                },
            )
        } catch (t: Throwable) {
            result.error("AUTH_FAILED", t.message, null)
            return
        }
        if (!started) {
            result.error("SDK_UNAVAILABLE", "Discord OAuth API is unavailable", null)
        }
    }

    private fun handleExchangeCode(call: MethodCall, result: MethodChannel.Result) {
        val appId = call.argument<String>("applicationId")?.toLongOrNull()
        val code = call.argument<String>("code")
        val codeVerifier = call.argument<String>("codeVerifier")
        val redirectUri = call.argument<String>("redirectUri")
        if (appId == null || code.isNullOrEmpty() || codeVerifier.isNullOrEmpty() || redirectUri.isNullOrEmpty()) {
            result.error("INVALID_ARGS", "Missing token exchange parameters", null)
            return
        }
        val started = try {
            NativeBridge.nativeGetToken(appId, code, codeVerifier, redirectUri, tokenCallback(result))
        } catch (t: Throwable) {
            result.error("TOKEN_FAILED", t.message, null)
            return
        }
        if (!started) {
            result.error("SDK_UNAVAILABLE", "Discord token API is unavailable", null)
        }
    }

    private fun handleRefreshToken(call: MethodCall, result: MethodChannel.Result) {
        val appId = call.argument<String>("applicationId")?.toLongOrNull()
        val refreshToken = call.argument<String>("refreshToken")
        if (appId == null || refreshToken.isNullOrEmpty()) {
            result.error("INVALID_ARGS", "Missing refresh token parameters", null)
            return
        }
        val started = try {
            NativeBridge.nativeRefreshToken(appId, refreshToken, tokenCallback(result))
        } catch (t: Throwable) {
            result.error("REFRESH_FAILED", t.message, null)
            return
        }
        if (!started) {
            result.error("SDK_UNAVAILABLE", "Discord token refresh API is unavailable", null)
        }
    }

    private fun handleUpdateTokenAndConnect(call: MethodCall, result: MethodChannel.Result) {
        val accessToken = call.argument<String>("accessToken")
        val tokenType = (call.argument<Number>("tokenType") ?: 1).toInt()
        if (accessToken.isNullOrEmpty()) {
            result.error("INVALID_ARGS", "Missing access token", null)
            return
        }
        val started = try {
            NativeBridge.nativeUpdateTokenAndConnect(
                tokenType = tokenType,
                token = accessToken,
                callback = object : ResultCallback {
                    override fun onSuccess() {
                        mainHandler.post { result.success(true) }
                    }

                    override fun onError(message: String) {
                        mainHandler.post { result.error("CONNECT_FAILED", message, null) }
                    }
                },
            )
        } catch (t: Throwable) {
            result.error("CONNECT_FAILED", t.message, null)
            return
        }
        if (!started) {
            result.error("SDK_UNAVAILABLE", "Discord connect API is unavailable", null)
        }
    }

    private fun handleRevokeToken(call: MethodCall, result: MethodChannel.Result) {
        val appId = call.argument<String>("applicationId")?.toLongOrNull()
        val token = call.argument<String>("token")
        if (appId == null || token.isNullOrEmpty()) {
            result.success(null)
            return
        }
        val started = try {
            NativeBridge.nativeRevokeToken(
                applicationId = appId,
                token = token,
                callback = object : ResultCallback {
                    override fun onSuccess() {
                        mainHandler.post { result.success(null) }
                    }

                    override fun onError(message: String) {
                        mainHandler.post { result.error("REVOKE_FAILED", message, null) }
                    }
                },
            )
        } catch (_: Throwable) {
            result.success(null)
            return
        }
        if (!started) {
            result.success(null)
        }
    }

    private fun tokenCallback(result: MethodChannel.Result): TokenCallback =
        object : TokenCallback {
            override fun onSuccess(
                accessToken: String,
                refreshToken: String,
                tokenType: Int,
                expiresIn: Int,
                scopes: String,
            ) {
                mainHandler.post {
                    result.success(
                        mapOf(
                            "accessToken" to accessToken,
                            "refreshToken" to refreshToken,
                            "tokenType" to tokenType,
                            "expiresIn" to expiresIn,
                            "scopes" to scopes,
                        ),
                    )
                }
            }

            override fun onError(message: String) {
                mainHandler.post { result.error("TOKEN_FAILED", message, null) }
            }
        }

    private fun handleUpdateActivity(call: MethodCall): Boolean {
        val timestamps = call.argument<Map<String, Any?>>("timestamps")
        val assets = call.argument<Map<String, Any?>>("assets")
        val buttons = call.argument<List<Map<String, Any?>>>("buttons").orEmpty()
        val btn1 = buttons.getOrNull(0)
        val btn2 = buttons.getOrNull(1)

        return try {
            NativeBridge.nativeUpdateActivity(
                name = call.argument<String>("name"),
                type = (call.argument<Number>("type") ?: 0).toInt(),
                statusDisplayType = (call.argument<Number>("statusDisplayType") ?: -1).toInt(),
                details = call.argument<String>("details"),
                detailsUrl = call.argument<String>("detailsUrl"),
                state = call.argument<String>("state"),
                stateUrl = call.argument<String>("stateUrl"),
                startSeconds = (timestamps?.get("start") as? Number)?.toLong() ?: 0L,
                endSeconds = (timestamps?.get("end") as? Number)?.toLong() ?: 0L,
                largeImage = assets?.get("largeImage") as? String,
                largeText = assets?.get("largeText") as? String,
                largeUrl = assets?.get("largeUrl") as? String,
                smallImage = assets?.get("smallImage") as? String,
                smallText = assets?.get("smallText") as? String,
                smallUrl = assets?.get("smallUrl") as? String,
                btn1Label = btn1?.get("label") as? String,
                btn1Url = btn1?.get("url") as? String,
                btn2Label = btn2?.get("label") as? String,
                btn2Url = btn2?.get("url") as? String,
            )
        } catch (_: Throwable) {
            false
        }
    }

    private fun safeIsLoaded(): Boolean = try {
        NativeBridge.nativeIsLoaded()
    } catch (_: Throwable) {
        false
    }

    private fun isAnyDiscordClientInstalled(): Boolean =
        isDiscordInstalled() || queryRpcServicePackages().isNotEmpty()

    private fun queryRpcServicePackages(): List<String> = try {
        val intent = Intent(RPC_SERVICE_ACTION)
        val services = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            context.packageManager.queryIntentServices(
                intent,
                PackageManager.ResolveInfoFlags.of(0),
            )
        } else {
            @Suppress("DEPRECATION")
            context.packageManager.queryIntentServices(intent, 0)
        }
        services
            .mapNotNull { it.serviceInfo?.packageName }
            .distinct()
            .sorted()
    } catch (_: Throwable) {
        emptyList()
    }

    private fun isDiscordInstalled(): Boolean = try {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            context.packageManager.getPackageInfo(
                OFFICIAL_DISCORD_PACKAGE,
                PackageManager.PackageInfoFlags.of(0),
            )
        } else {
            @Suppress("DEPRECATION")
            context.packageManager.getPackageInfo(OFFICIAL_DISCORD_PACKAGE, 0)
        }
        true
    } catch (_: PackageManager.NameNotFoundException) {
        false
    }
}
