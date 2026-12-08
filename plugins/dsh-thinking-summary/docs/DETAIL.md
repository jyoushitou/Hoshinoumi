# Visible thinking summary

Adds one system-prompt section that asks the agent to append a visible personified thinking note at the end of each answer:

```text
## 奈绪的思考

第一人称的拟人化想法。

细节：
- 具体动作：...
- 判断依据：...
- 结果 / 还需要什么：...
```

The note is ordinary assistant text, so it is never collapsed behind the reasoning disclosure. It summarizes intent, actions and decisions, not hidden chain-of-thought.

## Limitations

- It guides the model; it cannot force a non-compliant model to follow the format.
- It adds tokens to every step.
- It does not add an English translation.
