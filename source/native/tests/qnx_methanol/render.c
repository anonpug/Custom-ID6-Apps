// SPDX-License-Identifier: MIT
// Render into RAM with the real dashboard pack reader. No Screen surface or controller.
#include <assert.h>
#include <stdio.h>
#include "dash_view.h"
#include "dash_models_MEthanol.h"

static sp_pack pack;
static dv_tables tables;
static uint32_t images[SP_MAX_MODEL], pixels[480 * 1280];
static char labels[SP_MAX_MODEL][DV_TEXT_MAX + 1];

static unsigned slot(unsigned model) {
    int index = dv_slot(&tables, model);
    assert(index >= 0 && (unsigned)index < SP_MAX_MODEL);
    return (unsigned)index;
}

static uint32_t render(void) {
    uint32_t hash = 2166136261u;
    size_t i;
    sp_compose(&pack, images, pixels, 1280, 1280, 480);
    dv_texts(&tables, images, labels, pixels, 1280, 1280, 480);
    for (i = 0; i < 480 * 1280; ++i)
        hash = (hash ^ pixels[i]) * 16777619u;
    return hash;
}

int main(int argc, char **argv) {
    unsigned i;
    uint32_t base, gauge, focus, label;
    assert(sp_load(&pack, argc > 1 ? argv[1] : "/proc/boot/MEthanol_screen.pak") == 0);
    assert(dv_parse(&pack, &tables) == 0);
    for (i = 0; i < kDashModelCount; ++i) slot(kDashModels[i]);
    memcpy(images, pack.defaults, sizeof images);
    images[slot(320)] = 56000;
    images[slot(350)] = 56100;
    base = render();
    images[slot(320)] = 56043;
    gauge = render();
    images[slot(350)] = 56102;
    focus = render();
    strcpy(labels[slot(300)], "E40");
    label = render();
    assert(base != gauge && gauge != focus && focus != label);
    for (i = 0; i < pack.nimages && pack.fd >= 0; ++i) sp_prefetch(&pack, 65536u);
    for (i = 0; i < pack.nimages; ++i) assert(pack.images[i].state == 1);
    assert(render() == label);
    printf("MEthanol frame hashes %08lx %08lx %08lx %08lx\n",
           (unsigned long)base, (unsigned long)gauge, (unsigned long)focus, (unsigned long)label);
    sp_free(&pack);
    return 0;
}
