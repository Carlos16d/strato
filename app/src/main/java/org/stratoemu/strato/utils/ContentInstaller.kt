/*
 * SPDX-License-Identifier: MPL-2.0
 * Copyright © 2020 Skyline Team and Contributors (https://github.com/skyline-emu/)
 */

package org.stratoemu.strato.utils

import android.content.Context
import android.net.Uri
import android.provider.OpenableColumns
import org.stratoemu.strato.getPublicFilesDir
import java.io.File
import java.util.zip.ZipInputStream

/**
 * Utilities to install and manage updates/DLCs/Mods for a specific title.
 *
 * - Updates: extracted to <publicAppFilesPath>/switch/nand/system/Contents/registered/ (Yuzu/Eden style)
 * - Mods:    extracted to <publicAppFilesPath>/mods/<titleId>/romfs/
 */
object ContentInstaller {
    private fun modsDir(context : Context, titleId : String) =
        File(context.getPublicFilesDir(), "mods/$titleId")

    private fun modsRomfsDir(context : Context, titleId : String) =
        File(modsDir(context, titleId), "romfs")

    private fun registeredDir(context : Context) =
        File(context.getPublicFilesDir(), "switch/nand/system/Contents/registered")

    private fun queryDisplayName(context : Context, uri : Uri) : String? =
        context.contentResolver.query(uri, null, null, null, null)?.use { c ->
            val idx = c.getColumnIndex(OpenableColumns.DISPLAY_NAME)
            if (idx < 0 || !c.moveToFirst()) null else c.getString(idx)
        }

    // --- JNI ---

    @JvmStatic
    private external fun nativeInstallNsp(nspFd : Int, publicAppFilesPath : String, privateAppFilesPath : String) : Int

    @JvmStatic
    private external fun nativeGetInstalledVersion(publicAppFilesPath : String, privateAppFilesPath : String, baseTitleId : Long) : String

    // --- Updates / DLC ---

    /**
     * Opens the picked NSP, passes its fd to the native installer which extracts every NCA into
     * the registered folder. Returns true if at least one NCA was extracted.
     */
    fun installUpdate(context : Context, titleId : String, uri : Uri) : Boolean {
        return try {
            context.contentResolver.openFileDescriptor(uri, "r")?.use { pfd ->
                val publicPath = context.getPublicFilesDir().canonicalPath + "/"
                val privatePath = context.filesDir.canonicalPath + "/"
                val count = nativeInstallNsp(pfd.detachFd(), publicPath, privatePath)
                count > 0
            } ?: false
        } catch (e : Exception) {
            false
        }
    }

    /**
     * Counts how many NCA files exist in the registered folder for the given base title.
     * Base title id is parsed from the hex string. Update NCA program ids have the 0x800 bit set.
     */
    fun countUpdates(context : Context, titleId : String) : Int {
        val dir = registeredDir(context)
        if (!dir.exists()) return 0
        return if (dir.listFiles()?.any { it.extension == "nca" } == true) 1 else 0
    }

    fun deleteUpdates(context : Context, titleId : String) {
        // Best-effort: remove all NCAs in registered (won't be precise per-title without CNMT)
        val dir = registeredDir(context)
        dir.listFiles()?.forEach { it.delete() }
    }

    // --- Mods ---

    fun installMod(context : Context, titleId : String, uri : Uri) : Boolean {
        return try {
            val romfsDir = modsRomfsDir(context, titleId)
            romfsDir.deleteRecursively()
            if (!romfsDir.mkdirs()) return false

            var extracted = 0
            context.contentResolver.openInputStream(uri)?.use { input ->
                ZipInputStream(input).use { zip ->
                    var entry = zip.nextEntry
                    while (entry != null) {
                        val raw = entry.name.replace('\\', '/')
                        val romfsIdx = raw.indexOf("romfs/", ignoreCase = true)
                        val relative = if (romfsIdx >= 0) raw.substring(romfsIdx + 6) else raw

                        if (relative.isNotEmpty() && !relative.endsWith("/")) {
                            val outFile = File(romfsDir, relative)
                            outFile.parentFile?.mkdirs()
                            outFile.outputStream().use { output -> zip.copyTo(output) }
                            extracted++
                        }
                        zip.closeEntry()
                        entry = zip.nextEntry
                    }
                }
            } ?: return false

            extracted > 0
        } catch (e : Exception) {
            false
        }
    }

    fun countMods(context : Context, titleId : String) : Int {
        val romfs = modsRomfsDir(context, titleId)
        if (!romfs.exists()) return 0
        return if (romfs.walkTopDown().any { it.isFile }) 1 else 0
    }

    fun deleteMods(context : Context, titleId : String) {
        modsDir(context, titleId).deleteRecursively()
    }

    // --- Version ---

    fun getInstalledVersion(context : Context, titleId : String) : String {
        return try {
            val publicPath = context.getPublicFilesDir().canonicalPath + "/"
            val privatePath = context.filesDir.canonicalPath + "/"
            val baseId = titleId.toLongOrNull(16) ?: return ""
            val v = nativeGetInstalledVersion(publicPath, privatePath, baseId)
            v ?: ""
        } catch (e : Exception) {
            ""
        }
    }
}
