"""twin for tools/environments/docker.py:_egress_proxy_args_for_docker (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/environments/docker_egress.py"
    PY_FN = "_egress_proxy_args_for_docker"
    C_FN = "envd_u_egress_proxy_args_for_docker"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
