# Ship list views on PC and console

Static audit of the Ubisoft executable with SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`. Addresses are RVAs. Nothing was tested in game.

Both lists read the same ship records of the local participant (component `0x2DB`, vector at `+10`, 24 bytes per entry). Entry `+10` is the task and `+12` the armed type, both 16 bits.

| Function | Use |
| --- | --- |
| `241B240(task, armedType, out, firstOnly)` | Copies matching ships. Task 0 or -1 means all, armed type -1 means all |
| `2419D20(task, out, firstOnly)` | Clears the output, then calls the same filter with every armed type |

## Console

`25A4690` fills the list of the ShipMenuRadial scene (asset 24720). Outside the groups tab, the mode at `+B4` chooses the filter:

- 0, "by type" (text 24791): armed type 0 or 1, shown as trade ships (24938) and military ships (24937).
- 1, "by task" (text 24790): idle, trade route, patrolling, escorting or transit.

The console text calls this sorting, but the code filters. It does not reorder the ships.

## PC

The construction bar scene shows the PC list. `24A48B2` calls `2419D20` with the selected task tab at `+AC` and writes to `+E0`. `24A70E0` then shows one page of that vector in its existing order. `24A6BB0` builds the six task tabs. `24A59F0` handles a click on a tab, see [hook points](ui-extensions-20261230.md). The PC list has no armed type filter, although the shared function supports it. The order of the records in component `0x2DB` was not traced.

## Steam

`2419D20` and `241B240` have unique matches at `241D6D0` and `241EBF0`. The PC call sequence matches at `24A82F8`. The console functions were not compared.
