package com.nuvio.tv

import android.util.Log
import android.widget.Toast
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.platform.LocalLifecycleOwner
import androidx.hilt.navigation.compose.hiltViewModel
import androidx.lifecycle.Lifecycle
import androidx.navigation.NavType
import androidx.navigation.compose.NavHost
import androidx.navigation.compose.composable
import androidx.navigation.compose.rememberNavController
import androidx.navigation.navArgument
import com.nuvio.tv.ui.components.PlaybackAvailabilityProvider
import com.nuvio.tv.ui.screens.player.PlayerScreen
import com.nuvio.tv.ui.screens.player.PlayerViewModel
import kotlinx.coroutines.delay
import java.net.URLEncoder

/**
 * A private single-destination graph. The existing player gets its normal
 * Hilt ViewModel and SavedStateHandle but no account, profile or home route.
 * Raw stream URLs are passed as argument defaults, not interpolated into a route.
 */
@Composable
internal fun HybridDirectPlayer(request: HybridPlaybackBridge.Request, onExit: () -> Unit) {
    val nav = rememberNavController()
    PlaybackAvailabilityProvider {
        NavHost(navController = nav, startDestination = "hybrid_player") {
            composable(
                route = "hybrid_player",
                arguments = listOf(
                    navArgument("streamUrl") {
                        type = NavType.StringType
                        defaultValue = request.url
                    },
                    navArgument("title") {
                        type = NavType.StringType
                        defaultValue = URLEncoder.encode(request.title.ifBlank { "Hybrid playback" }, "UTF-8")
                    },
                    navArgument("hybridRequestId") {
                        type = NavType.StringType
                        defaultValue = request.id
                    },
                    navArgument("headers") {
                        type = NavType.StringType
                        defaultValue = URLEncoder.encode(org.json.JSONObject(request.headers).toString(), "UTF-8")
                    },
                    navArgument("autoPlayNav") {
                        type = NavType.StringType
                        defaultValue = "false"
                    }
                )
            ) {
                val model: PlayerViewModel = hiltViewModel()
                val lifecycle = LocalLifecycleOwner.current.lifecycle
                val context = LocalContext.current
                LaunchedEffect(model, request.id) {
                    // Compare the actual runtime URL without exposing signed URLs or headers.
                    val matches = model.controller.initialStreamUrl == request.url
                    Log.i("LegacyMaster", "Official controller created: urlPreserved=$matches headerCount=${model.controller.getCurrentHeaders().size}")
                    var foregroundSeconds = 0
                    while (!model.controller.hasRenderedFirstFrame && model.uiState.value.error == null) {
                        delay(1000)
                        if (lifecycle.currentState.isAtLeast(Lifecycle.State.RESUMED)) foregroundSeconds++
                        if (foregroundSeconds >= 60 && !model.controller.hasRenderedFirstFrame &&
                            model.uiState.value.error == null) {
                            Log.w("HybridPlayback", "No first frame after 60 foreground seconds")
                            model.stopAndRelease()
                            Toast.makeText(context, "Stream did not start within 60 seconds. Returned to Legacy.", Toast.LENGTH_LONG).show()
                            onExit()
                            break
                        }
                    }
                }
                LaunchedEffect(model, request.id) {
                    while (true) {
                        val timeline = model.playbackTimeline.value
                        val state = model.uiState.value
                        HybridPlaybackBridge.sample(request.id, timeline.currentPosition, timeline.duration,
                            state.isPlaying && lifecycle.currentState.isAtLeast(Lifecycle.State.RESUMED),
                            model.controller.hasRenderedFirstFrame && !timeline.isLive)
                        delay(500)
                    }
                }
                PlayerScreen(
                    viewModel = model,
                    onBackPress = { _, _, _, _, _ -> onExit() },
                    onPlaybackErrorBack = onExit,
                    onPlaybackEnded = { _, _, _, _ -> onExit() }
                )
            }
        }
    }
}
