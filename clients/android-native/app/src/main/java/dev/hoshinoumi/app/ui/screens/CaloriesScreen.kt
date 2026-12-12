package dev.hoshinoumi.app.ui.screens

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
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import dev.hoshinoumi.app.data.BodyProfile
import dev.hoshinoumi.app.data.BodyStore
import dev.hoshinoumi.app.ui.components.NaoField
import dev.hoshinoumi.app.ui.components.NaoPrimaryButton
import dev.hoshinoumi.app.ui.components.PageTitle
import dev.hoshinoumi.app.ui.components.rememberStagger
import dev.hoshinoumi.app.ui.theme.Nao
import java.util.Locale

/** 健康 / 热量：后端没有身体数据时先登记（现体重 / 目标体重 / 时长）。 */
@Composable
fun CaloriesScreen(onBack: () -> Unit) {
    var profile by remember { mutableStateOf(BodyStore.profile) }
    var showDialog by remember { mutableStateOf(BodyStore.profile == null) }

    val nowKg = profile?.nowKg ?: 0.0
    val goalKg = profile?.goalKg ?: 0.0
    val months = profile?.months ?: 0

    Column(
        Modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(horizontal = 18.dp)
            .padding(bottom = 100.dp),
    ) {
        Text(
            "‹ 生活",
            fontSize = 11.sp,
            color = Nao.Primary,
            modifier = Modifier.padding(top = 14.dp, bottom = 8.dp).clip(RoundedCornerShape(8.dp)).clickable { onBack() },
        )
        PageTitle("健康 / 热量", "基础代谢 / 目标 / 摄入 / 运动")

        // 橙色 hero
        Box(
            Modifier
                .fillMaxWidth()
                .then(rememberStagger(0))
                .clip(RoundedCornerShape(22.dp))
                .background(Brush.linearGradient(listOf(Color(0xFFB23A0B), Color(0xFFF97316))))
                .padding(16.dp),
        ) {
            Column {
                Text("TODAY · 11/19", fontSize = 8.sp, color = Color(0xFFFFE3CF))
                Spacer(Modifier.height(4.dp))
                Text("0", fontSize = 30.sp, fontWeight = FontWeight.Bold, color = Color.White)
                Text("今日摄入 kcal · 目标 1,992 · 剩余 1,992", fontSize = 8.sp, color = Color(0xFFFFE3CF))
                Spacer(Modifier.height(8.dp))
                Text(
                    if (profile == null) "当前 — kg → 目标 — kg · — 个月"
                    else "当前 ${fmt(nowKg)} kg → 目标 ${fmt(goalKg)} kg · $months 个月",
                    fontSize = 8.5.sp,
                    color = Color.White,
                    modifier = Modifier
                        .clip(RoundedCornerShape(8.dp))
                        .clickable { showDialog = true },
                )
            }
        }

        Spacer(Modifier.height(10.dp))
        Row(Modifier.fillMaxWidth().then(rememberStagger(1)), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            StatCard("基础代谢", "2420 kcal", "BMR", Modifier.weight(1f))
            StatCard("每日目标", "1992 kcal", "目标摄入", Modifier.weight(1f))
        }
        Spacer(Modifier.height(8.dp))
        Row(Modifier.fillMaxWidth().then(rememberStagger(2)), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            StatCard("今日摄入", "0 kcal", "饮食记录", Modifier.weight(1f))
            StatCard("运动消耗", "0 kcal", "今日运动", Modifier.weight(1f))
        }
        Spacer(Modifier.height(8.dp))
        Column(
            Modifier.fillMaxWidth().then(rememberStagger(3)).clip(RoundedCornerShape(18.dp))
                .background(Nao.Surface).border(1.dp, Nao.Line, RoundedCornerShape(18.dp)).padding(14.dp),
        ) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Text("剩余", fontSize = 8.sp, color = Nao.Sub, modifier = Modifier.weight(1f))
                Text("1992 kcal", fontSize = 16.sp, fontWeight = FontWeight.Bold, color = Nao.Text)
                Spacer(Modifier.width(8.dp))
                Text("还可摄入", fontSize = 7.5.sp, color = Nao.Sub)
            }
        }

        SectionHead("今日饮食", "0 条", 4)
        EmptyCard("今天还没有记录", 4)
        SectionHead("今日运动", "0 条", 5)
        EmptyCard("今天还没有运动记录", 5)
        Spacer(Modifier.height(16.dp))
    }

    if (showDialog) {
        BodyDialog(
            onDismiss = { showDialog = false },
            onSave = { p ->
                BodyStore.profile = p
                profile = p
                showDialog = false
            },
        )
    }
}

@Composable
private fun BodyDialog(onDismiss: () -> Unit, onSave: (BodyProfile) -> Unit) {
    var now by remember { mutableStateOf("") }
    var goal by remember { mutableStateOf("") }
    var months by remember { mutableStateOf("") }

    AlertDialog(
        onDismissRequest = onDismiss,
        title = { Text("登记身体数据", fontSize = 15.sp, fontWeight = FontWeight.Bold) },
        text = {
            Column {
                Text(
                    "热量目标基于体重和计划时长。登记一次，之后所有端都从这里同步。",
                    fontSize = 9.sp, color = Nao.Sub, lineHeight = 14.sp,
                )
                Spacer(Modifier.height(10.dp))
                NaoField("现体重（kg）", now, { now = it }, placeholder = "60", keyboard = KeyboardType.Decimal)
                Spacer(Modifier.height(7.dp))
                NaoField("目标体重（kg）", goal, { goal = it }, placeholder = "55", keyboard = KeyboardType.Decimal)
                Spacer(Modifier.height(7.dp))
                NaoField("计划时长（月）", months, { months = it }, placeholder = "6", keyboard = KeyboardType.Number)
            }
        },
        confirmButton = {
            TextButton(onClick = {
                onSave(
                    BodyProfile(
                        nowKg = now.toDoubleOrNull() ?: 0.0,
                        goalKg = goal.toDoubleOrNull() ?: 0.0,
                        months = months.toIntOrNull() ?: 0,
                    )
                )
            }) { Text("保存并开始", fontSize = 11.sp) }
        },
        dismissButton = { TextButton(onClick = onDismiss) { Text("稍后", fontSize = 11.sp) } },
    )
}

private fun fmt(v: Double): String = String.format(Locale.US, "%.0f", v)

@Composable
private fun StatCard(label: String, value: String, caption: String, modifier: Modifier = Modifier) {
    Column(
        modifier.clip(RoundedCornerShape(18.dp)).background(Nao.Surface)
            .border(1.dp, Nao.Line, RoundedCornerShape(18.dp)).padding(13.dp),
    ) {
        Text(label, fontSize = 8.sp, color = Nao.Sub)
        Spacer(Modifier.height(3.dp))
        Text(value, fontSize = 14.sp, fontWeight = FontWeight.Bold, color = Nao.Text)
        Spacer(Modifier.height(2.dp))
        Text(caption, fontSize = 7.5.sp, color = Nao.Sub)
    }
}

@Composable
private fun SectionHead(title: String, trailing: String, index: Int) {
    Row(
        Modifier.fillMaxWidth().then(rememberStagger(index)).padding(top = 16.dp, bottom = 9.dp),
        horizontalArrangement = Arrangement.SpaceBetween,
    ) {
        Text(title, fontSize = 12.sp, fontWeight = FontWeight.Bold, color = Nao.Text)
        Text(trailing, fontSize = 9.sp, color = Nao.Sub)
    }
}

@Composable
private fun EmptyCard(text: String, index: Int) {
    Column(
        Modifier.fillMaxWidth().then(rememberStagger(index)).clip(RoundedCornerShape(18.dp))
            .background(Nao.Surface).border(1.dp, Nao.Line, RoundedCornerShape(18.dp)).padding(vertical = 22.dp),
        horizontalAlignment = Alignment.CenterHorizontally,
    ) {
        Text(text, fontSize = 9.sp, color = Nao.Sub)
    }
}
