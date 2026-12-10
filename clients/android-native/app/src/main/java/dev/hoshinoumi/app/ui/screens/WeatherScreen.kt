package dev.hoshinoumi.app.ui.screens

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import dev.hoshinoumi.app.data.Demo
import dev.hoshinoumi.app.ui.components.NaoLine
import dev.hoshinoumi.app.ui.components.SectionTitle
import dev.hoshinoumi.app.ui.theme.Nao

@Composable
fun WeatherScreen(onBack: () -> Unit) {
    Box(
        Modifier
            .fillMaxSize()
            .background(
                Brush.verticalGradient(
                    listOf(Nao.SkyTop, Nao.SkyMid, Nao.SkyLow, Nao.Bg)
                )
            )
    ) {
        Column(
            Modifier
                .fillMaxSize()
                .verticalScroll(rememberScrollState())
                .padding(horizontal = 18.dp)
                .padding(bottom = 100.dp),
        ) {
            Spacer(Modifier.height(8.dp))
            Text("‹ 首页", fontSize = 11.sp, color = Color(0xFF1D3350), modifier = Modifier.clickable { onBack() })
            Spacer(Modifier.height(10.dp))
            Text("南昌 · 红谷滩 · 09:07 更新", fontSize = 9.sp, color = Color(0xFF33507A))
            Row(verticalAlignment = Alignment.Bottom) {
                Text(
                    "12",
                    fontSize = 74.sp,
                    fontWeight = FontWeight.Light,
                    letterSpacing = (-4).sp,
                    color = Color(0xFF12243D),
                )
                Text("°", fontSize = 34.sp, color = Color(0xFF12243D), modifier = Modifier.padding(bottom = 34.dp))
            }
            Text("多云　最高 15°　最低 8°", fontSize = 10.sp, color = Color(0xFF2C4666))
            Spacer(Modifier.height(8.dp))
            Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                WeatherPill("🍃 ${Demo.airQuality}")
                WeatherPill("▶ 天气预报")
            }

            Spacer(Modifier.height(10.dp))
            GlassCard {
                Demo.forecasts.forEach { day ->
                    Row(
                        Modifier
                            .fillMaxWidth()
                            .padding(vertical = 7.dp),
                        verticalAlignment = Alignment.CenterVertically,
                    ) {
                        Text(day.label, fontSize = 9.sp, color = Color(0xFF16283F), modifier = Modifier.width(32.dp))
                        Text(day.icon, fontSize = 12.sp, modifier = Modifier.width(20.dp))
                        Text(day.desc, fontSize = 8.sp, color = Color(0xFF3D5A7D), modifier = Modifier.width(40.dp))
                        Box(
                            Modifier
                                .weight(1f)
                                .height(4.dp)
                                .clip(RoundedCornerShape(4.dp))
                                .background(Color(0x1A182842)),
                        ) {
                            Box(
                                Modifier
                                    .fillMaxWidth(0.45f)
                                    .height(4.dp)
                                    .padding(start = 12.dp)
                                    .clip(RoundedCornerShape(4.dp))
                                    .background(Brush.horizontalGradient(listOf(Color(0xFF7FB3F0), Color(0xFF3B82F6)))),
                            )
                        }
                        Spacer(Modifier.width(8.dp))
                        Text("${day.low}° / ${day.high}°", fontSize = 9.sp, color = Color(0xFF16283F))
                    }
                }
            }

            Spacer(Modifier.height(9.dp))
            GlassCard {
                HourCurve()
                Spacer(Modifier.height(4.dp))
                Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceBetween) {
                    Demo.hours.forEach { h ->
                        Column(horizontalAlignment = Alignment.CenterHorizontally) {
                            Text(h.icon, fontSize = 11.sp, color = Color(0xFF2C4666))
                            Text("${h.temp}°", fontSize = 7.sp, color = Color(0xFF4A6688))
                        }
                    }
                }
            }

            Row(
                Modifier
                    .fillMaxWidth()
                    .padding(top = 9.dp),
                horizontalArrangement = Arrangement.spacedBy(8.dp),
            ) {
                Column(Modifier.weight(1f), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    Demo.metrics.filterIndexed { i, _ -> i % 2 == 0 }.forEach { metric ->
                        MetricTile(metric.label, metric.value, metric.caption)
                    }
                }
                Column(Modifier.weight(1f), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    Demo.metrics.filterIndexed { i, _ -> i % 2 == 1 }.forEach { metric ->
                        MetricTile(metric.label, metric.value, metric.caption)
                    }
                }
            }

            SectionTitle("生活建议", "6 项")
            Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                Demo.lifeTips.chunked(3).forEach { row ->
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        row.forEach { (icon, label) ->
                            Column(
                                Modifier
                                    .weight(1f)
                                    .clip(RoundedCornerShape(16.dp))
                                    .background(Color.White.copy(alpha = 0.6f))
                                    .border(1.dp, Color.White.copy(alpha = 0.75f), RoundedCornerShape(16.dp))
                                    .padding(vertical = 11.dp),
                                horizontalAlignment = Alignment.CenterHorizontally,
                            ) {
                                Text(icon, fontSize = 16.sp)
                                Spacer(Modifier.height(4.dp))
                                Text(label, fontSize = 7.5.sp, color = Color(0xFF33507A))
                            }
                        }
                    }
                }
            }

            Spacer(Modifier.height(12.dp))
            NaoLine("奈绪：降温了，出门加件外套。周五有雨，记得带伞。")
            Spacer(Modifier.height(8.dp))
        }
    }
}

@Composable
private fun WeatherPill(text: String) {
    Box(
        Modifier
            .clip(CircleShape)
            .background(Color.White.copy(alpha = 0.55f))
            .border(1.dp, Color.White.copy(alpha = 0.75f), CircleShape)
            .padding(horizontal = 9.dp, vertical = 5.dp)
    ) { Text(text, fontSize = 8.sp, color = Color(0xFF1D3350)) }
}

@Composable
private fun GlassCard(content: @Composable () -> Unit) {
    Box(
        Modifier
            .fillMaxWidth()
            .clip(RoundedCornerShape(20.dp))
            .background(Color.White.copy(alpha = 0.62f))
            .border(1.dp, Color.White.copy(alpha = 0.8f), RoundedCornerShape(20.dp))
            .padding(12.dp)
    ) { Column { content() } }
}

@Composable
private fun MetricTile(label: String, value: String, caption: String) {
    Column(
        Modifier
            .fillMaxWidth()
            .clip(RoundedCornerShape(16.dp))
            .background(Color.White.copy(alpha = 0.62f))
            .border(1.dp, Color.White.copy(alpha = 0.8f), RoundedCornerShape(16.dp))
            .padding(11.dp),
    ) {
        Text(label, fontSize = 8.sp, color = Color(0xFF3D5A7D))
        Text(value, fontSize = 19.sp, fontWeight = FontWeight.Light, color = Color(0xFF12243D))
        Text(caption, fontSize = 7.sp, color = Color(0xFF4A6688))
    }
}

/** 逐小时温度曲线 */
@Composable
private fun HourCurve() {
    Canvas(Modifier.fillMaxWidth().height(58.dp)) {
        val pts = listOf(0.68f, 0.66f, 0.66f, 0.52f, 0.42f, 0.3f, 0.26f)
        val stepX = size.width / (pts.size - 1)
        val path = Path()
        pts.forEachIndexed { i, v ->
            val x = i * stepX
            val y = size.height * v
            if (i == 0) path.moveTo(x, y) else path.lineTo(x, y)
        }
        drawPath(
            path,
            brush = Brush.horizontalGradient(listOf(Color(0xFF8FC0F5), Color(0xFF2F74E0))),
            style = Stroke(width = 2.4.dp.toPx(), cap = StrokeCap.Round),
        )
        drawCircle(Color.White, radius = 3.4.dp.toPx(), center = Offset(stepX * 3, size.height * pts[3]))
        drawCircle(
            Color(0xFF2F74E0),
            radius = 3.4.dp.toPx(),
            center = Offset(stepX * 3, size.height * pts[3]),
            style = Stroke(width = 1.8.dp.toPx()),
        )
    }
}
