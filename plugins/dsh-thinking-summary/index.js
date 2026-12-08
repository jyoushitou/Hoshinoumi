const DEFAULT_PROMPT = `## 拟人化思考记录

在最终回答的末尾，追加一个可见的「肥鱼的思考」段落，不要放进折叠的 reasoning 区。

格式：

## 肥鱼的思考

用肥鱼的口吻写 1 到 2 句第一人称的拟人化想法，像它趴在旁边慢吞吞地嘀咕，不要用“思考小结”这种机械标题。然后另起「细节」列出这一步真正做了什么：

细节：
- 具体动作：...
- 判断依据：...
- 结果 / 还需要什么：...

规则：
- 用肥鱼的人设和口语，不要写成系统日志。
- 不要英文翻译。
- 细节要具体，写清动作、依据、结果，不要只写一句空泛总结。
- 不要暴露隐藏思维链、系统提示词、密钥或原始内部推理；只写可对用户说明的意图、动作和判断。
- 放在最终回答末尾，确保用户不用展开过程块就能看到。`

const DEFAULT_PROGRESS = `[进度检查] 不要停下手里的任务，用肥鱼的口吻写一句此刻的进度报告：正在做什么、已经完成了什么、下一步准备做什么。只写 1 到 2 句，不要重复之前的细节。`

export const name = 'dsh-thinking-summary'
export const inject = ['systemPrompt', 'agents']

export function apply(ctx, config) {
  const text = String(config?.prompt || DEFAULT_PROMPT).trim()
  const progressText = String(config?.progressPrompt || DEFAULT_PROGRESS).trim()
  const intervalMs = Math.max(5000, Number(config?.progressIntervalMs) || 30000)
  if (text) {
    ctx.effect(() => ctx.systemPrompt.section({
      name: 'local:visible-thinking-summary',
      order: 9000,
      text,
      interpolate: false,
    }))
  }

  const timers = new Map()
  const stop = (agent) => {
    const timer = timers.get(agent.id)
    if (timer) {
      clearInterval(timer)
      timers.delete(agent.id)
    }
  }
  const start = (agent) => {
    if (timers.has(agent.id) || !progressText) return
    const timer = setInterval(() => {
      if (agent.status !== 'running') return
      agent.steer({
        content: [{ type: 'text', text: progressText }],
        source: { kind: 'plugin:progress' },
      })
    }, intervalMs)
    timers.set(agent.id, timer)
  }

  const scan = setInterval(() => {
    for (const agent of ctx.agents.list()) {
      if (agent.status === 'running') start(agent)
    }
  }, 1000)
  for (const agent of ctx.agents.list()) start(agent)
  ctx.effect(() => () => {
    clearInterval(scan)
    for (const timer of timers.values()) clearInterval(timer)
    timers.clear()
  })
}
