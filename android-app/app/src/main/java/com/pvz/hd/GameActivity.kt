package com.pvz.hd

import android.content.pm.ActivityInfo
import android.os.Build
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.system.ErrnoException
import android.system.Os
import android.os.PowerManager
import android.util.Log
import android.content.Intent
import android.view.Gravity
import android.view.KeyEvent
import android.view.View
import android.view.WindowInsets
import android.view.WindowInsetsController
import android.view.WindowManager
import android.widget.FrameLayout
import android.widget.ImageView
import android.widget.TextView
import org.libsdl.app.SDLActivity

/**
 * The game runs in SDLActivity: SDL creates the window and the Vulkan surface, and the game (libmain.so, which
 * holds SDL_main) runs inside it. This activity passes the folders to the game, keeps the screen on, adds the touch
 * controls the player chose over SDL's view (the mouse layer, or the touch buttons), remaps the Bluetooth buttons
 * and writes the performance log when the launcher asked for it.
 */
class GameActivity : SDLActivity() {
    private val tag = "PvZ"
    private val main = Handler(Looper.getMainLooper())
    private var perfOn = false
    private var perfLogger: PerfLogger? = null

    // SDL creates its window after this activity starts and can show the status and navigation bars again
    // (the screen showed them on a Mali phone). Hiding them is therefore repeated: at once, on focus, and once
    // a second while the game is in front.
    private val hideBars = object : Runnable {
        override fun run() {
            hideSystemBars()
            main.postDelayed(this, HIDE_EVERY_MS)
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        // Read before super.onCreate: SDLActivity asks for the game's arguments inside it.
        perfOn = PerfLogger.enabled(this)
        val appRoot = PvzPaths.appRoot(this).apply { mkdirs() }
        try {
            // The game reads its folders from here (pvz_app.h, OnConfigurePaths).
            Os.setenv("REX_APP_FOLDER", appRoot.absolutePath, true)
            // App processes have no HOME; the SDK looks for its data folder there.
            Os.setenv("HOME", filesDir.absolutePath, false)
            // SDL's event wait pushes a poll sentinel on every pass, which keeps one core busy (measured in the
            // Earthworm Jim and Rayman Origins ports).
            Os.setenv("SDL_POLL_SENTINEL", "0", true)
            // SDL asks Android for its own orientation when it creates the window (SDLActivity.setOrientationBis). Our
            // window is resizable and with no hint SDL requests FULL_USER, which lets the phone turn to portrait and
            // overrides the manifest. This hint names the two landscape directions, so SDL requests landscape only.
            Os.setenv("SDL_ORIENTATIONS", "LandscapeLeft LandscapeRight", true)
            // The package the launcher copied, for the in-game importer (ChooseGamePackageFile).
            intent.getStringExtra(PvzPaths.EXTRA_PACKAGE)?.let { Os.setenv("PVZ_PACKAGE_PATH", it, true) }
        } catch (e: ErrnoException) {
            Log.w(tag, "environment for the game not set", e)
        }
        requestedOrientation = ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE
        // Lifecycle trace (logcat tag PvZ): saved state means Android recreated the activity after a stop.
        Log.i(tag, "lifecycle: onCreate saved=${savedInstanceState != null}")
        super.onCreate(savedInstanceState)
        // Keep the game's threads off the slowest CPU cluster (CpuAffinity). Threads the game creates later inherit it.
        if (GameOptions.bigCoresOn(this)) CpuAffinity.apply()
        hideSystemBars()
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)

        buildControls()

        if (perfOn) {
            perfLogger = PerfLogger(this, PerfLogger.newFile(this)).also { it.start() }
            Log.i(tag, "performance log on")
        }
    }

    override fun onStart() {
        Log.i(tag, "lifecycle: onStart")
        super.onStart()
    }

    override fun onStop() {
        Log.i(tag, "lifecycle: onStop finishing=$isFinishing")
        super.onStop()
    }

    override fun onResume() {
        Log.i(tag, "lifecycle: onResume")
        super.onResume()
        // The editor may have changed the buttons, or the launcher the mode: show what is saved now.
        val mode = ControlsPrefs.mode(this)
        if (mode != shownMode) applyMode(mode) else (overlay as? GamepadOverlay)?.reload()
        // SDL may request its own orientation again when the window comes back; keep the game in landscape.
        requestedOrientation = ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE
        hideSystemBars()
        main.removeCallbacks(hideBars)
        main.post(hideBars)
    }

    override fun onPause() {
        main.removeCallbacks(hideBars)
        shake.stop()
        super.onPause()
    }

    override fun onWindowFocusChanged(hasFocus: Boolean) {
        super.onWindowFocusChanged(hasFocus)
        if (hasFocus) {
            hideSystemBars()
            main.removeCallbacks(hideBars)
            main.post(hideBars)
        }
    }

    override fun onDestroy() {
        thermalListener?.let { listener ->
            runCatching { getSystemService(PowerManager::class.java)?.removeThermalStatusListener(listener) }
        }
        runCatching { NativeBridge.setFrameCap(0) }
        Log.i(tag, "lifecycle: onDestroy finishing=$isFinishing")
        main.removeCallbacks(hideBars)
        perfLogger?.stop()
        perfLogger = null
        super.onDestroy()
    }

    /** A Bluetooth button the player bound to another one reaches the game as that one (ControlsPrefs.translate). */
    override fun dispatchKeyEvent(event: KeyEvent): Boolean =
        super.dispatchKeyEvent(ControlsPrefs.translate(this, event))

    // The controls layer: the overlay of the chosen mode, the status button (the tomb) and, in buttons mode, the gear
    // that opens the editor. The tomb and the gear sit above the overlay, so they get the taps first.
    private lateinit var controls: FrameLayout
    private lateinit var statusButton: ImageView
    private lateinit var gearButton: ImageView
    private var overlay: View? = null
    private var shownMode: String? = null

    private fun buildControls() {
        controls = FrameLayout(this)
        addContentView(controls, fullScreen())
        statusButton = ImageView(this).apply {
            contentDescription = "Cambiar modo de control"
            setOnClickListener { cycleMode() }
            layoutParams = FrameLayout.LayoutParams(dp(56), dp(56), Gravity.BOTTOM or Gravity.START)
                .apply { setMargins(dp(8), 0, 0, dp(8)) }
        }
        gearButton = ImageView(this).apply {
            contentDescription = "Editar botones"
            setImageResource(android.R.drawable.ic_menu_manage)
            setOnClickListener { toggleEditor() }
            layoutParams = FrameLayout.LayoutParams(dp(44), dp(44), Gravity.BOTTOM or Gravity.END)
                .apply { setMargins(0, 0, dp(8), dp(8)) }
        }
        controls.addView(statusButton)
        controls.addView(gearButton)
        speedButton = ImageView(this).apply {
            contentDescription = "Velocidad"
            visibility = View.GONE
            setImageResource(speedIcons[0])
            setOnClickListener { cycleSpeed() }
            // Bottom right, just above the editor's gear (44 dp, 8 dp from the edges), so it never covers the touch buttons
            // and stays out of the multiplayer side of the screen. It is shown only in a level (see speedWatch).
            layoutParams = FrameLayout.LayoutParams(dp(44), dp(44), Gravity.BOTTOM or Gravity.END)
                .apply { setMargins(0, 0, dp(8), dp(8) + dp(44) + dp(8)) }
        }
        controls.addView(speedButton)
        applyMode(ControlsPrefs.mode(this))
        controls.postDelayed(speedWatch, 250)
        fpsLabel = TextView(this).apply {
            setTextColor(0xFFFFFFFF.toInt())
            setBackgroundColor(0x88000000.toInt())
            textSize = 12f
            setPadding(dp(6), dp(2), dp(6), dp(2))
            visibility = View.GONE
            layoutParams = FrameLayout.LayoutParams(FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT, Gravity.TOP or Gravity.START)
                .apply { setMargins(dp(8), dp(8), 0, 0) }
        }
        controls.addView(fpsLabel)
        controls.postDelayed(fpsWatch, 1000)
        watchHeat()
    }

    // The speed of the level, as in PvZ Replanted: each tap goes to the next speed (1.0x, 1.5x, 2.0x, 2.5x, 1.0x).
    // The button shows only while a level is on screen, and not while the editor is open.
    private lateinit var speedButton: ImageView
    private var speedLevel = 0
    private val speedIcons = intArrayOf(R.drawable.speed_10, R.drawable.speed_15, R.drawable.speed_20, R.drawable.speed_25)

    private fun cycleSpeed() {
        speedLevel = (speedLevel + 1) % speedIcons.size
        // A missing native symbol must never take the game down: the speed is then simply not applied.
        runCatching { NativeBridge.setGameSpeed(speedLevel) }
        speedButton.setImageResource(speedIcons[speedLevel])
    }

    private var speedWasPlaying = false

    // The FPS counter: the presents of the game, read once a second. Shown only while a level is on screen.
    private lateinit var fpsLabel: TextView
    private var lastFrames = 0L
    private var lastFpsMs = 0L
    private var capped = false

    private val fpsWatch = object : Runnable {
        override fun run() {
            val now = System.currentTimeMillis()
            val frames = runCatching { NativeBridge.frameCount() }.getOrDefault(0L)
            val playing = runCatching { NativeBridge.isPlaying() }.getOrDefault(false)
            if (lastFpsMs != 0L && now > lastFpsMs) {
                val fps = (frames - lastFrames) * 1000.0 / (now - lastFpsMs)
                fpsLabel.text = "${Math.round(fps)} FPS" + if (capped) " · calor" else ""
            }
            lastFrames = frames
            lastFpsMs = now
            // The counter follows the option, on any screen of the game. The speed button still waits for a level.
            fpsLabel.visibility = if (GameOptions.fpsCounterOn(this@GameActivity) && editPanel == null) View.VISIBLE else View.GONE
            if (controls.isAttachedToWindow) controls.postDelayed(this, 1000)
        }
    }

    // Heat: from "moderate" on the game is capped at 30 FPS, which does the same work at half the heat.
    private var thermalListener: PowerManager.OnThermalStatusChangedListener? = null

    private fun watchHeat() {
        val power = getSystemService(PowerManager::class.java) ?: return
        val listener = PowerManager.OnThermalStatusChangedListener { status ->
            capped = status >= PowerManager.THERMAL_STATUS_MODERATE
            runCatching { NativeBridge.setFrameCap(if (capped) 30 else 0) }
        }
        thermalListener = listener
        power.addThermalStatusListener(mainExecutor, listener)
    }

    private val shake: ShakeCollector by lazy { ShakeCollector(this) { NativeBridge.collectAll() } }

    private val speedWatch = object : Runnable {
        override fun run() {
            val playing = runCatching { NativeBridge.isPlaying() }.getOrDefault(false)
            // Logged on each change, so a log shows whether the level was detected while the button stayed hidden.
            if (playing != speedWasPlaying) {
                speedWasPlaying = playing
                Log.i(tag, "speed: level on screen = $playing")
            }
            speedButton.visibility = if (playing && editPanel == null) View.VISIBLE else View.GONE
            // Shake or tilt collects the board's items: only on a level, with the editor closed, and not in the background.
            if (playing && editPanel == null) shake.start() else shake.stop()
            // Leaving the level (a menu, the map, the results) puts the speed back to 1.0x.
            if (!playing && speedLevel != 0) {
                speedLevel = 0
                runCatching { NativeBridge.setGameSpeed(0) }
                speedButton.setImageResource(speedIcons[0])
            }
            if (controls.isAttachedToWindow) controls.postDelayed(this, 250)
        }
    }

    // The editor of the buttons: the gear opens it on this same screen, and it closes with "Listo" or the gear again.
    private var editPanel: EditorPanel? = null

    private fun toggleEditor() {
        if (editPanel != null) {
            closeEditor()
            return
        }
        val pad = overlay as? GamepadOverlay ?: return
        pad.editable = true
        editPanel = EditorPanel(this, pad) { closeEditor() }.also {
            controls.addView(it, FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.WRAP_CONTENT, Gravity.TOP))
        }
    }

    private fun closeEditor() {
        editPanel?.let { controls.removeView(it) }
        editPanel = null
        (overlay as? GamepadOverlay)?.apply {
            onSelected = null
            editable = false
            reload()
        }
    }

    /** One tap on the tomb: touch with the finger, then the buttons, then Bluetooth, then back to the finger. */
    private fun cycleMode() {
        val next = when (ControlsPrefs.mode(this)) {
            ControlsPrefs.MODE_TOUCH -> ControlsPrefs.MODE_BUTTONS
            ControlsPrefs.MODE_BUTTONS -> ControlsPrefs.MODE_BLUETOOTH
            else -> ControlsPrefs.MODE_TOUCH
        }
        ControlsPrefs.setMode(this, next)
        applyMode(next)
    }

    /** Swaps the overlay for the mode, releasing whatever the old one still holds, and sets the tomb and the gear. */
    private fun applyMode(mode: String) {
        closeEditor()
        overlay?.let { old ->
            (old as? TouchOverlay)?.releaseAll()
            (old as? GamepadOverlay)?.releaseAll()
            controls.removeView(old)
        }
        overlay = when (mode) {
            ControlsPrefs.MODE_TOUCH -> TouchOverlay(this)
            ControlsPrefs.MODE_BUTTONS -> GamepadOverlay(this, editable = false)
            else -> null // Bluetooth: no touch layer at all
        }?.also { controls.addView(it, 0, fullScreen()) }
        shownMode = mode
        statusButton.setImageResource(
            when (mode) {
                ControlsPrefs.MODE_TOUCH -> R.drawable.status_touch
                ControlsPrefs.MODE_BUTTONS -> R.drawable.status_buttons
                else -> R.drawable.status_bluetooth
            }
        )
        gearButton.visibility = if (mode == ControlsPrefs.MODE_BUTTONS) View.VISIBLE else View.GONE
    }

    private fun dp(value: Int): Int = (value * resources.displayMetrics.density).toInt()

    private fun fullScreen() =
        FrameLayout.LayoutParams(FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT)

    /** Libraries in load order: the C++ runtime, SDL3, the ReXGlue runtime, then the game (SDL_main). */
    override fun getLibraries(): Array<String> = arrayOf("c++_shared", "SDL3", "rexruntime", "main")

    /**
     * --present_letterbox keeps the 16:9 frame undistorted. --pvz_frame_limit is the frame limit the player gets
     * (FrameLimit.effective: the slider, or the display's refresh with VSync). The options and the keyboard keys the
     * player set follow (GameOptions, KeyboardPrefs). With the performance log on, the game's frame-stall profiler, its
     * audio timing lines and its frame pacing report are switched on too.
     */
    override fun getArguments(): Array<String> {
        val mode = GameOptions.displayMode(this)
        val args = mutableListOf("--present_letterbox=${mode != GameOptions.DISPLAY_STRETCH}",
            "--pvz_frame_limit=${FrameLimit.effective(this)}")
        // The unstretched mode fills the bars with the picture's edge (SDK patch 0016, present_edge_fill).
        if (mode == GameOptions.DISPLAY_UNSTRETCHED) args += "--present_edge_fill=true"
        args += GameOptions.arguments(this)
        GameOptions.takeJumpLevelArgument(this)?.let { args += it }
        args += KeyboardPrefs.arguments(this)
        if (perfOn) args += listOf("--pvz_hitch_profile=true", "--pvz_audio_trace=true")
        return args.toTypedArray()
    }

    private fun hideSystemBars() {
        window.attributes = window.attributes.apply {
            layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES
        }
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            window.setDecorFitsSystemWindows(false)
            window.insetsController?.apply {
                hide(WindowInsets.Type.statusBars() or WindowInsets.Type.navigationBars())
                systemBarsBehavior = WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE
            }
        } else {
            @Suppress("DEPRECATION")
            window.decorView.systemUiVisibility = (View.SYSTEM_UI_FLAG_FULLSCREEN
                or View.SYSTEM_UI_FLAG_HIDE_NAVIGATION or View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                or View.SYSTEM_UI_FLAG_LAYOUT_STABLE or View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                or View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN)
        }
    }

    private companion object {
        const val HIDE_EVERY_MS = 1000L
    }
}
