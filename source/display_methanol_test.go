package main

import (
	"encoding/xml"
	"os"
	"path/filepath"
	"strconv"
	"strings"
	"testing"
)

// MEthanol's invisible rotary targets must follow the same fitted canvas
// as dash-screen-qnx, not the stretched physical panel.
func TestMEthanolFitsControllerTargets(t *testing.T) {
	raw, err := os.ReadFile(filepath.Join("native", "plugin", "MEthanol.xml"))
	if err != nil {
		t.Fatal(err)
	}
	type property struct {
		ID string `xml:"id,attr"`
		Value int `xml:"value,attr"`
	}
	type button struct {
		ID string `xml:"id,attr"`
		Action string `xml:"action,attr"`
		Select string `xml:"selectAction,attr"`
		Properties []property `xml:"properties>property"`
	}
	type state struct {
		ID string `xml:"id,attr"`
		Buttons []button `xml:"components>button"`
	}
	type layout struct {
		States []state `xml:"pluginApp>hmiStates>hmiState"`
	}
	for _, p := range []panel{{1280,480},{1440,540},{800,480},{1920,720},{1920,640},{960,576}} {
		t.Run(p.String(), func(t *testing.T) {
			if !p.supported() { t.Fatal("test panel not supported upstream") }
			fw := min(p.width, p.height*1280/480)
			fh := min(p.height, p.width*480/1280)
			var out layout
			if err := xml.Unmarshal(scaleLayout(raw,"MEthanol",p), &out); err != nil { t.Fatal(err) }
			found := 0
			for _, st := range out.States {
				if st.ID != "100" { continue }
				for _, b := range st.Buttons {
					i, err := strconv.Atoi(b.ID)
					if err != nil || i < 260 || i > 265 { continue }
					i -= 260
					found++
					got := map[string]int{}
					for _, prop := range b.Properties { got[prop.ID] = prop.Value }
					want := map[string]int{"20":(p.width-fw)/2+((36+i*203)*fw+640)/1280,"21":(p.height-fh)/2+(374*fh+240)/480,"9":(193*fw+640)/1280,"10":(48*fh+240)/480}
					for key, v := range want {
						if got[key] != v { t.Errorf("button %s property %s: got %d want %d",b.ID,key,got[key],v) }
					}
					if b.Select != strconv.Itoa(1100+i) { t.Errorf("changed select action: %s",b.Select) }
					action := strconv.Itoa(1000+i)
					if i==5 { action="521" }
					if b.Action != action { t.Errorf("changed action: %s", b.Action) }
				}
			}
			if found != 6 { t.Fatalf("found %d preset buttons, want 6",found) }
			scaled:=string(scaleLayout(raw,"MEthanol",p))
			if !strings.Contains(scaled,`<property id="9" value="379"`) || !strings.Contains(scaled,`<property id="10" value="334"`) { t.Fatal("preview dimensions changed") }
		})
	}
}
