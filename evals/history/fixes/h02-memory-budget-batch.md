## Fix — memory budget batching

Memory writes must fit the character budget. If an add would exceed the limit,
send ONE `operations` batch that removes or shortens a stale entry and adds the
new entry together. Never retry the failed single add.
