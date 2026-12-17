// SPDX-License-Identifier: MIT
package main

import (
	_ "embed"
	"encoding/json"
	"os"
	"path/filepath"
	"strings"

	webview "github.com/jchv/go-webview2"
)

//go:embed check.html
var page string

func main() {
	exe, _ := os.Executable()
	source := filepath.Dir(filepath.Dir(exe))
	home, _ := os.UserHomeDir()
	selected := ""
	if len(os.Args) == 2 && os.Args[1] != "--summary" {
		selected = filepath.Clean(os.Args[1])
		if !filepath.IsAbs(selected) || strings.HasPrefix(selected, `\\`) {
			return
		}
		if strings.EqualFold(filepath.Base(selected), "report.txt") {
			selected = filepath.Dir(selected)
		}
	}
	refresh := func() result { return scan(home, source, selected) }
	if len(os.Args) == 2 && os.Args[1] == "--summary" {
		if json.NewEncoder(os.Stdout).Encode(refresh()) != nil {
			os.Exit(1)
		}
		return
	}
	w := webview.NewWithOptions(webview.WebViewOptions{AutoFocus: true, WindowOptions: webview.WindowOptions{
		Title: "MEthanol  /  Trial check", Width: 960, Height: 820, Center: true,
	}})
	if w == nil {
		os.Exit(1)
	}
	defer w.Destroy()
	w.SetSize(480, 560, webview.HintMin)
	if err := w.Bind("scanLocal", refresh); err != nil {
		os.Exit(1)
	}
	w.SetHtml(page)
	w.Run()
}
