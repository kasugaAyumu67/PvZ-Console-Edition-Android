package com.pvz.hd

import android.content.Context
import android.view.MotionEvent
import android.view.View

/**
 * The touch layer over the game. The screen is the mouse:
 *  - a finger down is a left click where it touches;
 *  - a finger that moves drags the pointer;
 *  - lifting it releases the click.
 *
 * It draws nothing: the buttons that used to sit on the right edge (Clic der., Pala, Pausa) are gone, since the
 * touch screen covers the game. This view takes every touch, so SDL does not also emulate its own mouse from the
 * same taps.
 */
class TouchOverlay(context: Context) : View(context) {
    init {
        // Nothing is drawn: the view only receives touches, so the compositor does not blend an empty layer.
        setWillNotDraw(true)
    }

    private var mousePointer = NO_POINTER
    private var mouseX = 0f
    private var mouseY = 0f

    override fun onTouchEvent(event: MotionEvent): Boolean {
        when (event.actionMasked) {
            MotionEvent.ACTION_DOWN, MotionEvent.ACTION_POINTER_DOWN -> {
                // Only the first finger drives the mouse; extra fingers are ignored.
                if (mousePointer == NO_POINTER) {
                    val index = event.actionIndex
                    mousePointer = event.getPointerId(index)
                    moveTo(event.getX(index), event.getY(index))
                    NativeBridge.mouseButton(LEFT, true, mouseX, mouseY)
                }
            }
            MotionEvent.ACTION_MOVE -> {
                val index = if (mousePointer == NO_POINTER) -1 else event.findPointerIndex(mousePointer)
                if (index >= 0) moveTo(event.getX(index), event.getY(index))
            }
            MotionEvent.ACTION_UP, MotionEvent.ACTION_POINTER_UP -> {
                if (event.getPointerId(event.actionIndex) == mousePointer) releaseMouse()
            }
            MotionEvent.ACTION_CANCEL -> releaseMouse()
        }
        return true
    }

    /** Lets go of the mouse button, used when the player switches mode with a finger still down. */
    fun releaseAll() = releaseMouse()

    private fun releaseMouse() {
        if (mousePointer != NO_POINTER) {
            NativeBridge.mouseButton(LEFT, false, mouseX, mouseY)
            mousePointer = NO_POINTER
        }
    }

    private fun moveTo(x: Float, y: Float) {
        mouseX = x
        mouseY = y
        NativeBridge.mouseMove(x, y)
    }

    private companion object {
        const val NO_POINTER = -1
        const val LEFT = 1
    }
}
