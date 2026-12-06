"""twin for tools/computer_use/cua_backend.py:cua_driver_install_hint (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/computer_use/cua_backend_driver.py"
    PY_FN = "cua_driver_install_hint"
    C_FN = "cua_cua_driver_install_hint"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
