package com.pvz.hd

import android.content.Context
import android.graphics.Color
import android.view.Gravity
import android.view.ViewGroup
import android.widget.Button
import android.widget.LinearLayout
import android.widget.SeekBar
import android.widget.TextView

/**
 * The editor of the touch buttons, shown on the game's own screen (no other screen opens). The buttons are drawn
 * where they are played: a finger picks one and drags it; this panel sets its size and opacity. Every change is
 * saved at once. "Restablecer" puts every button back where the design has it, "Listo" closes the editor.
 */
class EditorPanel(context: Context, private val pad: GamepadOverlay, private val onDone: () -> Unit) :
    LinearLayout(context) {
    private val title = TextView(context).apply {
        textSize = 13f
        setTextColor(Color.WHITE)
        gravity = Gravity.CENTER
    }
    private val sizeBar = SeekBar(context).apply { max = SIZE_STEPS }
    private val alphaBar = SeekBar(context).apply { max = ALPHA_STEPS }

    // The control the sliders show. Set while the sliders follow a selection, so moving them does not write back.
    private var current: PadControl? = null
    private var following = false

    init {
        orientation = VERTICAL
        setBackgroundColor(0xCC000000.toInt())
        val side = dp(16)
        val top = dp(8)
        setPadding(side, top, side, top)

        pad.onSelected = { control -> follow(control) }
        sizeBar.setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
            override fun onProgressChanged(bar: SeekBar, progress: Int, fromUser: Boolean) {
                if (!following) current?.let { pad.restyle(it, scale = 0.5f + progress / 100f) }
            }
            override fun onStartTrackingTouch(bar: SeekBar) = Unit
            override fun onStopTrackingTouch(bar: SeekBar) = Unit
        })
        alphaBar.setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
            override fun onProgressChanged(bar: SeekBar, progress: Int, fromUser: Boolean) {
                if (!following) current?.let { pad.restyle(it, alpha = 0.2f + progress / 100f) }
            }
            override fun onStartTrackingTouch(bar: SeekBar) = Unit
            override fun onStopTrackingTouch(bar: SeekBar) = Unit
        })

        addView(title, wrap())
        addView(label(context.getString(R.string.editor_size)), wrap(dp(4)))
        addView(sizeBar, wrap())
        addView(label(context.getString(R.string.editor_opacity)), wrap(dp(4)))
        addView(alphaBar, wrap())

        val row = LinearLayout(context).apply {
            orientation = HORIZONTAL
            gravity = Gravity.END
        }
        row.addView(Button(context).apply {
            text = context.getString(R.string.editor_reset)
            setOnClickListener {
                ControlsPrefs.resetLayout(context)
                pad.reload()
                current?.let { follow(it) }
            }
        })
        row.addView(Button(context).apply {
            text = context.getString(R.string.editor_done)
            setOnClickListener { onDone() }
        })
        addView(row, wrap(dp(4)))

        title.text = context.getString(R.string.editor_hint)
    }

    /** Shows the chosen control's size and opacity on the sliders. */
    private fun follow(control: PadControl) {
        current = control
        following = true
        val layout = pad.layoutOf(control)
        title.text = context.getString(
            R.string.editor_selected, control.label.ifEmpty { context.getString(R.string.editor_move) }
        )
        sizeBar.progress = ((layout.scale - 0.5f) * 100).toInt().coerceIn(0, SIZE_STEPS)
        alphaBar.progress = ((layout.alpha - 0.2f) * 100).toInt().coerceIn(0, ALPHA_STEPS)
        following = false
    }

    private fun label(text: String) = TextView(context).apply {
        this.text = text
        setTextColor(Color.WHITE)
        textSize = 12f
    }

    private fun wrap(top: Int = 0) = LinearLayout.LayoutParams(
        ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT
    ).apply { topMargin = top }

    private fun dp(value: Int): Int = (value * context.resources.displayMetrics.density).toInt()

    private companion object {
        const val SIZE_STEPS = 150
        const val ALPHA_STEPS = 80
    }
}
