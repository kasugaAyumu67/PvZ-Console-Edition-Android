package com.pvz.hd

import android.content.Context
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.Path
import android.graphics.RectF
import android.os.Build
import android.view.HapticFeedbackConstants
import android.view.MotionEvent
import android.view.View
import android.view.WindowInsets
import kotlin.math.abs
import kotlin.math.cos
import kotlin.math.hypot
import kotlin.math.sin

/**
 * The touch buttons of the gamepad mode: a cruceta (or a joystick) on the left, A, B, X and Y on the right, LB and RB
 * at the top corners and Start at the bottom. A pressed button sends its XInput bit to the virtual pad
 * (NativeBridge.pad); the joystick sends the left stick (NativeBridge.padAxis), which moves the game's cursor, as a
 * console pad does.
 *
 * With [editable] the view sends nothing: a finger selects a control, and dragging moves it. The editor
 * (EditorPanel, on the game screen) changes the size and opacity through [restyle].
 */
class GamepadOverlay(context: Context, editable: Boolean) : View(context) {
    /** Off: the buttons send to the game. On: the editor is open on this screen (a finger picks and drags). */
    var editable: Boolean = editable

    /** Editor: a finger picked [PadControl]. */
    var onSelected: ((PadControl) -> Unit)? = null

    /** Editor: a drag or tap ended; the control's layout is saved already. */
    var onMoved: ((PadControl) -> Unit)? = null

    /** The control the editor shows as chosen (outlined). */
    var selected: PadControl? = null
        set(value) {
            field = value
            invalidate()
        }

    private val appContext = context.applicationContext
    private val density = resources.displayMetrics.density
    private val useStick = ControlsPrefs.stick(context)
    private val layouts: MutableMap<PadControl, ControlsPrefs.Layout> =
        PadControl.values().associateWith { ControlsPrefs.layout(context, it) }.toMutableMap()

    // Pointer id -> the control that finger holds.
    private val holders = HashMap<Int, PadControl>()
    private val area = RectF()
    private val dst = RectF()
    private val padPaint = Paint(Paint.ANTI_ALIAS_FLAG or Paint.FILTER_BITMAP_FLAG)

    // The artwork of the player's design (LB, RB, A, B, X, Y and the cruceta). Decoded once, on the first draw.
    private val pad: Map<String, Bitmap> by lazy {
        PAD_IMAGES.mapNotNull { (key, res) -> BitmapFactory.decodeResource(resources, res)?.let { key to it } }.toMap()
    }

    // What the pad is doing: XInput button bits, the cruceta's bits, and the stick (-1..1).
    private var buttons = 0
    private var dpad = 0
    private var stickX = 0f
    private var stickY = 0f

    // What was last sent to the game, so only changes are sent.
    private var sentButtons = -1
    private var sentLx = Int.MIN_VALUE
    private var sentLy = Int.MIN_VALUE

    private val black = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = Color.BLACK }
    private val white = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = Color.WHITE }
    private val rim = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.WHITE
        style = Paint.Style.STROKE
        strokeWidth = 2 * density
    }
    private val chosenRim = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.YELLOW
        style = Paint.Style.STROKE
        strokeWidth = 3 * density
    }
    private val label = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.WHITE
        textAlign = Paint.Align.CENTER
    }
    private val arrow = Path()

    /** The layout of [control] as it is now (the editor reads it to show the sliders). */
    fun layoutOf(control: PadControl): ControlsPrefs.Layout = layouts.getValue(control)

    /** Editor: changes the size (scale) and/or opacity (alpha) of [control] and saves it. */
    fun restyle(control: PadControl, scale: Float? = null, alpha: Float? = null) {
        val current = layouts.getValue(control)
        val updated = current.copy(scale = scale ?: current.scale, alpha = alpha ?: current.alpha)
        layouts[control] = updated
        ControlsPrefs.setLayout(appContext, control, updated)
        invalidate()
    }

    /** Editor: reloads the layouts after they were reset. */
    fun reload() {
        for (control in PadControl.values()) layouts[control] = ControlsPrefs.layout(appContext, control)
        invalidate()
    }

    override fun onDraw(canvas: Canvas) {
        measureArea()
        for (control in PadControl.values()) {
            val layout = layouts.getValue(control)
            val r = radiusOf(control)
            val cx = centreX(control)
            val cy = centreY(control)
            if (control == PadControl.MOVE) {
                drawMove(canvas, layout.alpha, cx, cy, r)
            } else {
                drawButton(canvas, control, layout.alpha, cx, cy, r)
            }
            if (editable && control == selected) canvas.drawCircle(cx, cy, r + 4 * density, chosenRim)
        }
    }

    override fun onTouchEvent(event: MotionEvent): Boolean {
        when (event.actionMasked) {
            MotionEvent.ACTION_DOWN, MotionEvent.ACTION_POINTER_DOWN -> {
                val i = event.actionIndex
                press(event.getPointerId(i), event.getX(i), event.getY(i))
            }
            MotionEvent.ACTION_MOVE -> for (i in 0 until event.pointerCount) {
                move(event.getPointerId(i), event.getX(i), event.getY(i))
            }
            MotionEvent.ACTION_UP, MotionEvent.ACTION_POINTER_UP -> release(event.getPointerId(event.actionIndex))
            MotionEvent.ACTION_CANCEL -> holders.keys.toList().forEach { release(it) }
        }
        return true
    }

    private fun press(id: Int, x: Float, y: Float) {
        measureArea()
        val control = hit(x, y) ?: return
        holders[id] = control
        if (editable) {
            selected = control
            onSelected?.invoke(control)
            return
        }
        if (control == PadControl.MOVE) {
            aim(x, y)
        } else {
            buttons = buttons or PadAction.valueOf(control.name).xinput
            performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY)
        }
        send()
        invalidate()
    }

    private fun move(id: Int, x: Float, y: Float) {
        val control = holders[id] ?: return
        if (editable) {
            dragTo(control, x, y)
            return
        }
        if (control == PadControl.MOVE) aim(x, y)
        send()
        invalidate()
    }

    /** Lets go of every button and the cruceta, used when the player switches mode. */
    fun releaseAll() = holders.keys.toList().forEach { release(it) }

    private fun release(id: Int) {
        val control = holders.remove(id) ?: return
        if (editable) {
            ControlsPrefs.setLayout(appContext, control, layouts.getValue(control))
            onMoved?.invoke(control)
            invalidate()
            return
        }
        if (control == PadControl.MOVE) {
            if (!holders.containsValue(PadControl.MOVE)) {
                dpad = 0
                stickX = 0f
                stickY = 0f
            }
        } else if (!holders.containsValue(control)) {
            buttons = buttons and PadAction.valueOf(control.name).xinput.inv()
        }
        send()
        invalidate()
    }

    /** The cruceta or the stick, from the finger's place relative to the middle of the control. */
    private fun aim(x: Float, y: Float) {
        val r = radiusOf(PadControl.MOVE)
        val dx = ((x - centreX(PadControl.MOVE)) / r).coerceIn(-1f, 1f)
        val dy = ((y - centreY(PadControl.MOVE)) / r).coerceIn(-1f, 1f)
        if (useStick) {
            stickX = if (abs(dx) < STICK_DEAD) 0f else dx
            stickY = if (abs(dy) < STICK_DEAD) 0f else dy
        } else {
            var bits = 0
            if (dy < -DPAD_DEAD) bits = bits or DPAD_UP
            if (dy > DPAD_DEAD) bits = bits or DPAD_DOWN
            if (dx < -DPAD_DEAD) bits = bits or DPAD_LEFT
            if (dx > DPAD_DEAD) bits = bits or DPAD_RIGHT
            dpad = bits
        }
    }

    /** Sends what changed since the last call to the virtual pad. */
    private fun send() {
        val pad = buttons or dpad
        if (pad != sentButtons) {
            NativeBridge.pad(pad)
            sentButtons = pad
        }
        val lx = (stickX * AXIS_MAX).toInt()
        val ly = (stickY * AXIS_MAX).toInt()
        if (lx != sentLx || ly != sentLy) {
            NativeBridge.padAxis(lx, ly)
            sentLx = lx
            sentLy = ly
        }
    }

    private fun dragTo(control: PadControl, x: Float, y: Float) {
        measureArea()
        if (area.width() <= 0f || area.height() <= 0f) return
        val r = radiusOf(control)
        val cx = clampRange(x, area.left + r, area.right - r)
        val cy = clampRange(y, area.top + r, area.bottom - r)
        val layout = layouts.getValue(control)
        layouts[control] = layout.copy(
            x = (cx - area.left) / area.width(),
            y = (cy - area.top) / area.height(),
        )
        invalidate()
    }

    private fun hit(x: Float, y: Float): PadControl? = PadControl.values().reversed().firstOrNull { control ->
        hypot(x - centreX(control), y - centreY(control)) <= radiusOf(control) * HIT_SLOP
    }

    private fun radiusOf(control: PadControl): Float =
        control.baseFrac * area.height() / 2f * layouts.getValue(control).scale

    private fun centreX(control: PadControl): Float = area.left + layouts.getValue(control).x * area.width()

    private fun centreY(control: PadControl): Float = area.top + layouts.getValue(control).y * area.height()

    /**
     * The part of the view the controls may use: the screen minus the camera cut-out and the navigation bar (when it
     * is shown), so a control never sits under them.
     */
    private fun measureArea() {
        var left = 0f
        var top = 0f
        var right = 0f
        var bottom = 0f
        rootWindowInsets?.let { insets ->
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
                val i = insets.getInsets(WindowInsets.Type.displayCutout() or WindowInsets.Type.navigationBars())
                left = i.left.toFloat()
                top = i.top.toFloat()
                right = i.right.toFloat()
                bottom = i.bottom.toFloat()
            } else {
                insets.displayCutout?.let { cut ->
                    left = cut.safeInsetLeft.toFloat()
                    top = cut.safeInsetTop.toFloat()
                    right = cut.safeInsetRight.toFloat()
                    bottom = cut.safeInsetBottom.toFloat()
                }
            }
        }
        val margin = MARGIN_DP * density
        area.set(left + margin, top + margin, width - right - margin, height - bottom - margin)
    }

    private fun drawButton(canvas: Canvas, control: PadControl, alpha: Float, cx: Float, cy: Float, r: Float) {
        val pressed = (buttons and PadAction.valueOf(control.name).xinput) != 0 || holders.containsValue(control)
        // Artwork when there is one (START has none, so it keeps the drawn circle).
        if (drawPad(canvas, control.name, if (pressed) 1f else alpha, cx, cy, r, if (pressed) 1.08f else 1f)) return
        val face = if (pressed) white else black
        face.alpha = alphaOf(alpha)
        canvas.drawCircle(cx, cy, r, face)
        rim.alpha = alphaOf(alpha)
        canvas.drawCircle(cx, cy, r, rim)
        label.textSize = r * 0.42f
        label.color = if (pressed) Color.BLACK else Color.WHITE
        label.alpha = alphaOf(alpha)
        val y = cy - (label.descent() + label.ascent()) / 2
        canvas.drawText(control.label, cx, y, label)
    }

    /** Draws one piece of the artwork, centred on (cx, cy) with its own proportions. False when there is none. */
    private fun drawPad(canvas: Canvas, key: String, alpha: Float, cx: Float, cy: Float, r: Float, scale: Float = 1f): Boolean {
        val bitmap = pad[key] ?: return false
        val width = 2 * r * scale
        val height = width * bitmap.height / bitmap.width
        dst.set(cx - width / 2, cy - height / 2, cx + width / 2, cy + height / 2)
        padPaint.alpha = alphaOf(alpha)
        canvas.drawBitmap(bitmap, null, dst, padPaint)
        return true
    }

    private fun drawMove(canvas: Canvas, alpha: Float, cx: Float, cy: Float, r: Float) {
        if (!useStick && drawPad(canvas, "DPAD", alpha, cx, cy, r)) {
            // The pressed directions are drawn over the base.
            for ((bit, key) in PAD_DIRECTIONS) if ((dpad and bit) != 0) drawPad(canvas, key, 1f, cx, cy, r)
            return
        }
        black.alpha = alphaOf(alpha)
        canvas.drawCircle(cx, cy, r, black)
        rim.alpha = alphaOf(alpha)
        canvas.drawCircle(cx, cy, r, rim)
        if (useStick) {
            val moved = stickX != 0f || stickY != 0f
            white.alpha = alphaOf(if (moved) 1f else alpha)
            canvas.drawCircle(cx + stickX * r * 0.55f, cy + stickY * r * 0.55f, r * 0.45f, white)
        } else {
            for ((bit, degrees) in ARROWS) {
                white.alpha = alphaOf(if ((dpad and bit) != 0) 1f else alpha * 0.45f)
                drawArrow(canvas, cx, cy, r, degrees)
            }
        }
    }

    /** A triangle pointing outwards from the middle of the cruceta, at [degrees] (0 is right, 90 is down). */
    private fun drawArrow(canvas: Canvas, cx: Float, cy: Float, r: Float, degrees: Double) {
        val rad = Math.toRadians(degrees)
        val ux = cos(rad).toFloat()
        val uy = sin(rad).toFloat()
        val px = -uy
        val py = ux
        val width = r * 0.2f
        val baseX = cx + ux * r * 0.5f
        val baseY = cy + uy * r * 0.5f
        arrow.reset()
        arrow.moveTo(cx + ux * r * 0.82f, cy + uy * r * 0.82f)
        arrow.lineTo(baseX + px * width, baseY + py * width)
        arrow.lineTo(baseX - px * width, baseY - py * width)
        arrow.close()
        canvas.drawPath(arrow, white)
    }

    private fun alphaOf(alpha: Float): Int = (alpha * 255).toInt().coerceIn(0, 255)

    private fun clampRange(value: Float, low: Float, high: Float): Float =
        if (high < low) (low + high) / 2 else value.coerceIn(low, high)

    private companion object {
        const val MARGIN_DP = 8
        const val HIT_SLOP = 1.15f
        const val STICK_DEAD = 0.12f
        const val DPAD_DEAD = 0.35f
        const val AXIS_MAX = 32767f
        const val DPAD_UP = 0x0001
        const val DPAD_DOWN = 0x0002
        const val DPAD_LEFT = 0x0004
        const val DPAD_RIGHT = 0x0008
        val ARROWS = listOf(DPAD_UP to -90.0, DPAD_RIGHT to 0.0, DPAD_DOWN to 90.0, DPAD_LEFT to 180.0)

        val PAD_IMAGES = listOf(
            "A" to R.drawable.pad_a, "B" to R.drawable.pad_b, "X" to R.drawable.pad_x, "Y" to R.drawable.pad_y,
            "LB" to R.drawable.pad_lb, "RB" to R.drawable.pad_rb, "DPAD" to R.drawable.pad_dpad,
            "DPAD_UP" to R.drawable.pad_dpad_up, "DPAD_DOWN" to R.drawable.pad_dpad_down,
            "DPAD_LEFT" to R.drawable.pad_dpad_left, "DPAD_RIGHT" to R.drawable.pad_dpad_right,
        )
        val PAD_DIRECTIONS = listOf(
            DPAD_UP to "DPAD_UP", DPAD_DOWN to "DPAD_DOWN", DPAD_LEFT to "DPAD_LEFT", DPAD_RIGHT to "DPAD_RIGHT",
        )
    }
}
