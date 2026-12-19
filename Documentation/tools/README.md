# Native tools and checks

Use the existing configured Python interpreter. Commands are relative to Documentation; no globally installed skill or sibling checkout is required.

    python -B tools/validate_docs.py
    python -B -m unittest discover -s tests -v
    python -B tools/native_contracts.py verify
    python -B tools/native_contracts.py stats
    python -B tools/native_baseline.py stats

The document validator checks local links, syntax and text without writing. Native-contract verification checks pinned semantic/source evidence. Baseline stats and queries require a materialized SQLite index. If the retained index was cleaned up, follow the [recovery commands](../reverse-engineering/baseline/README.md#restore-the-retained-sqlite-index) before running them.

Use native_baseline.py build only deliberately with the verified local executable and configured output. decompile_native.py invokes existing Rizin/Sleigh for targeted output. extract_lua_bindings.py and compare_lua_bindings.py reconstruct bounded registration evidence. inspect_script_bindings.py and dump_python_bindings.py have separate native versus passive live-interpreter contexts; importing/querying a name is not an audited invocation contract.

See the [baseline manual](../reverse-engineering/baseline/README.md), [setup](../setup.md) and [local reference identities](../reverse-engineering/local-references.md). Outputs stay under ignored out/. Do not execute a moved historical helper just because it exists; inspect its paths and original scope first.

## Binary Ninja MCP and relocated tools

Read [the verified Binary Ninja workflow](../reverse-engineering/binary-ninja-followup.md) for session-bound views, exact module identity, complete selected Pseudo C/MLIL SSA/disassembly exports and original-byte joins. The native MCP service is separate from the donor's Python-plugin toolkit; copied donor paths/edition claims are not local configuration. Resolve the user's current installation from their tool catalogue and ignored local.json. Rizin uses `tools.rizin` and `tools.sleigh`; an existing moved installation needs configuration, not another installation. No original executable/database should be a raw save target.

The retained donor database has a separately proven embedded Steam-reference identity and unverified names/types. Its metadata is discovery evidence, not an external reader prerequisite or current Ubisoft ABI. [The Python integer audit](../reverse-engineering/python-integer-conversion.md) is a concrete independent-backend example.
