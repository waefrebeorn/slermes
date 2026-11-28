"""twin for hermes_cli/linux_desktop_entry.py:icon_path (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/linux_desktop_entry.py"
    PY_FN = "icon_path"
    C_FN = "lde_icon_path"

    def norm(self, c, result):
        # A Path must be compared in POSIX form. str(Path(...)) uses the HOST separator, so on Windows
        # live Python answers '\home\wubu\...\icon.png' while the C (a POSIX join for a .desktop file,
        # in a Linux-only module) answers '/home/wubu/.../icon.png'. Comparing as_posix() states the
        # policy explicitly instead of letting the host decide what "parity" means.
        from pathlib import PurePath
        if isinstance(result, PurePath):
            c.valstr(result.as_posix())
        else:
            c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
