package com.nuvio.tv

import android.app.Activity
import android.app.UiModeManager
import android.content.Context
import android.content.pm.PackageManager
import android.content.res.Configuration
import android.os.Handler
import android.os.Looper
import android.os.SystemClock
import android.view.InputDevice
import android.view.KeyCharacterMap
import android.view.KeyEvent
import android.view.MotionEvent
import android.widget.EditText
import androidx.core.view.ViewCompat
import androidx.core.view.WindowInsetsCompat
import kotlin.math.abs

/**
 * Activity-local touchscreen remote, modeled on Legacy src/main.c.
 * Never injects input into other apps or intercepts a physical TV remote.
 */
internal class HybridDpadGestures(
    private val activity: Activity,
    private val dispatch: (KeyEvent) -> Boolean
) {
    private val handler = Handler(Looper.getMainLooper())
    private val enabled by lazy {
        val pm = activity.packageManager
        val mode = activity.getSystemService(Context.UI_MODE_SERVICE) as? UiModeManager
        pm.hasSystemFeature(PackageManager.FEATURE_TOUCHSCREEN) &&
            mode?.currentModeType != Configuration.UI_MODE_TYPE_TELEVISION &&
            !pm.hasSystemFeature(PackageManager.FEATURE_LEANBACK_ONLY)
    }
    private var ownsSequence = false
    private var finger = -1
    private var startX = 0f
    private var startY = 0f
    private var tapX = 0f
    private var tapY = 0f
    private var lastTap = 0L
    private var direction = KeyEvent.KEYCODE_UNKNOWN
    private var directionDown = 0L
    private var directionRepeat = 0
    private var okDown = 0L
    private var okRepeat = 0

    private fun now() = SystemClock.uptimeMillis()

    private fun send(code: Int, action: Int, down: Long, repeat: Int = 0, flags: Int = 0) {
        dispatch(KeyEvent(down, now(), action, code, repeat, 0,
            KeyCharacterMap.VIRTUAL_KEYBOARD, 0, flags, InputDevice.SOURCE_DPAD))
    }

    private fun step(code: Int) {
        val t = now()
        send(code, KeyEvent.ACTION_DOWN, t)
        send(code, KeyEvent.ACTION_UP, t)
    }

    private val repeatDirection = object : Runnable {
        override fun run() {
            if (!ownsSequence || finger < 0 || direction == KeyEvent.KEYCODE_UNKNOWN) return
            directionRepeat++
            send(direction, KeyEvent.ACTION_DOWN, directionDown, directionRepeat)
            send(direction, KeyEvent.ACTION_UP, directionDown)
            if (ownsSequence && finger >= 0 && direction != KeyEvent.KEYCODE_UNKNOWN)
                handler.postDelayed(this, 88L)
        }
    }

    private val repeatOk = object : Runnable {
        override fun run() {
            if (!ownsSequence || okDown == 0L) return
            okRepeat++
            send(KeyEvent.KEYCODE_DPAD_CENTER, KeyEvent.ACTION_DOWN, okDown, okRepeat,
                if (okRepeat == 1) KeyEvent.FLAG_LONG_PRESS else 0)
            if (ownsSequence && okDown != 0L) handler.postDelayed(this, 88L)
        }
    }

    private fun stopDirection() {
        handler.removeCallbacks(repeatDirection)
        direction = KeyEvent.KEYCODE_UNKNOWN
        directionDown = 0L
        directionRepeat = 0
    }

    private fun finishOk(cancelled: Boolean) {
        handler.removeCallbacks(repeatOk)
        val down = okDown
        okDown = 0L
        val held = okRepeat > 0
        okRepeat = 0
        if (down != 0L) send(KeyEvent.KEYCODE_DPAD_CENTER, KeyEvent.ACTION_UP, down,
            flags = if (cancelled) KeyEvent.FLAG_CANCELED or
                (if (held) KeyEvent.FLAG_CANCELED_LONG_PRESS else 0) else 0)
    }

    fun cancel() {
        ownsSequence = false
        finger = -1
        lastTap = 0L
        stopDirection()
        finishOk(true)
    }

    private fun keyboardVisible(): Boolean =
        ViewCompat.getRootWindowInsets(activity.window.decorView)
            ?.isVisible(WindowInsetsCompat.Type.ime()) == true

    fun handle(event: MotionEvent): Boolean {
        if (!enabled || !event.isFromSource(InputDevice.SOURCE_TOUCHSCREEN)) return false
        if (event.actionMasked == MotionEvent.ACTION_DOWN) {
            // Keep the IME and conventional Android text editors usable.
            if (keyboardVisible() || activity.currentFocus is EditText) {
                cancel()
                return false
            }
            if (ownsSequence) cancel()
            ownsSequence = true
            finger = event.getPointerId(0)
            startX = event.x / activity.window.decorView.width.coerceAtLeast(1)
            startY = event.y / activity.window.decorView.height.coerceAtLeast(1)
            if (lastTap != 0L && now() - lastTap < 430L &&
                abs(startX - tapX) < .07f && abs(startY - tapY) < .07f) {
                lastTap = 0L
                okDown = now()
                okRepeat = 0
                handler.postDelayed(repeatOk, android.view.ViewConfiguration.getLongPressTimeout().toLong())
                send(KeyEvent.KEYCODE_DPAD_CENTER, KeyEvent.ACTION_DOWN, okDown)
            } else lastTap = 0L
            return true
        }
        if (!ownsSequence) return false
        when (event.actionMasked) {
            MotionEvent.ACTION_POINTER_DOWN, MotionEvent.ACTION_POINTER_UP -> {
                finger = -1
                lastTap = 0L
                stopDirection()
                finishOk(true)
            }
            MotionEvent.ACTION_CANCEL -> cancel()
            MotionEvent.ACTION_MOVE -> {
                val i = event.findPointerIndex(finger)
                if (i >= 0 && okDown == 0L) {
                    val dx = event.getX(i) / activity.window.decorView.width.coerceAtLeast(1) - startX
                    val dy = event.getY(i) / activity.window.decorView.height.coerceAtLeast(1) - startY
                    if (abs(dx) > .048f || abs(dy) > .048f) {
                        val next = if (abs(dx) > abs(dy)) {
                            if (dx > 0) KeyEvent.KEYCODE_DPAD_RIGHT else KeyEvent.KEYCODE_DPAD_LEFT
                        } else {
                            if (dy > 0) KeyEvent.KEYCODE_DPAD_DOWN else KeyEvent.KEYCODE_DPAD_UP
                        }
                        if (direction != next) {
                            stopDirection()
                            direction = next
                            directionDown = now()
                            lastTap = 0L
                            step(next)
                            if (ownsSequence && finger >= 0 && direction == next)
                                handler.postDelayed(repeatDirection, 300L)
                        }
                    }
                }
            }
            MotionEvent.ACTION_UP -> {
                val tap = finger >= 0 && okDown == 0L && direction == KeyEvent.KEYCODE_UNKNOWN
                ownsSequence = false
                finger = -1
                stopDirection()
                if (tap) {
                    lastTap = now()
                    tapX = startX
                    tapY = startY
                } else lastTap = 0L
                finishOk(false)
            }
        }
        return true
    }
}
