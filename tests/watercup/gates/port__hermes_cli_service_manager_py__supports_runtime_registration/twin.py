"""twin for hermes_cli/service_manager.py:supports_runtime_registration."""
from watercup_twin_runtime import TwinBase

# The method lives on the manager CLASSES, so the twin maps the detected kind to
# the class and asks THAT class -- the same question the C answers for "s6".
_CLASSES = {
    "s6": "S6ServiceManager",
    "systemd": "SystemdServiceManager",
    "launchd": "LaunchdServiceManager",
    "windows": "WindowsServiceManager",
    "none": "_HostServiceManager",   # the base class: supports_runtime_registration -> False
}


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/service_manager.py"
    PY_FN = "supports_runtime_registration"
    C_FN = "sm_supports_runtime_registration"

    def call(self, inp, inputs, idx=0):
        import importlib
        import sys
        try:
            mod = importlib.import_module(
                self.PY_MODULE[:-3].replace("/", ".").replace("\\", "."))
        except Exception:
            return None
        name = _CLASSES.get(str(inp).strip(), "_HostServiceManager")
        cls = getattr(mod, name, None)
        if cls is None:
            return None
        try:
            inst = cls()
        except Exception:
            inst = cls.__new__(cls)
        return inst.supports_runtime_registration()

    def norm(self, c, result):
        c.valstr("1" if result else "0")


_t = _Twin()
trace = _t.trace
run = _t.run
