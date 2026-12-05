"""Twin for agent/auxiliary_client.py:_compat_model.

The reference walks three objects: the client, client._client and client.client, matching any whose
base_url host is openrouter.ai. The fixture supplies those base_urls positionally, so a stub object chain
reproduces exactly what the reference inspects. base_url_host_matches is exec'd from utils/urls.py.
"""
import base64
import json
import os
import re
from types import SimpleNamespace
from typing import Any, Optional, Dict, List
from urllib.parse import urlparse, urlsplit, unquote

from watercup_twin_runtime import TwinBase

QUARRY = os.environ.get("HERMES_PY", r"C:\Users\eman5\hermes-agent")
_NS = None


def _load():
    # Annotations are EVALUATED when the def executes, so Any/Optional must exist in the namespace or the
    # whole load raises and every fixture returns the same error cup.
    ns = {"re": re, "Any": Any, "Optional": Optional, "Dict": Dict, "List": List,
          # the helper bodies use urllib at module scope; exec of a def does not bring its imports
          "urlparse": urlparse, "urlsplit": urlsplit, "unquote": unquote}
    urls_src = os.path.join(QUARRY, "utils", "urls.py")
    # utils/urls.py is a pure helper module with no import-time side effects, and its functions close over
    # one another (_hostname_of, _parse_base_url, ...). Enumerating names one at a time chased NameErrors
    # through three rounds; exec the WHOLE module instead. auxiliary_client.py is the opposite case: huge,
    # constructs clients at import, so it stays selective below.
    text = open(urls_src, encoding="utf-8", errors="replace").read()
    exec(compile(text, urls_src, "exec"), ns)
    src = os.path.join(QUARRY, "agent", "auxiliary_client.py")
    text = open(src, encoding="utf-8", errors="replace").read()
    m = re.search(r"^def _compat_model\(.*?(?=^def |^class |\Z)", text, re.S | re.M)
    if m:
        exec(compile(m.group(0), src, "exec"), ns)
    return ns


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_compat_model"

    def call(self, inp, inputs, idx=0):
        global _NS
        if _NS is None:
            _NS = _load()
        fn = _NS.get("_compat_model")
        if fn is None:
            raise RuntimeError("reference _compat_model not found in source")
        spec = json.loads(base64.b64decode(inputs[idx]).decode("utf-8", "replace"))
        urls = list(spec.get("urls") or [])
        client = SimpleNamespace(base_url=urls[0] if len(urls) > 0 else None)
        if len(urls) > 1 and urls[1] is not None:
            client._client = SimpleNamespace(base_url=urls[1])
        if len(urls) > 2 and urls[2] is not None:
            client.client = SimpleNamespace(base_url=urls[2])
        got = fn(client, spec.get("model"), spec.get("cached"))
        return "null" if got is None else got


_t = _Twin()
trace = _t.trace
run = _t.run
