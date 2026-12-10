'''twin for batch329:_strip_context_summary_handoff_message.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_strip_context_summary_handoff_message'
    C_FN = 'cc329_strip_handoff_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import session_rules.turns as _turns, copy as _copy, json as _j
        _o = {}
        for _nm, _v in [('_is_context_summary_message', lambda m: bool(fx.get('is_summary'))), ('_MERGED_SUMMARY_DELIMITER', fx.get('delimiter') or ''), ('_MERGED_PRIOR_CONTEXT_HEADER', fx.get('header') or ''), ('_SUMMARY_END_MARKER', fx.get('end_marker') or ''), ('COMPRESSED_SUMMARY_METADATA_KEY', fx.get('meta_key') or '')]:
            _o[_nm] = getattr(_turns, _nm, None)
            setattr(_turns, _nm, _v)
        try:
            _r = mod.ContextCompressor._strip_context_summary_handoff_message(_copy.deepcopy(fx.get('message')))
            return _j.dumps(_r, sort_keys=True) if _r is not None else 'None'
        finally:
            for _nm, _v in _o.items():
                if _v is not None:
                    setattr(_turns, _nm, _v)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
