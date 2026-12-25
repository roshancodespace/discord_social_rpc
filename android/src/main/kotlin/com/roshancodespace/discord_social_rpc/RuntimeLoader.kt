package com.roshancodespace.discord_social_rpc

import android.app.Activity
import android.content.Context
import android.system.Os
import dalvik.system.DexClassLoader
import java.io.File

internal object NativeBridge {
    init {
        System.loadLibrary("discord_social_rpc_bridge")
    }

    external fun nativeLoad(path: String?): Boolean
    external fun nativeIsLoaded(): Boolean
    external fun nativeInitialize(applicationId: Long): Boolean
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

        // Android 14+ rejects dynamically loaded code outside app-private storage.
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
        } catch (_: Throwable) {
            // Fall back to direct ContextUtils init when present.
        }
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
            Os.chmod(file.absolutePath, 0b100_000_000) // 0400 owner-read only
        } catch (_: Throwable) {
            file.setReadOnly()
        }
    }
}
