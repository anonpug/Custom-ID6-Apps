//go:build windows

// SPDX-License-Identifier: MIT
// Offline only. No SSH client, remote commands, credentials or vehicle writes.
package main

import (
	"crypto/sha256"
	"encoding/base64"
	"encoding/hex"
	"encoding/json"
	"fmt"
	"io"
	"os"
	"path/filepath"
	"regexp"
	"sort"
	"strings"
)

// Inject only the public installer profile table at build time.
var profileData string

type profile struct {
	App, Core   string
	CaptureOnly bool `json:"capture_only"`
}

type snapshot struct {
	Stamp, Firmware, Frameworks, Lock, Transactions, Inventory, Presence string
	Existing                                                             int
}

type result struct {
	Captures            []snapshot
	Binaries, Resources int
	Project             bool
}

var folderPattern = regexp.MustCompile(`^ID6-App-Installer-diagnostics-(\d{4}-\d{2}-\d{2})_(\d\d)-(\d\d)-(\d\d)$`)
var firmwarePattern = regexp.MustCompile(`^NBTevo_[A-Z0-9]{7}$`)
var backupPattern = regexp.MustCompile(`AppInstaller-Backup-[A-Za-z0-9]{16}\b`)

func section(report, name string) string {
	mark := "=== " + name + " ===\n"
	if strings.Count(report, mark) != 1 {
		return ""
	}
	_, rest, _ := strings.Cut(report, mark)
	body, _, complete := strings.Cut(rest, "\n=== ")
	if !complete {
		return ""
	}
	return strings.TrimSpace(body)
}

func digest(root *os.Root, name string) string {
	f, err := root.Open(filepath.Join("lib", name))
	if err != nil {
		return ""
	}
	defer f.Close()
	info, err := f.Stat()
	if err != nil || !info.Mode().IsRegular() || info.Size() == 0 || info.Size() > 64<<20 {
		return ""
	}
	h := sha256.New()
	if n, err := io.Copy(h, io.LimitReader(f, info.Size()+1)); err != nil || n != info.Size() {
		return ""
	}
	return hex.EncodeToString(h.Sum(nil))
}

func inspect(folder, stamp string, catalog map[string]profile) snapshot {
	s := snapshot{Stamp: stamp, Firmware: "Unknown", Frameworks: "Unavailable", Lock: "Unknown",
		Transactions: "Unknown", Inventory: "Unknown", Presence: "Unknown"}
	root, err := os.OpenRoot(folder)
	if err != nil {
		return s
	}
	defer root.Close()
	f, err := root.Open("report.txt")
	if err != nil {
		return s
	}
	defer f.Close()
	const limit = 16 << 20
	info, err := f.Stat()
	if err != nil || !info.Mode().IsRegular() || info.Size() > limit {
		return s
	}
	data, err := io.ReadAll(io.LimitReader(f, limit+1))
	if err != nil || int64(len(data)) != info.Size() {
		return s
	}
	report := strings.ReplaceAll(string(data), "\r\n", "\n")
	firmware := section(report, "firmware version file")
	if firmwarePattern.MatchString(firmware) {
		s.Firmware = firmware
		p, ok := catalog[firmware]
		switch {
		case !ok:
			s.Frameworks = "Unlisted firmware"
		case p.CaptureOnly:
			s.Frameworks = "Capture only"
		default:
			app := digest(root, "libAppFramework.A.so")
			core := digest(root, "libCoreFramework.A.so")
			if app != "" && core != "" {
				s.Frameworks = "Mismatch"
				if app == p.App && core == p.Core {
					s.Frameworks = "Matched"
				}
			}
		}
	}
	lock := section(report, "install lock")
	if lock == "absent" {
		s.Lock = "Absent"
	} else if lock == "present" || strings.HasPrefix(lock, "present\n") {
		s.Lock = "Present"
	}
	transactions := section(report, "staged transactions")
	if backupPattern.MatchString(transactions) {
		s.Transactions = "Backup entry found"
	} else if strings.Contains(transactions, "No such file") && strings.Contains(transactions, "AppInstaller-Backup-") {
		s.Transactions = "None listed"
	}
	entries := strings.Split(section(report, "Plugins contents"), "\n")
	dot, parent, valid := false, false, true
	for _, line := range entries {
		fields := strings.Fields(line)
		if len(fields) == 2 && fields[0] == "total" {
			continue
		}
		if len(fields) < 9 || len(fields[0]) < 10 {
			valid = false
			continue
		}
		if fields[0][0] == 'l' {
			valid = false
			continue
		}
		if fields[0][0] != 'd' && fields[0][0] != '-' {
			valid = false
			continue
		}
		name := strings.Join(fields[8:], " ")
		switch {
		case name == ".":
			dot = true
		case name == "..":
			parent = true
		case strings.Contains(strings.ToLower(name), "methanol"):
			s.Presence = "Entry found"
		case fields[0][0] == 'd':
			s.Existing++
		}
	}
	if valid && dot && parent {
		s.Inventory = fmt.Sprintf("%d other folders", s.Existing)
		if s.Presence == "Unknown" {
			s.Presence = "Not listed"
		}
	}
	return s
}

func countFiles(dir string, names ...string) int {
	n := 0
	for _, name := range names {
		if info, err := os.Lstat(filepath.Join(dir, name)); err == nil && info.Mode().IsRegular() && info.Size() > 0 {
			n++
		}
	}
	return n
}

func scan(home, source, selected string) result {
	catalog := map[string]profile{}
	raw, err := base64.StdEncoding.DecodeString(profileData)
	if err != nil || json.Unmarshal(raw, &catalog) != nil {
		catalog = nil
	}
	r := result{Captures: []snapshot{}}
	if source != "" {
		native := filepath.Join(source, "native")
		r.Project = countFiles(source, "installer-profiles.json") == 1
		r.Binaries = countFiles(filepath.Join(native, "out", "methanol-dev"), "libMEthanol.so", "mboost-collector-qnx", "dash-screen-qnx")
		r.Resources = countFiles(filepath.Join(native, "build-me", "pack", "plugin"), "MEthanol.xml", "MEthanol_ALL_Images.zip", "MEthanol_screen.pak", "accent-apps.map")
	}
	if selected != "" {
		r.Captures = append(r.Captures, inspect(selected, "Selected folder", catalog))
		return r
	}
	if home == "" {
		return r
	}
	var paths []string
	for _, dir := range []string{"Desktop", "Downloads"} {
		parent := filepath.Join(home, dir)
		items, _ := os.ReadDir(parent)
		for _, item := range items {
			if item.IsDir() && folderPattern.MatchString(item.Name()) {
				paths = append(paths, filepath.Join(parent, item.Name()))
			}
		}
	}
	sort.SliceStable(paths, func(i, j int) bool { return filepath.Base(paths[i]) > filepath.Base(paths[j]) })
	if len(paths) > 6 {
		paths = paths[:6]
	}
	for _, path := range paths {
		parts := folderPattern.FindStringSubmatch(filepath.Base(path))
		r.Captures = append(r.Captures, inspect(path, parts[1]+"  "+strings.Join(parts[2:], ":"), catalog))
	}
	return r
}
