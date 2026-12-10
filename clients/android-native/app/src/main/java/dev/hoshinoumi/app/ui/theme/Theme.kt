package dev.hoshinoumi.app.ui.theme

import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Shapes
import androidx.compose.material3.Typography
import androidx.compose.material3.lightColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp

private val AppColors = lightColorScheme(
    primary = Nao.Primary,
    onPrimary = Nao.Surface,
    secondary = Nao.Primary2,
    tertiary = Nao.Mint,
    background = Nao.Bg,
    onBackground = Nao.Text,
    surface = Nao.Surface,
    onSurface = Nao.Text,
    surfaceVariant = Nao.Surface2,
    onSurfaceVariant = Nao.Text2,
    outline = Nao.Line,
    error = Nao.Rose,
)

private val AppShapes = Shapes(
    extraSmall = RoundedCornerShape(10.dp),
    small = RoundedCornerShape(14.dp),
    medium = RoundedCornerShape(18.dp),
    large = RoundedCornerShape(22.dp),
    extraLarge = RoundedCornerShape(26.dp),
)

/**
 * 跟随系统字体：FontFamily.Default 走平台默认字形。
 * HyperOS 上就是 MiSans，ColorOS 上就是 OPPO Sans，改了系统字体也会跟着变。
 */
val AppFont = FontFamily.Default

/** 直接用 sp/dp 对齐设计稿，Typography 只做兜底。 */
private val AppType = Typography(
    titleLarge = TextStyle(fontFamily = AppFont, fontSize = 26.sp, fontWeight = FontWeight.Bold, letterSpacing = (-0.6).sp),
    titleMedium = TextStyle(fontFamily = AppFont, fontSize = 15.sp, fontWeight = FontWeight.SemiBold),
    bodyLarge = TextStyle(fontFamily = AppFont, fontSize = 13.sp, lineHeight = 19.sp),
    bodyMedium = TextStyle(fontFamily = AppFont, fontSize = 12.sp, lineHeight = 18.sp),
    bodySmall = TextStyle(fontFamily = AppFont, fontSize = 10.sp, lineHeight = 15.sp, color = Nao.Sub),
    labelSmall = TextStyle(fontFamily = AppFont, fontSize = 9.sp, fontWeight = FontWeight.Medium),
)

@Composable
fun NaoTheme(content: @Composable () -> Unit) {
    MaterialTheme(
        colorScheme = AppColors,
        shapes = AppShapes,
        typography = AppType,
        content = content,
    )
}
