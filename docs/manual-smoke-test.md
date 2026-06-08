# Manual Smoke Test

Use a local Debug or deployed Release build.

1. Start `DivineMap.exe`.
2. Open Settings and enter AMap JS API Key, JS security code, and Web Service Key.
3. Confirm the Web Service key test reports success.
4. Reload the map and confirm the AMap view appears with zoom and scale controls.
5. Search a keyword, select a candidate, and add it as a draft.
6. Drag the pending marker and confirm longitude/latitude update while address text is unchanged.
7. Save the place and confirm it appears in the left list and on the map.
8. Click the marker and confirm the list/detail selection follows.
9. Add a place from map center and a manual coordinate place.
10. Use category/status/local keyword filters and current-viewport list mode.
11. Export the filtered CSV and full JSON backup.
12. Close and reopen the app, confirming settings and database contents persist.

If `qrc:/map/index.html` fails with AMap credential or origin restrictions, change the map loading strategy to a local `file://` page or a small local HTTP endpoint and repeat steps 4 through 8.
