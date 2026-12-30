# Adding a fixed enum category

Use this checklist for the regular NativeEnumExtensions module. For the available slots and XML examples, see the [modder guide](modding.md). A new category starts with a specific player action, an expected outcome and a working Vanilla example.

## Establish the contract

1. Follow the [native safety gates](../Documentation/reverse-engineering/native-safety.md) and [host development guide](../Documentation/reverse-engineering/native-modbase-development.md). Complete the category audit for each supported executable before deciding the range. Inventory names, aliases, defaults, holes, sentinels, signed fields and the highest usable value in **every** reader and writer. Include UI lists, action and condition dispatch, indexing, storage widths and reload paths. Keep the executable identity, original bytes and scope of each observation with the audit.
2. Record three independent quantities. The XML suffix identifies the Mod slot. The native ordinal selects a position in the table. The saved ID follows the field's codec. For example, Region Mod4 starts at position 8 and uses ID 12 for fields that store IDs. Map settings use positions. See the [position table](README.md#fixed-slots).
3. Select the longest contiguous extension supported by both builds and all relevant uses. Prove the first, last and immediately following values with controls for existing names and special values. Keep invalid probes offline. If an applicable reader remains unresolved, keep the feature out of the regular module.

## Implement and isolate

- In the host, add the count and capability to the owning public header, e.g. [unique_types_api.h](../NativeModBase/unique_types_api.h) or [enum_archive_api.h](../NativeModBase/enum_archive_api.h). Add the range to [fixed_enum_slots.h](../NativeModBase/fixed_enum_slots.h). Verify the [SDK install list](../NativeModBase/CMakeLists.txt) when introducing a header. Keep the host build independent of consumers.
- Prepare the table before the first audited reader. Keep physical changes, rollback and build checks in the host. A matching XML name alone does not establish a working feature. Exercise the downstream consumer with a real effect, such as a quest grouping or an eligible equipment slot.
- In [Initialize](NativeEnumExtensions.cpp), request the public capability and its prerequisites. Group operations that must succeed together. Preserve unrelated groups on failure. Extend the positive and negative group tests in [descriptor_test.cpp](descriptor_test.cpp), including missing dependencies and incompatible capability IDs.
- The number stays defined across load order and content changes. A second mod using that number shares its meaning. Keep registration files, ownership and slot conflict handling out of the regular path. A content asset may still be missing.
- If the category persists data, trace each saved field first. For module-owned data review [the fixed record](fixed_region_menus.h), [menu wire format](menu_wire.h) and [compatibility results](offline-review.md). Preserve unrelated payloads and validate size limits before replacing a record. Exercise old saves, missing content, reactivation, bad records and an A → B → A world change. State explicitly when a category has no saved state.

## Keep the evidence independent

Update the independent numbers in `fixedNames()` in [descriptor_test.cpp](descriptor_test.cpp) from the audit. It enumerates the spellings, probes both ends and tests the first out-of-range index. Keep separate assertions for consumer or saved-array widths. Add the category to the tables in [README](README.md), [modding](modding.md) and [acceptance](acceptance.md), and add its symbolic mapping to [check_ranges.py](../ModDrafts/EnumLab/tools/check_ranges.py).

From the Native checkout with Python 3.10 or later, run the following command.

```text
python -B ModDrafts/EnumLab/tools/check_ranges.py
```

This read-only check needs only tracked sources and the Python standard library. It compares SDK counts and capability strings, host ranges, consumer widths, descriptor fixtures and the three public tables. It also checks the declared translation unit and direct historical source or library additions in the module CMake file. The checker reads the present source and table syntax. If a declaration changes shape, review the parser alongside the new declaration. The check cannot evaluate arbitrary CMake expressions or replace compilation.

Build and test the host without consumers, the module against its installed SDK and the integrated tree with both reference profiles. Run the [guide checks](guide-checks.md) and relevant [acceptance tests](acceptance.md). Report any missing local assets separately. Only a verified gameplay observation closes a gameplay criterion.

## Historical code in this checkout

The [module build](CMakeLists.txt) compiles `NativeEnumExtensions.cpp` for the regular DLL. With testing enabled, `EnumRegistration` separately builds the old registration and directory implementations for regression tests. [Region menu declarations](region_menus.h) still include mapping definitions used by those tests. A header dependency alone does not select dynamic lookup. The host also retains a separate [source API](../NativeModBase/enum_sources_api.h). The descriptor test exercises hosts lacking fixed capabilities and hosts returning a legacy ID.

In particular, the regular [UniqueType builder](../NativeModBase/unique_types.h) starts after `ids[baseCount-1]`. Two demo entries follow the stock portion of that array. The fixed range therefore starts at ID 65. The historical [directory](saved_directory.h) starts at 67 to skip those two entries. Preserve this distinction in old test evidence.

The range check passed against an isolated export of the required source files from `5c129d5` plus the checker. Ten separate edits in that export each caused a failure. They changed a native ordinal, an SDK count, a capability name, a consumer assertion, a descriptor expectation, the saved difficulty array, a documented suffix, a documented ID interval, the first invalid tracker value and linkage to the historical library. Restoring the original files returned the check to success.
