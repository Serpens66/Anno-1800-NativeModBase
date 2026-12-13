# Script lifetime and native adapters

Identify which interpreter/state invokes a script, on which thread and at which lifecycle milestone. XML script-file routing is a separate path from the interactive script-manager flag. Event callbacks can borrow data and can install/detach native listeners; a retained list or callable does not prove a subscription remains active.

See [file routing](../reverse-engineering/script-entry-routing.md), [SetEnablePython context](../reverse-engineering/script-binding-extension.md) and [event payload ownership](../reverse-engineering/python-event-payloads.md). Native consumers must not create worker-thread object access or cross-state pointer ownership from familiar script examples.
