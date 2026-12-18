package com.mochi.companion.data

import android.content.Context
import android.hardware.Sensor
import android.hardware.SensorEvent
import android.hardware.SensorEventListener
import android.hardware.SensorManager
import kotlin.math.abs

class PhoneTiltController(
    context: Context,
    private val onTiltSample: (x: Float, y: Float) -> Unit
) : SensorEventListener {

    private val sensorManager =
        context.applicationContext.getSystemService(Context.SENSOR_SERVICE) as? SensorManager
    private val tiltSensor: Sensor? =
        sensorManager?.getDefaultSensor(Sensor.TYPE_GRAVITY)
            ?: sensorManager?.getDefaultSensor(Sensor.TYPE_ACCELEROMETER)

    val isAvailable: Boolean get() = tiltSensor != null

    private var active = false
    private var calibrated = false
    private var zeroX = 0f
    private var zeroY = 0f
    private var smoothX = 0f
    private var smoothY = 0f
    private var sensitivity = 1.15f
    private var lastEmitMs = 0L

    fun setSensitivity(value: Float) {
        sensitivity = value.coerceIn(0.5f, 2.0f)
    }

    fun recenter() {
        calibrated = false
        smoothX = 0f
        smoothY = 0f
    }

    fun start(): Boolean {
        val sensor = tiltSensor ?: return false
        if (active) return true
        calibrated = false
        smoothX = 0f
        smoothY = 0f
        lastEmitMs = 0L
        active = sensorManager?.registerListener(this, sensor, SensorManager.SENSOR_DELAY_GAME) == true
        return active
    }

    fun stop() {
        if (!active) return
        active = false
        sensorManager?.unregisterListener(this)
    }

    override fun onSensorChanged(event: SensorEvent) {
        // Portrait orientation: tilting phone right lowers +X (negate for intuitive +X=right)
        val rawX = -event.values[0]
        val rawY = event.values[1]

        if (!calibrated) {
            zeroX = rawX
            zeroY = rawY
            calibrated = true
            return
        }

        // Neutral holding-angle calibrated delta (+/- 4.2 m/s^2 maps to +/-1.0 at 1.0x sensitivity)
        val dx = ((rawX - zeroX) / 4.2f) * sensitivity
        val dy = ((rawY - zeroY) / 4.2f) * sensitivity

        smoothX += (dx - smoothX) * 0.28f
        smoothY += (dy - smoothY) * 0.28f

        val outX = if (abs(smoothX) < 0.05f) 0f else smoothX.coerceIn(-1f, 1f)
        val outY = if (abs(smoothY) < 0.05f) 0f else smoothY.coerceIn(-1f, 1f)

        val now = System.currentTimeMillis()
        if (now - lastEmitMs >= 33L) {
            lastEmitMs = now
            onTiltSample(outX, outY)
        }
    }

    override fun onAccuracyChanged(sensor: Sensor?, accuracy: Int) {}
}
