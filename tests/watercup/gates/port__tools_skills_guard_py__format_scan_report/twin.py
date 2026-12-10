'''twin for tools/skills_guard.py:format_scan_report.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/skills_guard.py'
    PY_FN = 'format_scan_report'
    C_FN = 'sg45_format_scan_report_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.skills_guard')
        import types as _types
        class _F:
            def __init__(self, a):
                self.severity, self.category, self.file, self.line, self.match = a
        res = _types.SimpleNamespace(skill_name=fx.get("skill_name") or "", source=fx.get("source") or "", trust_level=fx.get("trust_level") or "", verdict=fx.get("verdict") or "", findings=[_F(a) for a in (fx.get("findings") or [])])
        mod.should_allow_install = lambda r: (fx.get("allowed"), fx.get("reason") or "")
        return mod.format_scan_report(res)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
