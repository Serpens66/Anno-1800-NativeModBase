# Native tools and checks

Use the existing configured Python interpreter. Commands are relative to Documentation; no globally installed skill or sibling checkout is required.

    python -B tools/validate_docs.py
    python -B -m unittest discover -s tests -v
    python -B tools/native_contracts.py verify
    python -B tools/native_contracts.py stats
    python -B tools/native_baseline.py stats

The document validator checks local links, syntax and text without writing. Native-contract verification checks pinned semantic/source evidence. Baseline stats/queries require the retained generation selected by out/native/CURRENT.json; they do not create or certify a new index.

Use native_baseline.py build only deliberately with the verified local executable and configured output. decompile_native.py invokes existing Rizin/Sleigh for targeted output. extract_lua_bindings.py and compare_lua_bindings.py reconstruct bounded registration evidence. inspect_script_bindings.py and dump_python_bindings.py have separate native versus passive live-interpreter contexts; importing/querying a name is not an audited invocation contract.

See the [baseline manual](../reverse-engineering/baseline/README.md), [setup](../setup.md) and [local reference identities](../reverse-engineering/local-references.md). Outputs stay under ignored out/. Do not execute a moved historical helper just because it exists; inspect its paths and original scope first.
