package com.pvz.hd

import android.util.Log

/**
 * Calls into libmain.so (native-android/android_input_pvz.cpp). The library also holds the game, which SDLActivity
 * starts; loading it here does not start anything.
 */
object NativeBridge {
    private const val TAG = "PvZ"

    private val loaded: Boolean by lazy {
        runCatching { System.loadLibrary("main") }
            .onFailure { Log.e(TAG, "libmain.so not loaded", it) }
            .isSuccess
    }

    /** The pointer is at (x, y) in window pixels. */
    /** 0 = 1.0x, 1 = 1.5x, 2 = 2.0x, 3 = 2.5x. Only the board runs faster. */
    fun setGameSpeed(level: Int) {
        if (loaded) setGameSpeedNative(level)
    }

    /** Shake or tilt: collect the board's suns, coins and seed packets on the next board update. */
    fun collectAll() {
        if (loaded) collectAllNative()
    }

    /** Frames the game has presented since it started. Read once a second for the FPS counter. */
    fun frameCount(): Long = if (loaded) guarded("frameCount", 0L) { frameCountNative() } else 0L

    /** Caps the frame rate from the app (0 = no cap, the options limit applies). */
    fun setFrameCap(fps: Int) {
        if (loaded) runCatching { setFrameCapNative(fps) }
    }

    /** True while a level is on screen; menus answer false. */
    fun isPlaying(): Boolean = loaded && guarded("isPlaying", false) { isPlayingNative() }

    // A native call that fails (for example a JNI name that is not in the library) must not go unnoticed: the error is
    // written once to logcat under NativeBridge, with the name of the call, and the default is used.
    private val failedCalls = HashSet<String>()

    private fun <T> guarded(name: String, default: T, call: () -> T): T = try {
        call()
    } catch (t: Throwable) {
        if (failedCalls.add(name)) Log.e(TAG, "native call $name failed", t)
        default
    }

    fun mouseMove(x: Float, y: Float) {
        if (loaded) mouseMoveNative(x, y)
    }

    /** A mouse button (SDL numbers: left = 1, right = 3) pressed or released at (x, y) in window pixels. */
    fun mouseButton(button: Int, down: Boolean, x: Float, y: Float) {
        if (loaded) mouseButtonNative(button, down, x, y)
    }

    /** Presses or releases a key by SDL scancode (X = 27, Escape = 41). */
    fun key(scancode: Int, down: Boolean) {
        if (loaded) keyNative(scancode, down)
    }

    /** The virtual controller's buttons as XInput bits (0x1000 is A, 0x2000 B, 0x4000 X, 0x8000 Y, 0x0100 LB, 0x0200 RB, 0x0010 Start, 0x0001-0x0008 the cruceta). */
    fun pad(buttons: Int) {
        if (loaded) padNative(buttons)
    }

    /** The virtual pad's left stick, -32767..32767 on each axis (0, 0 is centred). */
    fun padAxis(x: Int, y: Int) {
        if (loaded) padAxisNative(x, y)
    }

    /** Sets the CPUs the process's threads may run on (bit n = CPU n). Returns the threads changed, or -1. */
    fun setCpuMask(mask: Long): Int = if (loaded) guarded("setCpuMask", -1) { setCpuMaskNative(mask) } else -1

    @JvmStatic private external fun setCpuMaskNative(mask: Long): Int
    @JvmStatic private external fun setGameSpeedNative(level: Int)
    @JvmStatic private external fun collectAllNative()
    @JvmStatic private external fun frameCountNative(): Long
    @JvmStatic private external fun setFrameCapNative(fps: Int)
    @JvmStatic private external fun isPlayingNative(): Boolean
    @JvmStatic private external fun mouseMoveNative(x: Float, y: Float)
    @JvmStatic private external fun mouseButtonNative(button: Int, down: Boolean, x: Float, y: Float)
    @JvmStatic private external fun keyNative(scancode: Int, down: Boolean)
    @JvmStatic private external fun padNative(buttons: Int)
    @JvmStatic private external fun padAxisNative(x: Int, y: Int)
}
