## Fix — missing module is an install defect

Probe a module before invoking it. A `ModuleNotFoundError` is an install defect:
report it once, mark the check `UNPROVEN`, and never retry the same module.
