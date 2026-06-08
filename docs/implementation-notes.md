# Implementation Notes

## AMap Page Loading

The first implementation loads the map page from `qrc:/map/index.html` and injects AMap JS credentials from C++ after `QWebEngineView::loadFinished`.

If AMap rejects the `qrc:/` origin or security-code binding on a target machine, use one of these fallback strategies:

1. Load the same page from a local `file://` path generated under the user data directory.
2. Serve the same page from a minimal loopback HTTP endpoint and bind the AMap application configuration to that local origin.

The JavaScript/C++ bridge contract should remain unchanged for either fallback.

## Input Suggestions

AMap input suggestion is not exposed in the first version. The left pane uses explicit keyword search through AMap Web Service instead. This keeps the first workflow deterministic and avoids extra request volume while preserving a clear place for suggestion support in a later iteration.

## Import

The first version intentionally exposes no import command. CSV export covers filtered/current place sets, and JSON export covers full active local backup data for future migration support.
