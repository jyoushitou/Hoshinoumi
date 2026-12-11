package dev.hoshinoumi.app.data

import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import org.json.JSONObject
import java.net.HttpURLConnection
import java.net.URL
import java.text.SimpleDateFormat
import java.util.Locale
import java.util.TimeZone

/** 登录会话：host / 端口 / token。后续接 DataStore 持久化。 */
object Session {
    @Volatile var host: String = "10.0.2.2"
    @Volatile var httpPort: String = "27005"
    @Volatile var protoPort: String = "27008"
    @Volatile var token: String = ""
    @Volatile var userId: String = ""
    @Volatile var nickname: String = ""

    val baseUrl: String get() = "http://$host:$httpPort"
}

/** 「我的」卡片的数据：全部来自后端，不再写死。 */
data class ProfileData(
    val name: String,
    val qq: String,
    val chips: List<String>,
    val stats: List<Pair<String, String>>,
    val source: String,
)

data class RecentItem(val title: String, val meta: String, val tag: String)

data class CompanionData(
    val total: Int,
    val longterm: Int,
    val affinity: Double,
    val tier: String,
    val recents: List<RecentItem>,
)

object Api {

    private fun request(path: String, method: String = "GET", body: String? = null): JSONObject {
        val conn = (URL(Session.baseUrl + path).openConnection() as HttpURLConnection).apply {
            requestMethod = method
            connectTimeout = 10000
            readTimeout = 15000
            setRequestProperty("Content-Type", "application/json; charset=utf-8")
            if (Session.token.isNotEmpty()) setRequestProperty("Authorization", "Bearer ${Session.token}")
        }
        if (body != null) {
            conn.doOutput = true
            conn.outputStream.use { it.write(body.toByteArray(Charsets.UTF_8)) }
        }
        val code = conn.responseCode
        val text = (if (code in 200..299) conn.inputStream else conn.errorStream)
            ?.bufferedReader()?.use { it.readText() }.orEmpty()
        conn.disconnect()
        if (code !in 200..299) error("HTTP $code $text")
        return JSONObject(text)
    }

    /** owner secret 登录（本地开发用），返回 access token。 */
    suspend fun loginSecret(secret: String, deviceId: String): Boolean = withContext(Dispatchers.IO) {
        val obj = request(
            "/api/login",
            "POST",
            JSONObject().put("secret", secret).put("device_id", deviceId).toString(),
        )
        val data = obj.optJSONObject("data") ?: return@withContext false
        Session.token = data.optString("access")
        Session.userId = data.optString("user_id")
        true
    }

    /** QQ + 密码 / setup code 登录。 */
    suspend fun loginPassword(userId: String, password: String, code: String, deviceId: String): Boolean =
        withContext(Dispatchers.IO) {
            val body = JSONObject().put("user_id", userId).put("device_id", deviceId)
            if (password.isNotEmpty()) body.put("password", password)
            if (code.isNotEmpty()) body.put("setup_code", code)
            val obj = request("/api/login", "POST", body.toString())
            val data = obj.optJSONObject("data") ?: return@withContext false
            Session.token = data.optString("access")
            Session.userId = data.optString("user_id")
            true
        }

    /** 拉「我的」页需要的全部数据，任一失败整体失败，UI 回退到本地示例。 */
    suspend fun fetchProfile(): ProfileData = withContext(Dispatchers.IO) {
        val status = request("/api/status")
        val memory = request("/api/memory")
        val relation = request("/api/relation")
        val users = runCatching { request("/api/users") }.getOrNull()

        val memStats = memory.optJSONObject("stats")
        val total = memStats?.optInt("total") ?: 0
        val longterm = memStats?.optInt("longterm") ?: 0
        val affinity = relation.optDouble("affinity", 0.0)
        val tier = relation.optString("tier")
        val schema = status.optString("schema")
        val version = status.optString("version")
        val qq = Session.userId.ifEmpty { status.optString("master_qq") }

        var name = Session.nickname.ifEmpty { "owner" }
        var companionDays = 0L
        val arr = users?.optJSONArray("data")
        if (arr != null) {
            for (i in 0 until arr.length()) {
                val u = arr.optJSONObject(i) ?: continue
                if (u.optString("id") == qq) {
                    name = u.optString("nickname").ifEmpty { u.optString("name") }
                    companionDays = daysSince(u.optString("created_at"))
                }
            }
        }
        if (companionDays <= 0) companionDays = status.optLong("uptime_seconds") / 86400

        ProfileData(
            name = name,
            qq = qq,
            chips = listOf("Qt 35.13.4.1", "Proto ${Session.protoPort}", "schema $schema"),
            stats = listOf(
                "记忆" to total.toString(),
                "关系" to String.format(Locale.US, "%.2f", affinity),
                "长期" to longterm.toString(),
                "陪伴" to "${companionDays}d",
            ),
            source = "${Session.host}:${Session.httpPort} · $version" + if (tier.isNotEmpty()) " · $tier" else "",
        )
    }

    /** 陪伴页「最近」：取后端最新记忆，最多 limit 条。 */
    suspend fun fetchRecents(limit: Int = 3): List<RecentItem> = withContext(Dispatchers.IO) {
        val memory = request("/api/memory")
        val arr = memory.optJSONArray("items") ?: return@withContext emptyList()
        val out = ArrayList<RecentItem>()
        for (i in 0 until minOf(limit, arr.length())) {
            val item = arr.optJSONObject(i) ?: continue
            val content = item.optString("content").replace("\n", " ").trim()
            if (content.isEmpty()) continue
            val tags = item.optJSONArray("tags")
            val tag = tags?.optString(0)?.takeIf { it.isNotBlank() } ?: when (item.optString("kind")) {
                "life" -> "生活"
                "study" -> "学习"
                "work" -> "工作"
                "chat" -> "对话"
                else -> "记忆"
            }
            val longterm = item.optBoolean("longterm")
            val raw = item.optString("created_at")
            val short = if (raw.length >= 10) raw.substring(5, 10).replace("-", "/") else ""
            val meta = buildString {
                append(if (longterm) "长期记忆" else "记忆")
                if (short.isNotEmpty()) append(" · ").append(short)
            }
            val title = if (content.length > 18) content.take(18) + "…" else content
            out.add(RecentItem(title, meta, tag))
        }
        out
    }

    /** 陪伴页：记忆统计 + 关系值 + 最近记忆，一次拉齐。 */
    suspend fun fetchCompanion(): CompanionData = withContext(Dispatchers.IO) {
        val memory = request("/api/memory")
        val relation = runCatching { request("/api/relation") }.getOrNull()
        val stats = memory.optJSONObject("stats")
        val total = stats?.optInt("total") ?: 0
        val longterm = stats?.optInt("longterm") ?: 0
        val affinity = relation?.optDouble("affinity", 0.0) ?: 0.0
        val tier = relation?.optString("tier").orEmpty()
        val arr = memory.optJSONArray("items")
        val recents = ArrayList<RecentItem>()
        if (arr != null) {
            for (i in 0 until minOf(3, arr.length())) {
                val item = arr.optJSONObject(i) ?: continue
                val content = item.optString("content").replace("\n", " ").trim()
                if (content.isEmpty()) continue
                val tags = item.optJSONArray("tags")
                val tag = tags?.optString(0)?.takeIf { it.isNotBlank() } ?: when (item.optString("kind")) {
                    "life" -> "生活"
                    "study" -> "学习"
                    "work" -> "工作"
                    "chat" -> "对话"
                    else -> "记忆"
                }
                val lt = item.optBoolean("longterm")
                val raw = item.optString("created_at")
                val short = if (raw.length >= 10) raw.substring(5, 10).replace("-", "/") else ""
                val meta = buildString {
                    append(if (lt) "长期记忆" else "记忆")
                    if (short.isNotEmpty()) append(" · ").append(short)
                }
                val title = if (content.length > 18) content.take(18) + "…" else content
                recents.add(RecentItem(title, meta, tag))
            }
        }
        CompanionData(total, longterm, affinity, tier, recents)
    }

    /** 生活页「今日」：结余 / 下一节课 / 状态。 */
    suspend fun fetchLifeRecents(): List<RecentItem> = withContext(Dispatchers.IO) {
        val out = ArrayList<RecentItem>()

        runCatching { request("/api/savings") }.getOrNull()?.let { savings ->
            val cents = savings.optLong("total_cents")
            val yuan = String.format(Locale.US, "%.2f", cents / 100.0)
            out.add(RecentItem("本月结余", "收入 - 支出 · ¥$yuan", "存钱"))
        }
        runCatching { request("/api/weekly-plan") }.getOrNull()?.let { plan ->
            val courses = plan.optJSONArray("courses")
            if (courses != null && courses.length() > 0) {
                val course = courses.optJSONObject(0)
                val name = course?.optString("name")?.takeIf { it.isNotBlank() }
                    ?: course?.optString("title")?.takeIf { it.isNotBlank() }
                    ?: "下一节课"
                val room = course?.optString("room").orEmpty()
                val time = course?.optString("time").orEmpty()
                out.add(RecentItem(name, listOf(room, time).filter { it.isNotBlank() }.joinToString(" · ").ifBlank { "本周课表" }, "课程"))
            } else {
                out.add(RecentItem("本周没有排课", "周计划 · 第 ${plan.optInt("week", 1)} 周", "课程"))
            }
        }
        runCatching { request("/api/state") }.getOrNull()?.let { state ->
            val data = state.optJSONObject("data")
            if (data != null) {
                val relation = data.optDouble("relation", 0.0)
                out.add(RecentItem("今日状态", String.format(Locale.US, "关系 %.2f · 心情平稳", relation), "状态"))
            }
        }
        out
    }

    /** 工具页「最近使用」：定时任务 + 命令数量。 */
    suspend fun fetchToolRecents(): List<RecentItem> = withContext(Dispatchers.IO) {
        val out = ArrayList<RecentItem>()
        runCatching { request("/api/cron") }.getOrNull()?.let { cron ->
            val arr = cron.optJSONArray("data")
            if (arr != null) {
                for (i in 0 until minOf(2, arr.length())) {
                    val task = arr.optJSONObject(i) ?: continue
                    val raw = task.optString("content").removePrefix("scene:")
                    val next = task.optString("next_ts")
                    val whenText = if (next.length >= 16) "下次 ${next.substring(5, 16)}" else "已启用"
                    out.add(RecentItem(raw.ifBlank { "定时任务" }, "$whenText · ${if (task.optBoolean("enabled")) "已启用" else "已暂停"}", "定时"))
                }
            }
        }
        runCatching { request("/api/commands") }.getOrNull()?.let { cmds ->
            val count = cmds.optInt("count")
            out.add(RecentItem("命令面板", "$count 个命令", "命令"))
        }
        out
    }

    /** 健康检查（登录前试连）。 */
    suspend fun ping(): Boolean = withContext(Dispatchers.IO) {
        runCatching { request("/api/health") }.isSuccess
    }

    fun daysSince(raw: String): Long {
        if (raw.isBlank()) return 0
        val fmt = SimpleDateFormat("yyyy-MM-dd HH:mm:ss", Locale.US).apply {
            timeZone = TimeZone.getTimeZone("Asia/Shanghai")
        }
        val then = runCatching { fmt.parse(raw) }.getOrNull() ?: return 0
        return (System.currentTimeMillis() - then.time) / 86_400_000L
    }
}
