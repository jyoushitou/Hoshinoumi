package dev.hoshinoumi.app.ui.components

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.PathEffect
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.drawscope.rotate
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import dev.hoshinoumi.app.ui.theme.Nao

/** 星轨 logo：四角星 + 斜椭圆轨道，纯 Canvas 绘制，不依赖图片资源。 */
@Composable
fun BrandStar(
    modifier: Modifier = Modifier,
    size: Dp = 24.dp,
    tint: List<Color> = listOf(Color(0xFF5B8CFF), Color(0xFF7EE7FF), Color(0xFFC18CFF)),
) {
    Canvas(modifier.size(size)) {
        val s = this.size.minDimension / 24f
        val cx = this.size.width / 2f
        val cy = this.size.height / 2f
        val brush = Brush.linearGradient(
            colors = tint,
            start = Offset(3 * s, 21 * s),
            end = Offset(21 * s, 3 * s),
        )
        rotate(degrees = -30f, pivot = Offset(cx, cy)) {
            drawOval(
                color = tint.last().copy(alpha = 0.45f),
                topLeft = Offset(cx - 10.2f * s, cy - 3.5f * s),
                size = Size(20.4f * s, 7f * s),
                style = Stroke(width = 1.1f * s),
            )
        }
        val p = Path().apply {
            moveTo(12f * s, 2.1f * s)
            cubicTo(12.62f * s, 8.3f * s, 15.7f * s, 11.38f * s, 21.9f * s, 12f * s)
            cubicTo(15.7f * s, 12.62f * s, 12.62f * s, 15.7f * s, 12f * s, 21.9f * s)
            cubicTo(11.38f * s, 15.7f * s, 8.3f * s, 12.62f * s, 2.1f * s, 12f * s)
            cubicTo(8.3f * s, 11.38f * s, 11.38f * s, 8.3f * s, 12f * s, 2.1f * s)
            close()
        }
        drawPath(p, brush = brush)
    }
}

/** 头像占位：首字。接 QQ 时替换成 AsyncImage。 */
@Composable
fun NaoAvatar(
    text: String,
    modifier: Modifier = Modifier,
    size: Dp = 38.dp,
    colors: List<Color> = listOf(Color(0xFFDBEAFE), Color(0xFF93C5FD)),
    textColor: Color = Color(0xFF1D4ED8),
) {
    Box(
        modifier = modifier
            .size(size)
            .clip(RoundedCornerShape(size / 3 + 4.dp))
            .background(Brush.linearGradient(colors))
            .border(1.dp, Color.White.copy(alpha = 0.6f), RoundedCornerShape(size / 3 + 4.dp)),
        contentAlignment = Alignment.Center,
    ) {
        Text(text, color = textColor, fontSize = (size.value * 0.34f).sp, fontWeight = FontWeight.Bold)
    }
}

@Composable
fun SectionTitle(title: String, trailing: String? = null, onTrailing: (() -> Unit)? = null) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .padding(top = 16.dp, bottom = 8.dp),
        horizontalArrangement = Arrangement.SpaceBetween,
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Text(title, fontSize = 14.sp, fontWeight = FontWeight.Bold, color = Nao.Text)
        if (trailing != null) {
            Text(
                trailing,
                fontSize = 10.sp,
                color = if (onTrailing != null) Nao.Primary else Nao.Sub,
                modifier = if (onTrailing != null) Modifier.clickable { onTrailing() } else Modifier,
            )
        }
    }
}

@Composable
fun NaoCard(
    modifier: Modifier = Modifier,
    padding: Dp = 14.dp,
    onClick: (() -> Unit)? = null,
    content: @Composable () -> Unit,
) {
    val base = modifier
        .fillMaxWidth()
        .clip(RoundedCornerShape(18.dp))
        .background(Nao.Surface)
        .border(1.dp, Nao.Line, RoundedCornerShape(18.dp))
        .let { if (onClick != null) it.clickable { onClick() } else it }
        .padding(padding)
    Box(base) { content() }
}

/** 首页 hero：深蓝→紫渐变 + 白色星标。 */
@Composable
fun HeroCard(title: String, caption: String, onClick: (() -> Unit)? = null) {
    Box(
        modifier = Modifier
            .fillMaxWidth()
            .clip(RoundedCornerShape(24.dp))
            .background(
                Brush.linearGradient(
                    colors = listOf(Nao.HeroStart, Nao.HeroMid, Nao.HeroEnd),
                    start = Offset.Zero,
                    end = Offset(900f, 480f),
                )
            )
            .let { if (onClick != null) it.clickable { onClick() } else it }
            .padding(horizontal = 16.dp, vertical = 14.dp),
    ) {
        Column {
            Text("HOSHINOUMI · HOME", fontSize = 7.5.sp, letterSpacing = 1.2.sp, color = Color(0xFFC7D7FF))
            Spacer(Modifier.height(5.dp))
            Text(title, fontSize = 18.sp, fontWeight = FontWeight.Bold, color = Color.White)
            Spacer(Modifier.height(3.dp))
            Text(caption, fontSize = 9.sp, color = Color(0xFFD7E3FF))
        }
        Box(
            modifier = Modifier
                .align(Alignment.BottomEnd)
                .size(40.dp)
                .clip(RoundedCornerShape(13.dp))
                .background(Color.White.copy(alpha = 0.15f))
                .border(1.dp, Color.White.copy(alpha = 0.25f), RoundedCornerShape(13.dp)),
            contentAlignment = Alignment.Center,
        ) {
            BrandStar(size = 22.dp, tint = listOf(Color.White, Color.White, Color.White))
        }
    }
}

/** 虚线提示条：奈绪一句话。 */
@Composable
fun NaoLine(text: String, modifier: Modifier = Modifier) {
    Box(
        modifier = modifier
            .fillMaxWidth()
            .clip(RoundedCornerShape(12.dp))
            .background(Nao.PrimarySoft.copy(alpha = 0.5f))
            .border(
                1.dp,
                Color(0xFFCFE0FB),
                RoundedCornerShape(12.dp),
            )
            .padding(horizontal = 10.dp, vertical = 8.dp),
    ) {
        Text(text, fontSize = 9.sp, color = Nao.Primary, lineHeight = 14.sp)
    }
}

/** 卡片状小标签 */
@Composable
fun Tag(text: String, color: Color = Nao.Primary, bg: Color = Nao.PrimarySoft) {
    Box(
        Modifier
            .clip(RoundedCornerShape(6.dp))
            .background(bg)
            .padding(horizontal = 6.dp, vertical = 2.dp)
    ) {
        Text(text, fontSize = 8.sp, color = color)
    }
}
