package dev.hoshinoumi.app.data

/** 骨架阶段全部用假数据，后续接 Proto / HTTP。 */
object Demo {

    data class QuickEntry(val route: String, val glyph: String, val title: String, val caption: String)

    data class Stat(val label: String, val value: String, val caption: String, val route: String)

    data class Todo(val text: String, val meta: String, val done: Boolean)

    data class DayForecast(val label: String, val desc: String, val icon: String, val low: Int, val high: Int)

    data class Metric(val label: String, val value: String, val caption: String)

    data class HourPoint(val label: String, val temp: Int, val icon: String)

    const val USER_NAME = "jyoushitou"
    const val USER_INITIAL = "J"
    const val GREETING = "晚上好，jyoushitou"
    const val DATE_LINE = "11 月 19 日 · 周三 · 第 15 教学周"
    const val HERO_CAPTION = "晚上 7 点有课，概率论考试还有 5 天。"
    const val LAST_MESSAGE = "那很好啊。你上次说怕过不了，我还记着呢。"

    val quickEntries = listOf(
        QuickEntry("companion", "♡", "陪伴", "记忆 / 关系"),
        QuickEntry("life", "⌂", "生活", "钱 / 时间"),
        QuickEntry("tools", "⌘", "工具", "命令 / 定时"),
        QuickEntry("me", "☺︎", "我的", "设置 / 设备"),
        QuickEntry("weather", "☁︎", "天气", "多云 12°"),
        QuickEntry("weekly", "▦", "周计划", "第 15 周"),
    )

    val stats = listOf(
        Stat("记忆", "62", "长期 8", "memory"),
        Stat("关系", "0.82", "熟", "relation"),
        Stat("存钱", "¥12.1k", "目标 60%", "savings"),
    )

    val todos = listOf(
        Todo("上完下午的课", "已完成", true),
        Todo("交数据库实验报告", "今天 23:00", false),
    )

    val exam = Todo("概率论与数理统计", "12 月 20 日 09:00 · 5-420", false)

    val weatherNow = 12
    val weatherDesc = "多云"
    val weatherRange = "8° / 15°"
    val airQuality = "空气优 42"

    val forecasts = listOf(
        DayForecast("今天", "多云", "☁︎", 8, 15),
        DayForecast("明天", "小雨", "☂︎", 9, 13),
        DayForecast("周六", "阴", "☁︎", 8, 14),
    )

    val metrics = listOf(
        Metric("紫外线", "3", "较弱 · 无需防晒"),
        Metric("湿度", "62%", "舒适 · 通风即可"),
        Metric("体感", "10°", "微凉 · 防风保暖"),
        Metric("北风", "2 级", "微风"),
        Metric("日出 / 日落", "06:58", "日落 17:20"),
        Metric("气压", "1019", "hPa · 平稳"),
    )

    val hours = listOf(
        HourPoint("现在", 12, "☁︎"),
        HourPoint("10时", 11, "☁︎"),
        HourPoint("11时", 11, "☁︎"),
        HourPoint("12时", 13, "☁︎"),
        HourPoint("13时", 14, "⛅︎"),
        HourPoint("14时", 15, "☀︎"),
        HourPoint("15时", 15, "☀︎"),
    )

    val lifeTips = listOf(
        "🧥" to "适宜厚外套",
        "🕶" to "无需防晒",
        "🏃" to "宜室内运动",
        "🚗" to "不宜洗车",
        "☂︎" to "有雨带伞",
        "💊" to "极易感冒",
    )
}
