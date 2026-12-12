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
import dev.hoshinoumi.app.ui.components.PageTitle
import dev.hoshinoumi.app.ui.components.rememberStagger
import dev.hoshinoumi.app.ui.theme.Nao
import java.util.Locale
import kotlin.math.max
import kotlin.math.roundToInt

/** 健康 / 热量：BMR 按 Mifflin-St Jeor 公式从身体数据算，不再写死。 */
@Composable
fun CaloriesScreen(onBack: () -> Unit) {
    var profile by remember { mutableStateOf(BodyStore.profile) }
    var showDialog by remember { mutableStateOf(BodyStore.profile == null) }

    val bmr = profile?.let { calcBmr(it) } ?: 0
    val target = profile?.let { calcTarget(it) } ?: 0
    val intake = 0
    val remain = max(0, target - intake)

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
                Text("$intake", fontSize = 30.sp, fontWeight = FontWeight.Bold, color = Color.White)
                Text(
                    if (target == 0) "今日摄入 kcal · 目标 — · 剩余 —"
                    else "今日摄入 kcal · 目标 ${fmtInt(target)} · 剩余 ${fmtInt(remain)}",
                    fontSize = 8.sp,
                    color = Color(0xFFFFE3CF),
                )
                Spacer(Modifier.height(8.dp))
                Text(
                    if (profile == null) "当前 — kg → 目标 — kg · — 个月"
                    else "当前 ${fmt(profile!!.nowKg)} kg → 目标 ${fmt(profile!!.goalKg)} kg · ${profile!!.months} 个月",
                    fontSize = 8.5.sp,
                    color = Color.White,
                    modifier = Modifier.clip(RoundedCornerShape(8.dp)).clickable { showDialog = true },
                )
            }
        }

        Spacer(Modifier.height(10.dp))
        Row(Modifier.fillMaxWidth().then(rememberStagger(1)), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            StatCard("基础代谢", if (bmr == 0) "— kcal" else "$bmr kcal", "BMR", Modifier.weight(1f))
            StatCard("每日目标", if (target == 0) "— kcal" else "$target kcal", "目标摄入", Modifier.weight(1f))
        }
        Spacer(Modifier.height(8.dp))
        Row(Modifier.fillMaxWidth().then(rememberStagger(2)), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            StatCard("今日摄入", "$intake kcal", "饮食记录", Modifier.weight(1f))
            StatCard("运动消耗", "0 kcal", "今日运动", Modifier.weight(1f))
        }
        Spacer(Modifier.height(8.dp))
        Column(
            Modifier.fillMaxWidth().then(rememberStagger(3)).clip(RoundedCornerShape(18.dp))
                .background(Nao.Surface).border(1.dp, Nao.Line, RoundedCornerShape(18.dp)).padding(14.dp),
        ) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Text("剩余", fontSize = 8.sp, color = Nao.Sub, modifier = Modifier.weight(1f))
                Text(if (remain == 0) "— kcal" else "$remain kcal", fontSize = 16.sp, fontWeight = FontWeight.Bold, color = Nao.Text)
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
            initial = BodyStore.profile,
            onDismiss = { showDialog = false },
            onSave = { p ->
                BodyStore.profile = p
                profile = p
                showDialog = false
            },
        )
    }
}

/** Mifflin-St Jeor：10W + 6.25H − 5A + (男 +5 / 女 −161)。 */
fun calcBmr(p: BodyProfile): Int {
    if (p.nowKg <= 0 || p.heightCm <= 0 || p.age <= 0) return 0
    return (10 * p.nowKg + 6.25 * p.heightCm - 5 * p.age + if (p.male) 5 else -161).roundToInt()
}

/** 每日目标 = BMR×1.2 − 减重日均缺口，下限 1200。 */
fun calcTarget(p: BodyProfile): Int {
    val bmr = calcBmr(p)
    if (bmr == 0) return 0
    val tdee = bmr * 1.2
    val diff = max(0.0, p.nowKg - p.goalKg)
    val deficit = if (p.months > 0) diff * 7700 / (p.months * 30.0) else 0.0
    return max(1200.0, tdee - deficit).roundToInt()
}

@Composable
private fun BodyDialog(initial: BodyProfile?, onDismiss: () -> Unit, onSave: (BodyProfile) -> Unit) {
    var now by remember { mutableStateOf(initial?.nowKg?.takeIf { it > 0 }?.let { fmt(it) } ?: "") }
    var goal by remember { mutableStateOf(initial?.goalKg?.takeIf { it > 0 }?.let { fmt(it) } ?: "") }
    var height by remember { mutableStateOf(initial?.heightCm?.takeIf { it > 0 }?.toString() ?: "") }
    var age by remember { mutableStateOf(initial?.age?.takeIf { it > 0 }?.toString() ?: "") }
    var months by remember { mutableStateOf(initial?.months?.takeIf { it > 0 }?.toString() ?: "") }
    var male by remember { mutableStateOf(initial?.male ?: true) }

    fun preview(): Pair<Int, Int> {
        val p = BodyProfile(
            nowKg = now.toDoubleOrNull() ?: 0.0,
            goalKg = goal.toDoubleOrNull() ?: 0.0,
            months = months.toIntOrNull() ?: 0,
            heightCm = height.toIntOrNull() ?: 0,
            age = age.toIntOrNull() ?: 0,
            male = male,
        )
        return calcBmr(p) to calcTarget(p)
    }

    val (bmrPreview, targetPreview) = preview()

    AlertDialog(
        onDismissRequest = onDismiss,
        title = { Text("登记身体数据", fontSize = 15.sp, fontWeight = FontWeight.Bold) },
        text = {
            Column {
                Text(
                    "BMR 由体重、身高、年龄、性别算出；目标再按减重速度和时长折算。",
                    fontSize = 9.sp, color = Nao.Sub, lineHeight = 14.sp,
                )
                Spacer(Modifier.height(10.dp))
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    Box(Modifier.weight(1f)) {
                        NaoField("现体重（kg）", now, { now = it }, placeholder = "110", keyboard = KeyboardType.Decimal)
                    }
                    Box(Modifier.weight(1f)) {
                        NaoField("目标体重（kg）", goal, { goal = it }, placeholder = "70", keyboard = KeyboardType.Decimal)
                    }
                }
                Spacer(Modifier.height(7.dp))
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    Box(Modifier.weight(1f)) {
                        NaoField("身高（cm）", height, { height = it }, placeholder = "170", keyboard = KeyboardType.Number)
                    }
                    Box(Modifier.weight(1f)) {
                        NaoField("年龄", age, { age = it }, placeholder = "20", keyboard = KeyboardType.Number)
                    }
                }
                Spacer(Modifier.height(7.dp))
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically) {
                    Box(Modifier.weight(1f)) {
                        NaoField("计划时长（月）", months, { months = it }, placeholder = "24", keyboard = KeyboardType.Number)
                    }
                    Box(Modifier.weight(1f)) {
                        Column {
                            Text("性别", fontSize = 8.sp, color = Nao.Sub, modifier = Modifier.padding(bottom = 5.dp))
                            Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                                SexChip("男", male) { male = true }
                                SexChip("女", !male) { male = false }
                            }
                        }
                    }
                }
                Spacer(Modifier.height(10.dp))
                Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceBetween) {
                    Text("基础代谢", fontSize = 9.sp, color = Nao.Sub)
                    Text(
                        if (bmrPreview == 0) "登记后自动计算" else "BMR $bmrPreview · 目标 $targetPreview kcal/天",
                        fontSize = 10.sp, fontWeight = FontWeight.Bold, color = Nao.Text,
                    )
                }
            }
        },
        confirmButton = {
            TextButton(onClick = {
                onSave(
                    BodyProfile(
                        nowKg = now.toDoubleOrNull() ?: 0.0,
                        goalKg = goal.toDoubleOrNull() ?: 0.0,
                        months = months.toIntOrNull() ?: 0,
                        heightCm = height.toIntOrNull() ?: 0,
                        age = age.toIntOrNull() ?: 0,
                        male = male,
                    )
                )
            }) { Text("保存并开始", fontSize = 11.sp) }
        },
        dismissButton = { TextButton(onClick = onDismiss) { Text("稍后", fontSize = 11.sp) } },
    )
}

@Composable
private fun SexChip(label: String, selected: Boolean, onClick: () -> Unit) {
    Box(
        Modifier
            .height(32.dp)
            .clip(RoundedCornerShape(10.dp))
            .background(if (selected) Nao.Primary else Color.White)
            .border(1.dp, if (selected) Nao.Primary else Nao.Line, RoundedCornerShape(10.dp))
            .clickable { onClick() }
            .padding(horizontal = 14.dp),
        contentAlignment = Alignment.Center,
    ) {
        Text(label, fontSize = 9.sp, color = if (selected) Color.White else Nao.Text2)
    }
}

private fun fmt(v: Double): String = if (v % 1.0 == 0.0) v.toInt().toString() else String.format(Locale.US, "%.1f", v)

private fun fmtInt(v: Int): String = String.format(Locale.US, "%,d", v)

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
