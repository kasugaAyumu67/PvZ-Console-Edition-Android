package com.pvz.hd

import android.content.Context
import android.hardware.Sensor
import android.hardware.SensorEvent
import android.hardware.SensorEventListener
import android.hardware.SensorManager
import kotlin.math.acos
import kotlin.math.sqrt

/**
 * Shake or tilt the phone during a level to collect every sun, coin and seed packet on the board (as in the Vita
 * version). Shake: a quick movement, well above the phone's own weight. Tilt: the phone turns about 50 degrees from
 * where it was at rest. A cooldown stops one movement from collecting twice.
 *
 * Runs only while [start] is active (GameActivity starts it while a level is on screen and the editor is closed).
 */
class ShakeCollector(context: Context, private val onCollect: () -> Unit) : SensorEventListener {
    private val sensors = context.getSystemService(Context.SENSOR_SERVICE) as SensorManager
    private val accelerometer: Sensor? = sensors.getDefaultSensor(Sensor.TYPE_ACCELEROMETER)
    private val gravity = FloatArray(3)
    private var hasGravity = false
    private var reference: FloatArray? = null
    private var lastTrigger = 0L
    private var active = false

    fun start() {
        if (accelerometer == null || active) return
        active = true
        hasGravity = false
        reference = null
        sensors.registerListener(this, accelerometer, SensorManager.SENSOR_DELAY_GAME)
    }

    fun stop() {
        if (!active) return
        active = false
        sensors.unregisterListener(this)
    }

    override fun onSensorChanged(event: SensorEvent) {
        val x = event.values[0]
        val y = event.values[1]
        val z = event.values[2]
        if (!hasGravity) {
            gravity[0] = x; gravity[1] = y; gravity[2] = z
            hasGravity = true
            return
        }
        // Low-pass filter: the slow part of the reading is gravity, the rest is the movement of the hand.
        gravity[0] = GRAVITY_ALPHA * gravity[0] + (1 - GRAVITY_ALPHA) * x
        gravity[1] = GRAVITY_ALPHA * gravity[1] + (1 - GRAVITY_ALPHA) * y
        gravity[2] = GRAVITY_ALPHA * gravity[2] + (1 - GRAVITY_ALPHA) * z
        val lx = x - gravity[0]
        val ly = y - gravity[1]
        val lz = z - gravity[2]
        val movement = sqrt(lx * lx + ly * ly + lz * lz)
        val shake = movement > SHAKE_ACCELERATION

        val g = gravity
        val norm = sqrt(g[0] * g[0] + g[1] * g[1] + g[2] * g[2])
        var tilt = false
        if (norm > 0.5f) {
            val now = floatArrayOf(g[0] / norm, g[1] / norm, g[2] / norm)
            val ref = reference
            if (ref == null) {
                reference = now
            } else {
                val dot = (now[0] * ref[0] + now[1] * ref[1] + now[2] * ref[2]).coerceIn(-1f, 1f)
                val angleDeg = Math.toDegrees(acos(dot.toDouble())).toFloat()
                tilt = angleDeg > TILT_DEGREES
                // Follow slow changes of the grip, so the reference does not go stale.
                if (!tilt && angleDeg < SETTLE_DEGREES) reference = now
            }
        }

        val time = System.currentTimeMillis()
        if ((shake || tilt) && time - lastTrigger > COOLDOWN_MS) {
            lastTrigger = time
            reference = null
            onCollect()
        }
    }

    override fun onAccuracyChanged(sensor: Sensor?, accuracy: Int) = Unit

    private companion object {
        const val GRAVITY_ALPHA = 0.8f
        // m/s^2 of movement beyond gravity: about 1.5 g, a clear shake and not a hand resting on the table.
        const val SHAKE_ACCELERATION = 14.7f
        const val TILT_DEGREES = 50f
        const val SETTLE_DEGREES = 8f
        const val COOLDOWN_MS = 1200L
    }
}
