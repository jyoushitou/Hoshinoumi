package dev.hoshinoumi.app.ui.components

import androidx.compose.animation.core.Animatable
import androidx.compose.animation.core.CubicBezierEasing
import androidx.compose.animation.core.tween
import androidx.compose.foundation.layout.ColumnScope
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.remember
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.drawWithContent
import androidx.compose.ui.graphics.graphicsLayer
import androidx.compose.ui.unit.dp
import kotlinx.coroutines.delay

/** 设计稿 --ease = cubic-bezier(.22, 1, .36, 1) */
val NaoEase = CubicBezierEasing(0.22f, 1f, 0.36f, 1f)

/**
 * 逐行弹出：每行延迟 index * [step]ms 后开始，
 * 同时做 0→1 透明度 + 14dp 上浮，时长 [duration]。
 */
@Composable
fun rememberStagger(
    index: Int,
    step: Int = 70,
    duration: Int = 420,
    offsetDp: Int = 14,
): Modifier {
    val progress = remember { Animatable(0f) }
    LaunchedEffect(index) {
        delay((index * step).toLong())
        progress.animateTo(1f, tween(duration, easing = NaoEase))
    }
    return Modifier.graphicsLayer {
        alpha = progress.value
        translationY = (1f - progress.value) * offsetDp.dp.toPx()
    }
}
