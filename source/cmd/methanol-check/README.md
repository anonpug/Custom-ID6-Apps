# MEthanol trial check

Open `source/dist/MEthanol-Check.exe` on Windows. Leave it in that folder for automatic build detection. The app uses WebView2 and needs no SSH credentials. The current version is a read-only preflight tool. It cannot install or remove files on the head unit.

1. Choose the saved report for the intended car and date. The tool lists up to six recent diagnostic folders under Desktop and Downloads. You can also drop a local diagnostic folder or its `report.txt` onto the EXE in File Explorer.
2. Open **Install check** to see the saved firmware, both framework hash results as a pair, plugin inventory, installer lock, backup indicator and counts of the local development binaries and display files.
3. Open **Removal check** to see whether the snapshot lists an MEthanol entry. A name alone cannot establish ownership. A backup entry may belong to an earlier operation and does not establish a working rollback. Leave other apps and backups intact.
4. After obtaining a newer report through the original installer's **Pull diagnostics** feature, use **Scan again**. A saved capture cannot establish the current state of the car.

The check does not read credentials, launch a remote session, upload data or write a report. The window receives a summary. It excludes raw diagnostic text, paths, plugin names and the contents of the two framework files. File counts indicate presence only. The tool does not authorize deployment, even if every file is present.

## Build and verify

Use the Go version in `source/go.mod` and the vendored dependencies. Run these commands from `source` on Windows.

```powershell
./cmd/methanol-check/build.ps1
./dist/MEthanol-Check.exe --summary | Out-String
go test ./cmd/methanol-check
go vet ./cmd/methanol-check
node cmd/methanol-check/test_ui.js
```

The build embeds the public firmware profile table. Rebuild after changes to that table. Keep diagnostic folders, SDK files, private libraries and compiled output outside commits. The original installer and its firmware checks are unchanged.
