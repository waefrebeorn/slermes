"""twin for hermes_cli/gui_uninstall.py:source_built_gui_artifacts (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gui_uninstall.py"
    PY_FN = "source_built_gui_artifacts"
    C_FN = "hermes_cli_gui_uninstall_source_built_gui_artifacts"

    def norm(self, c, result):
        # The C renders the four paths as a Python-style list of strings with
        # backslashes and repr escaping; the live returns Path objects, so
        # render them the same way instead of str(list) (which shows WindowsPath repr).
        if isinstance(result, (list, tuple)):
            parts = []
            for p in result:
                s = str(p)
                if '\\' not in s and '/' in s:
                    s = s.replace('/', '\\')
                s = s.replace('\\', '\\\\').replace("'", "\\'")
                parts.append("'" + s + "'")
            c.valstr("[" + ", ".join(parts) + "]")
        else:
            c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run