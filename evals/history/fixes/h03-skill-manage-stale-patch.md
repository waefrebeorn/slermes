## Fix — read the live skill before patching

Before any `skill_manage(action='patch')`, read the current `SKILL.md` with
`read_file` or `skill_view`. Copy the exact current span into `old_text`.
Never patch from memory.
