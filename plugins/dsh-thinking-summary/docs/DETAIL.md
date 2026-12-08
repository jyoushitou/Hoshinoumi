# Visible thinking summary

Adds one system-prompt section that asks the agent to write a short visible block at the start of each step:

```text
思考小结：...
English: ...
```

The block is ordinary assistant text, so it is never collapsed behind the reasoning disclosure. It is a summary of intent and next action, not a dump of hidden chain-of-thought.

## Limitations

- It guides the model; it cannot force a non-compliant model to follow the format.
- It adds tokens to every step.
- It does not translate old reasoning history.
