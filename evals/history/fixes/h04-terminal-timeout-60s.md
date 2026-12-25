## Fix — 60 second bound

No single command may exceed 60 seconds. Chunk long jobs with `--limit`/`--jobs`
or run them with `background=true` and poll. Never raise a foreground timeout to
work around the standing rule.
