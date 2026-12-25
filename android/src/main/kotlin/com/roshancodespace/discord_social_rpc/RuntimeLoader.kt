package com.roshancodespace.discord_social_rpc

import android.app.Activity
import android.content.Context
import android.system.Os
import dalvik.system.DexClassLoader
import java.io.File

internal interface AuthCallback {
    fun onSuccess(code: String, redirectUri: String, codeVerifier: String)
    fun onError(message: String)
}

internal interface TokenCallback {
    fun onSuccess(
        accessToken: String,
        refreshToken: String,
        tokenType: Int,
        expiresIn: Int,
        scopes: String,
    )
    fun onError(message: String)
}

internal interface ResultCallback {
    fun onSuccess()
    fun onError(message: String)
}

internal interface StatusListener {
    fun onStatusChanged(status: Int)
}

internal object NativeBridge {
    init {
        System.loadLibrary("discord_social_rpc_bridge")
    }

    external fun nativeLoad(path: String?): Boolean
    external fun nativeIsLoaded(): Boolean
    external fun nativeSetStatusListener(listener: StatusListener?)
    external fun nativeInitialize(applicationId: Long, hasActivity: Boolean): Boolean
    external fun nativeReapplyApplicationId()
    external fun nativeGetDefaultPresenceScopes(): String
    external fun nativeAuthorize(
        applicationId: Long,
        scopes: String?,
        customSchemeParam: String?,
        callback: AuthCallback,
    ): Boolean
    external fun nativeGetToken(
        applicationId: Long,
        code: String,
        codeVerifier: String,
        redirectUri: String,
        callback: TokenCallback,
    ): Boolean
    external fun nativeRefreshToken(
        applicationId: Long,
        refreshToken: String,
        callback: TokenCallback,
    ): Boolean
    external fun nativeUpdateTokenAndConnect(
        tokenType: Int,
        token: String,
        callback: ResultCallback,
    ): Boolean
    external fun nativeDisconnect()
    external fun nativeRevokeToken(
        applicationId: Long,
        token: String,
        callback: ResultCallback,
    ): Boolean
    external fun nativeGetStatus(): Int
    external fun nativeGetCurrentUser(): Array<String?>?
    external fun nativeUpdateActivity(
        name: String?,
        type: Int,
        statusDisplayType: Int,
        details: String?,
        detailsUrl: String?,
        state: String?,
        stateUrl: String?,
        startSeconds: Long,
        endSeconds: Long,
        largeImage: String?,
        largeText: String?,
        largeUrl: String?,
        smallImage: String?,
        smallText: String?,
        smallUrl: String?,
        btn1Label: String?,
        btn1Url: String?,
        btn2Label: String?,
        btn2Url: String?,
    ): Boolean
    external fun nativeClearActivity()
    external fun nativeDispose()
}

internal class RuntimeLoader(private val context: Context) {
    private var dexClassLoader: DexClassLoader? = null

    fun loadFromDirectory(directoryPath: String): Boolean {
        val dir = File(directoryPath).canonicalFile
        val appPrivateRoot = context.filesDir.canonicalFile
        val noBackupRoot = context.noBackupFilesDir.canonicalFile

        val insidePrivateDir = dir.path.startsWith(appPrivateRoot.path) ||
            dir.path.startsWith(noBackupRoot.path)
        if (!insidePrivateDir || !dir.isDirectory) return false

        val dexFile = File(dir, "classes.dex")
        if (dexFile.isFile) {
            markReadOnly(dexFile)
            dexClassLoader = DexClassLoader(
                dexFile.absolutePath,
                context.codeCacheDir.absolutePath,
                dir.absolutePath,
                context.classLoader,
            )
        }

        val soFile = File(dir, "libdiscord_partner_sdk.so")
        if (!soFile.isFile) return false
        markReadOnly(soFile)

        return try {
            System.load(soFile.absolutePath)
            NativeBridge.nativeLoad(soFile.absolutePath)
        } catch (_: Throwable) {
            false
        }
    }

    fun loadBundled(): Boolean = try {
        NativeBridge.nativeLoad(null)
    } catch (_: Throwable) {
        false
    }

    fun attachActivity(activity: Activity) {
        val className = "com.discord.socialsdk.DiscordSocialSdkInit"
        val sdkInit = loadDiscordClass(className) ?: return
        try {
            sdkInit.getMethod("setEngineActivity", Activity::class.java).invoke(null, activity)
        } catch (_: Throwable) {}
    }

    private fun loadDiscordClass(name: String): Class<*>? {
        return try {
            Class.forName(name, true, context.classLoader)
        } catch (_: Throwable) {
            try {
                dexClassLoader?.loadClass(name)
            } catch (_: Throwable) {
                null
            }
        }
    }

    private fun markReadOnly(file: File) {
        try {
            Os.chmod(file.absolutePath, 0b100_000_000)
        } catch (_: Throwable) {
            file.setReadOnly()
        }
    }
}
