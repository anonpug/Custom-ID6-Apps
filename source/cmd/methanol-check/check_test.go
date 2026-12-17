//go:build windows

package main

import (
	"crypto/sha256"
	"encoding/base64"
	"encoding/json"
	"fmt"
	"os"
	"path/filepath"
	"strings"
	"testing"
)

const sample = `=== firmware version file ===
NBTevo_A00000A
=== Plugins contents ===
total 3
drwxr-xr-x 1 owner group 10 Dec 16 12:01 .
drwxr-xr-x 1 owner group 10 Dec 16 12:01 ..
drwxr-xr-x 1 owner group 10 Dec 16 12:01 PrivateApp
=== install lock ===
absent
=== staged transactions ===
drwxr-xr-x 1 owner group 10 Dec 16 12:01 AppInstaller-Backup-abcd1234abcd1234
=== unrelated ===
Unrelated log text
`

func writeFixture(t *testing.T, dir, name, value string) {
	t.Helper()
	if err := os.MkdirAll(dir, 0700); err != nil {
		t.Fatal(err)
	}
	if err := os.WriteFile(filepath.Join(dir, name), []byte(value), 0600); err != nil {
		t.Fatal(err)
	}
}

func TestSnapshot(t *testing.T) {
	dir := t.TempDir()
	writeFixture(t, dir, "report.txt", strings.ReplaceAll(sample, "\n", "\r\n"))
	lib := filepath.Join(dir, "lib")
	writeFixture(t, lib, "libAppFramework.A.so", "one")
	writeFixture(t, lib, "libCoreFramework.A.so", "two")
	hash := func(v string) string { return fmt.Sprintf("%x", sha256.Sum256([]byte(v))) }
	cat := map[string]profile{"NBTevo_A00000A": {hash("one"), hash("two"), false}}
	s := inspect(dir, "Selected folder", cat)
	if s.Frameworks != "Matched" || s.Lock != "Absent" || s.Presence != "Not listed" || s.Existing != 1 || s.Transactions != "Backup entry found" {
		t.Fatal(s)
	}
	data, err := json.Marshal(s)
	if err != nil {
		t.Fatal(err)
	}
	for _, secret := range []string{"PrivateApp", "abcd1234", "Unrelated", dir, hash("one")} {
		if strings.Contains(string(data), secret) {
			t.Fatal("unexpected raw diagnostic data")
		}
	}
	writeFixture(t, lib, "libCoreFramework.A.so", "changed")
	if inspect(dir, "", cat).Frameworks != "Mismatch" {
		t.Fatal("unmatched pair")
	}
	cat["NBTevo_A00000A"] = profile{hash("one"), hash("changed"), true}
	if inspect(dir, "", cat).Frameworks != "Capture only" {
		t.Fatal("capture-only profile")
	}
}

func TestIncompleteAndConflictingReports(t *testing.T) {
	dir := t.TempDir()
	if inspect(dir, "", nil).Presence != "Unknown" {
		t.Fatal("missing report")
	}
	writeFixture(t, dir, "report.txt", sample+sample)
	s := inspect(dir, "", nil)
	if s.Firmware != "Unknown" || s.Lock != "Unknown" || s.Presence != "Unknown" {
		t.Fatal(s)
	}
	writeFixture(t, dir, "report.txt", strings.ReplaceAll(sample, "PrivateApp", "MEthanol"))
	if inspect(dir, "", nil).Presence != "Entry found" {
		t.Fatal("existing app not detected")
	}
	writeFixture(t, dir, "report.txt", strings.NewReplacer("absent", "present\nlock file", "drwxr-xr-x", "lrwxrwxrwx").Replace(sample))
	s = inspect(dir, "", nil)
	if s.Lock != "Present" || s.Presence != "Unknown" {
		t.Fatal(s)
	}
}

func TestNewestSixReports(t *testing.T) {
	home := t.TempDir()
	old := profileData
	defer func() { profileData = old }()
	profileData = base64.StdEncoding.EncodeToString([]byte("{}"))
	for i := 1; i <= 8; i++ {
		root := "Desktop"
		if i%2 == 0 {
			root = "Downloads"
		}
		folder := fmt.Sprintf("ID6-App-Installer-diagnostics-2026-01-%02d_10-45-00", i)
		writeFixture(t, filepath.Join(home, root, folder), "report.txt", sample)
	}
	writeFixture(t, filepath.Join(home, "Desktop", "unrelated"), "report.txt", sample)
	r := scan(home, "", "")
	if len(r.Captures) != 6 || r.Captures[0].Stamp != "2026-01-08  10:45:00" || r.Captures[5].Stamp != "2026-01-03  10:45:00" {
		t.Fatal(r)
	}
	if r.Project || r.Resources != 0 || r.Binaries != 0 {
		t.Fatal("unexpected artifact claims")
	}
}
