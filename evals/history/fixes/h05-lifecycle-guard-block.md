## Fix — lifecycle guard block is terminal

If the lifecycle guard cannot scan a referenced binary, do not retry it. Move
the work to a scannable source path inside the workspace, or report the blocker
as `UNPROVEN`.
