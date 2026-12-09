"""twin for tools/browser_supervisor.py:_install_dialog_bridge (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "browser/supervisor_dialogs.py"
    PY_FN = "_install_dialog_bridge"
    C_FN = "browser_supervisor_install_dialog_bridge"

    def call(self, inp, inputs, idx=0):
        # Fake-CDP recording twin: instantiate the mixin with
        # a recording _cdp_quiet, run the async bridge install,
        # render "method@timeout@what@session;..." calls.
        import asyncio
        import json as _json
        import sys as _sys
        sid = _json.loads(inp)
        mod = _sys.modules.get("browser.supervisor_dialogs")
        obj = mod.DialogSupervisionMixin.__new__(mod.DialogSupervisionMixin)
        calls = []

        async def fake_cdp(method, params, session_id=None, timeout=None,
                           what=None, **kw):
            calls.append("%s@%s@%s@%s" % (method, timeout, what, session_id))

        obj._cdp_quiet = fake_cdp
        asyncio.run(obj._install_dialog_bridge(sid))
        return ";".join(calls)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
