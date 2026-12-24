package com.pvz.hd

import android.content.Context
import java.io.File

/** Where the app keeps its files. The game reads REX_APP_FOLDER (set by GameActivity); see PvzApp in pvz_app.h. */
object PvzPaths {
    /** Intent extra: path of the copied package the game should import. */
    const val EXTRA_PACKAGE = "com.pvz.hd.package"

    /** App root: game (assets/), saves and settings (user/), caches (cache/). */
    fun appRoot(context: Context): File = File(context.filesDir, "pvz")

    /** The game folder: default.xex and main.pak, en.pak after the import. */
    fun gameDir(context: Context): File = File(appRoot(context), "assets")

    /** Where the launcher copies the package the player picked. */
    fun importDir(context: Context): File = File(appRoot(context), "import")

    /**
     * The game counts as installed only when every file of the package is there and not empty. The old check looked
     * at default.xex alone, so an import that stopped after it made the launcher skip the import from then on (the PC
     * audit, P1 #3). Sizes only, no hashes: hashing main.pak on every start would cost a lot on a low-end phone.
     */
    fun isInstalled(context: Context): Boolean {
        val dir = gameDir(context)
        return REQUIRED_FILES.all { name -> File(dir, name).let { it.isFile && it.length() > 0L } }
    }

    private val REQUIRED_FILES = listOf("default.xex", "main.pak", "en.pak")
}
