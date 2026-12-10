'''twin for batch338:_retire_stale_tool_result_images.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_retire_stale_tool_result_images'
    C_FN = 'cc338_retire_images_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _msgs = _copy.deepcopy(fx.get('result') or [])
        _idx_by_id = {id(m): i for i, m in enumerate(_msgs)}
        _o1 = getattr(mod, '_tool_content_has_images', None)
        _o2 = getattr(mod, '_strip_images_from_tool_msg', None)
        if _o1 is not None:
            def _has(content):
                return True
            mod._tool_content_has_images = _has
        if _o2 is not None:
            def _strip(msg):
                _src = fx.get('stripped') or []
                _i = _idx_by_id.get(id(msg), -1)
                return _copy.deepcopy(_src[_i]) if 0 <= _i < len(_src) else None
            mod._strip_images_from_tool_msg = _strip
        try:
            _msgs2 = _copy.deepcopy(fx.get('result') or [])
            _idx_by_id = {id(m): i for i, m in enumerate(_msgs2)}
            _pruned = mod._retire_stale_tool_result_images(_msgs2, keep_newest=int(fx.get('keep_newest') or 0), spared=range(0))
            return f"{_pruned}|{_j.dumps(_msgs2, sort_keys=True)}"
        finally:
            if _o1 is not None:
                mod._tool_content_has_images = _o1
            if _o2 is not None:
                mod._strip_images_from_tool_msg = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
