"""twin for gateway/hosted_room_driver.py:_schema_objects_exist (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/gateway/hosted_room_driver.py"
    PY_FN = "_schema_objects_exist"
    C_FN = "_schema_objects_exist"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
