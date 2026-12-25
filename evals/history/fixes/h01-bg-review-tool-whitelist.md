## Fix — background review tool whitelist

A background review turn denies `patch`, `write_file` and `tool_call`.
The only skill-edit tool is `skill_manage(action='patch')`. Never call a denied
tool, and never retry it after a denial.
