'''twin for batch393:_resolve_prefill_messages_file.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_config_load.py'
    PY_FN = '_resolve_prefill_messages_file'
    C_FN = 'cc393_resolve_prefill_file_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import agent.session_client_env as _sce
        _o1 = getattr(_sce, 'session_env', None)
        if _o1 is not None:
            _sce.session_env = lambda name: fx.get('env_val') or ''
        try:
            return mod._resolve_prefill_messages_file(_copy.deepcopy(fx.get('config') or {}))
        finally:
            if _o1 is not None:
                _sce.session_env = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
