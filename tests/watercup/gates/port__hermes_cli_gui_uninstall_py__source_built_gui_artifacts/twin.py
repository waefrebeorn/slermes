"""twin for hermes_cli/gui_uninstall.py:source_built_gui_artifacts (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gui_uninstall.py"
    PY_FN = "source_built_gui_artifacts"
    C_FN = "hermes_cli_gui_uninstall_source_built_gui_artifacts"

    def norm(self, c, result):
        # The port returns STRINGS; the live fn returns Path objects, and
        # str(list_of_Paths) renders "[WindowsPath('C:/a'), ...]". Comparing that
        # to a port's "[\'C:/a\', ...]" measures the type, not the behaviour, so
        # the twin renders str(p) for each element first.
        if isinstance(result, (list, tuple)):
            result = [str(p) for p in result]
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
