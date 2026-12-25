## Fix — probe the code kernel before execute_code

Probe the `execute_code` kernel before using it. If it fails with
`session kernel failed: FileNotFoundError`, do not retry. Fall back to a bounded
terminal command or report the blocker as `UNPROVEN`.
