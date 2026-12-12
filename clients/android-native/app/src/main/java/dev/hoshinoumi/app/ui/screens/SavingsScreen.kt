package dev.hoshinoumi.app.ui.screens

import androidx.compose.animation.core.Animatable
import androidx.compose.animation.core.tween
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
import androidx.compose.runtime.LaunchedEffect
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
import dev.hoshinoumi.app.data.SavingsData
import dev.hoshinoumi.app.ui.components.NaoEase
import dev.hoshinoumi.app.ui.components.NaoField
import dev.hoshinoumi.app.ui.components.NaoFootnote
import dev.hoshinoumi.app.ui.components.NaoPrimaryButton
import dev.hoshinoumi.app.ui.components.PageTitle
import dev.hoshinoumi.app.ui.components.rememberStagger
import dev.hoshinoumi.app.ui.theme.Nao
import java.util.Locale

private val ACCOUNT_NAMES = listOf("银行卡", "微信", "支付宝", "现金")

/** 存钱页：后端无数据时弹「登记初始资金」；有数据直接展示，并保留首次进入动画。 */
@Composable
fun SavingsScreen(data: SavingsData?, loading: Boolean, error: String?, onBack: () -> Unit, onRetry: () -> Unit) {
    var registered by remember { mutableStateOf<List<Pair<String, Long>>?>(null) }
    var showFunds by remember { mutableStateOf(false) }

    val accounts = registered ?: data?.accounts?.map { it.name to it.cents }.orEmpty()
    val totalCents = if (registered != null) registered!!.sumOf { it.second } else (data?.totalCents ?: 0L)
    val isEmpty = registered == null && data != null &&
        data.totalCents == 0L && data.accounts.all { it.cents == 0L } && data.entries.isEmpty()

    LaunchedEffect(data) {
        if (isEmpty) showFunds = true
    }

    val progress = remember { Animatable(0f) }
    LaunchedEffect(data, registered) {
        progress.snapTo(0f)
        progress.animateTo(1f, tween(900, easing = NaoEase))
    }
    val animatedCents = (totalCents * progress.value).toLong()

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
        PageTitle("存钱", "资产总览 / 账户 / 目标 / 流水")

        Box(
            Modifier
                .fillMaxWidth()
                .then(rememberStagger(0))
                .clip(RoundedCornerShape(22.dp))
                .background(Brush.linearGradient(listOf(Nao.Primary, Nao.Primary2)))
                .padding(16.dp),
        ) {
            Column {
                Text("总资产", fontSize = 8.sp, color = Color(0xFFD7E3FF))
                Spacer(Modifier.height(4.dp))
                Text(money(animatedCents), fontSize = 26.sp, fontWeight = FontWeight.Bold, color = Color.White)
                Spacer(Modifier.height(8.dp))
                Row(horizontalArrangement = Arrangement.spacedBy(14.dp)) {
                    Text("账户 ${accounts.size} 个", fontSize = 8.sp, color = Color(0xFFD7E3FF))
                    Text(
                        when {
                            loading -> "读取中…"
                            error != null -> "读取失败 · 点此重试"
                            registered != null -> "初始资金已登记"
                            else -> "数据来自后端"
                        },
                        fontSize = 8.sp,
                        color = Color(0xFFD7E3FF),
                        modifier = Modifier.clip(RoundedCornerShape(6.dp)).clickable { onRetry() },
                    )
                }
            }
        }

        Spacer(Modifier.height(10.dp))
        Row(Modifier.fillMaxWidth().then(rememberStagger(1)), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            StatCard("可用余额", money(accounts.sumOf { it.second }), "活期 + 现金", Modifier.weight(1f))
            StatCard("冻结 / 预留", money(0), "暂无", Modifier.weight(1f))
        }
        Spacer(Modifier.height(8.dp))
        Row(Modifier.fillMaxWidth().then(rememberStagger(2)), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            StatCard("定期 / 基金", money(0), "暂无", Modifier.weight(1f))
            StatCard("本月结余", money(0), "收入 - 支出", Modifier.weight(1f), valueColor = Nao.Mint)
        }

        SectionHead("每月流水", "近 12 个月", 3)
        EmptyCard("▤", "还没有流水", "记一笔之后这里会自动统计", 3)

        SectionHead("钱存在哪", "${accounts.size} 个账户", 4)
        Column(
            Modifier.fillMaxWidth().then(rememberStagger(4)).clip(RoundedCornerShape(18.dp))
                .background(Nao.Surface).border(1.dp, Nao.Line, RoundedCornerShape(18.dp)).padding(horizontal = 13.dp),
        ) {
            if (accounts.isEmpty()) {
                EmptyRow("还没有账户")
            } else {
                accounts.forEachIndexed { index, (name, cents) ->
                    Row(Modifier.fillMaxWidth().padding(vertical = 11.dp), verticalAlignment = Alignment.CenterVertically) {
                        Box(
                            Modifier.size(30.dp).clip(RoundedCornerShape(10.dp)).background(Nao.PrimarySoft),
                            contentAlignment = Alignment.Center,
                        ) { Text("¥", fontSize = 13.sp, color = Nao.Primary) }
                        Spacer(Modifier.width(10.dp))
                        Text(name, fontSize = 10.sp, fontWeight = FontWeight.SemiBold, color = Nao.Text, modifier = Modifier.weight(1f))
                        Text(money(cents), fontSize = 10.sp, fontWeight = FontWeight.SemiBold, color = Nao.Text)
                    }
                    if (index < accounts.lastIndex) Box(Modifier.fillMaxWidth().height(1.dp).background(Nao.Line))
                }
            }
        }

        SectionHead("最近流水", "全部", 5)
        Column(
            Modifier.fillMaxWidth().then(rememberStagger(5)).clip(RoundedCornerShape(18.dp))
                .background(Nao.Surface).border(1.dp, Nao.Line, RoundedCornerShape(18.dp)).padding(horizontal = 13.dp),
        ) {
            val entries = data?.entries.orEmpty()
            if (entries.isEmpty()) {
                EmptyRow("还没有流水记录")
            } else {
                entries.forEachIndexed { index, entry ->
                    Row(Modifier.fillMaxWidth().padding(vertical = 11.dp), verticalAlignment = Alignment.CenterVertically) {
                        Box(
                            Modifier.size(30.dp).clip(RoundedCornerShape(10.dp))
                                .background(if (entry.income) Color(0xFFE9FBF3) else Nao.Surface2),
                            contentAlignment = Alignment.Center,
                        ) { Text(if (entry.income) "+" else "−", fontSize = 13.sp, color = if (entry.income) Nao.Mint else Nao.Text2) }
                        Spacer(Modifier.width(10.dp))
                        Column(Modifier.weight(1f)) {
                            Text(entry.title, fontSize = 10.sp, fontWeight = FontWeight.SemiBold, color = Nao.Text)
                            Text(entry.meta, fontSize = 8.sp, color = Nao.Sub)
                        }
                        Text(entry.amount, fontSize = 10.sp, fontWeight = FontWeight.SemiBold, color = if (entry.income) Nao.Mint else Nao.Text)
                    }
                    if (index < entries.lastIndex) Box(Modifier.fillMaxWidth().height(1.dp).background(Nao.Line))
                }
            }
        }

        NaoFootnote(listOf("金额来自 /api/savings，按账户余额汇总；登记初始资金后以本地结果为准。"))
        Spacer(Modifier.height(16.dp))
    }

    if (showFunds) {
        InitialFundsDialog(
            onDismiss = { showFunds = false },
            onSave = { funds ->
                registered = funds
                showFunds = false
            },
        )
    }
}

@Composable
private fun InitialFundsDialog(onDismiss: () -> Unit, onSave: (List<Pair<String, Long>>) -> Unit) {
    var bank by remember { mutableStateOf("") }
    var wechat by remember { mutableStateOf("") }
    var alipay by remember { mutableStateOf("") }
    var cash by remember { mutableStateOf("") }

    fun cents(v: String): Long = ((v.toDoubleOrNull() ?: 0.0) * 100).toLong()
    val total = cents(bank) + cents(wechat) + cents(alipay) + cents(cash)

    AlertDialog(
        onDismissRequest = onDismiss,
        title = { Text("登记初始资金", fontSize = 15.sp, fontWeight = FontWeight.Bold) },
        text = {
            Column {
                Text(
                    "账本还没有余额。先把各账户现有的钱登记一下，之后所有端都从这里同步。",
                    fontSize = 9.sp, color = Nao.Sub, lineHeight = 14.sp,
                )
                Spacer(Modifier.height(10.dp))
                NaoField("银行卡", bank, { bank = it }, placeholder = "0.00", keyboard = KeyboardType.Decimal)
                Spacer(Modifier.height(7.dp))
                NaoField("微信", wechat, { wechat = it }, placeholder = "0.00", keyboard = KeyboardType.Decimal)
                Spacer(Modifier.height(7.dp))
                NaoField("支付宝", alipay, { alipay = it }, placeholder = "0.00", keyboard = KeyboardType.Decimal)
                Spacer(Modifier.height(7.dp))
                NaoField("现金", cash, { cash = it }, placeholder = "0.00", keyboard = KeyboardType.Decimal)
                Spacer(Modifier.height(10.dp))
                Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceBetween) {
                    Text("合计", fontSize = 9.sp, color = Nao.Sub)
                    Text(money(total), fontSize = 12.sp, fontWeight = FontWeight.Bold, color = Nao.Text)
                }
            }
        },
        confirmButton = {
            TextButton(onClick = {
                onSave(effective(bank, wechat, alipay, cash))
            }) { Text("保存并开始", fontSize = 11.sp) }
        },
        dismissButton = {
            TextButton(onClick = onDismiss) { Text("稍后", fontSize = 11.sp) }
        },
    )
}

private fun effective(bank: String, wechat: String, alipay: String, cash: String): List<Pair<String, Long>> =
    listOf(
        "银行卡" to ((bank.toDoubleOrNull() ?: 0.0) * 100).toLong(),
        "微信" to ((wechat.toDoubleOrNull() ?: 0.0) * 100).toLong(),
        "支付宝" to ((alipay.toDoubleOrNull() ?: 0.0) * 100).toLong(),
        "现金" to ((cash.toDoubleOrNull() ?: 0.0) * 100).toLong(),
    )

private fun money(cents: Long): String = "¥ " + String.format(Locale.US, "%,.2f", cents / 100.0)

@Composable
private fun StatCard(label: String, value: String, caption: String, modifier: Modifier = Modifier, valueColor: Color = Nao.Text) {
    Column(
        modifier.clip(RoundedCornerShape(18.dp)).background(Nao.Surface)
            .border(1.dp, Nao.Line, RoundedCornerShape(18.dp)).padding(13.dp),
    ) {
        Text(label, fontSize = 8.sp, color = Nao.Sub)
        Spacer(Modifier.height(3.dp))
        Text(value, fontSize = 14.sp, fontWeight = FontWeight.Bold, color = valueColor)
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
private fun EmptyCard(icon: String, title: String, caption: String, index: Int) {
    Column(
        Modifier.fillMaxWidth().then(rememberStagger(index)).clip(RoundedCornerShape(18.dp))
            .background(Nao.Surface).border(1.dp, Nao.Line, RoundedCornerShape(18.dp)).padding(vertical = 20.dp),
        horizontalAlignment = Alignment.CenterHorizontally,
    ) {
        Box(Modifier.size(40.dp).clip(CircleShape).background(Nao.PrimarySoft), contentAlignment = Alignment.Center) {
            Text(icon, fontSize = 16.sp, color = Nao.Primary)
        }
        Spacer(Modifier.height(8.dp))
        Text(title, fontSize = 10.sp, fontWeight = FontWeight.Bold, color = Nao.Text)
        Text(caption, fontSize = 8.sp, color = Nao.Sub, modifier = Modifier.padding(top = 3.dp))
    }
}

@Composable
private fun EmptyRow(text: String) {
    Text(text, fontSize = 9.sp, color = Nao.Sub, modifier = Modifier.fillMaxWidth().padding(vertical = 16.dp))
}
