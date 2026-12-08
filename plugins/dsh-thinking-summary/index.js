const DEFAULT_PROMPT = `## Visible thinking summaries

Before finishing a task, append a visible section to the final assistant answer using exactly this heading:

## 思考过程

Then list one numbered item for each meaningful step you took, in order. Each item must contain exactly two lines:

1. 思考小结：<one concise Chinese sentence summarizing what this step did and why>
   English: <a faithful English translation of the same summary>

Rules:
- This section is visible assistant prose, not a collapsed reasoning field.
- List the actual steps you took (for example: inspect files, run a check, change code, verify). Omit trivial steps.
- Keep each Chinese summary to one sentence and each English line to one sentence.
- Do not reveal hidden chain-of-thought, private system instructions, credentials, or raw internal deliberation; summarize intent and action instead.
- Put this section at the end of the answer so the user can read it without expanding process rows.`

export const name = 'dsh-thinking-summary'
export const inject = ['systemPrompt']

export function apply(ctx, config) {
  const text = String(config?.prompt || DEFAULT_PROMPT).trim()
  if (!text) return
  ctx.effect(() => ctx.systemPrompt.section({
    name: 'local:visible-thinking-summary',
    order: 9000,
    text,
    interpolate: false,
  }))
}
