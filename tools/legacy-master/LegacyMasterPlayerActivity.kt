package com.nuvio.tv

import android.os.Bundle
import android.view.KeyEvent
import android.view.MotionEvent
import android.view.WindowManager
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.foundation.background
import androidx.core.view.WindowCompat
import androidx.core.view.WindowInsetsCompat
import androidx.core.view.WindowInsetsControllerCompat
import com.nuvio.tv.ui.theme.NuvioTheme
import dagger.hilt.android.AndroidEntryPoint

/** Dedicated, non-exported playback host. It never creates MainActivity,
 * selects a profile, loads the upstream home screen or runs onboarding. */
@AndroidEntryPoint
class LegacyMasterPlayerActivity : ComponentActivity() {
    private var request: HybridPlaybackBridge.Request? = null
    private val dpad by lazy { HybridDpadGestures(this) { dispatchKeyEvent(it) } }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val incoming = HybridPlaybackBridge.take(intent, restoring = savedInstanceState != null)
        if (incoming == null) {
            finish()
            return
        }
        request = incoming
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        WindowCompat.setDecorFitsSystemWindows(window, false)
        WindowInsetsControllerCompat(window, window.decorView).apply {
            systemBarsBehavior = WindowInsetsControllerCompat.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE
            hide(WindowInsetsCompat.Type.systemBars())
        }
        setContent {
            NuvioTheme {
                Box(Modifier.fillMaxSize().background(Color.Black)) {
                    HybridDirectPlayer(incoming) { finishOwnedPlayback() }
                }
            }
        }
    }

    internal fun finishOwnedPlayback(): Boolean {
        val current = request ?: return false
        HybridPlaybackBridge.finish(current.id)
        finish()
        return true
    }

    override fun dispatchTouchEvent(event: MotionEvent): Boolean {
        if (dpad.handle(event)) {
            onUserInteraction()
            return true
        }
        return super.dispatchTouchEvent(event)
    }

    override fun onWindowFocusChanged(hasFocus: Boolean) {
        super.onWindowFocusChanged(hasFocus)
        if (!hasFocus) dpad.cancel()
    }

    override fun onPause() {
        dpad.cancel()
        super.onPause()
    }

    override fun onDestroy() {
        if (!isChangingConfigurations) HybridPlaybackBridge.finish(request?.id)
        super.onDestroy()
    }
}
