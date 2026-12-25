package com.roshancodespace.discord_social_rpc

import android.app.Activity
import android.content.Context
import android.content.pm.PackageManager
import android.os.Build
import io.flutter.embedding.engine.plugins.FlutterPlugin
import io.flutter.embedding.engine.plugins.activity.ActivityAware
import io.flutter.embedding.engine.plugins.activity.ActivityPluginBinding
import io.flutter.plugin.common.MethodCall
import io.flutter.plugin.common.MethodChannel

class DiscordSocialRpcPlugin : FlutterPlugin, MethodChannel.MethodCallHandler, ActivityAware {
    private lateinit var channel: MethodChannel
    private lateinit var context: Context
    private lateinit var loader: RuntimeLoader
    private var activity: Activity? = null

    override fun onAttachedToEngine(binding: FlutterPlugin.FlutterPluginBinding) {
        context = binding.applicationContext
        loader = RuntimeLoader(context)
        channel = MethodChannel(binding.binaryMessenger, "com.roshancodespace/discord_social_rpc")
        channel.setMethodCallHandler(this)
    }

    override fun onDetachedFromEngine(binding: FlutterPlugin.FlutterPluginBinding) {
        channel.setMethodCallHandler(null)
        try {
            NativeBridge.nativeDispose()
        } catch (_: Throwable) {}
    }

    override fun onAttachedToActivity(binding: ActivityPluginBinding) {
        activity = binding.activity
    }

    override fun onDetachedFromActivityForConfigChanges() {
        activity = null
    }

    override fun onReattachedToActivityForConfigChanges(binding: ActivityPluginBinding) {
        activity = binding.activity
    }

    override fun onDetachedFromActivity() {
        activity = null
    }

    override fun onMethodCall(call: MethodCall, result: MethodChannel.Result) {
        when (call.method) {
            "isDiscordAppInstalled" -> result.success(isDiscordInstalled())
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
                val rawId = call.argument<String>("applicationId")
                val appId = rawId?.toLongOrNull()
                if (appId == null) {
                    result.error("INVALID_APP_ID", "applicationId must be numeric", null)
                    return
                }
                activity?.let { loader.attachActivity(it) }
                val ok = try {
                    NativeBridge.nativeInitialize(appId)
                } catch (_: Throwable) {
                    false
                }
                result.success(ok)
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
                    NativeBridge.nativeDispose()
                } catch (_: Throwable) {}
                result.success(null)
            }
            else -> result.notImplemented()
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

    private fun isDiscordInstalled(): Boolean = try {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            context.packageManager.getPackageInfo(
                "com.discord",
                PackageManager.PackageInfoFlags.of(0),
            )
        } else {
            @Suppress("DEPRECATION")
            context.packageManager.getPackageInfo("com.discord", 0)
        }
        true
    } catch (_: PackageManager.NameNotFoundException) {
        false
    }
}
