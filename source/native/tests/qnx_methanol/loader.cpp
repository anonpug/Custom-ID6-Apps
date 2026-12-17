// SPDX-License-Identifier: MIT
// Isolated QNX VM only. Do not construct a PluginApp without the BMW dispatcher.
#include "plugin_factory.h"
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>

#ifdef ME_UPSTREAM_CONTROL
#define PROBE_APP "MBoost"
#else
#define PROBE_APP "MEthanol"
#endif

extern "C" int main(void) {
    for (unsigned n = 1; n <= 3; ++n) {
        void *handle = dlopen("/proc/boot/lib" PROBE_APP ".so", RTLD_NOW | RTLD_LOCAL);
        if (!handle) {
            printf(PROBE_APP " load failed: %s\n", dlerror());
            return 1;
        }
        const PluginAppInfo *info = static_cast<const PluginAppInfo *>(dlsym(handle, "pluginAppInfo"));
        const bool valid = info && info->abiVersion == 1 && info->interfaceVersion == 1 &&
                           info->name && !strcmp(info->name, PROBE_APP) && info->create && info->destroy;
        if (dlclose(handle)) {
            printf(PROBE_APP " close failed: %s\n", dlerror());
            return 2;
        }
        if (!valid) {
            puts(PROBE_APP " invalid plugin descriptor");
            return 3;
        }
        printf(PROBE_APP " loader cycle %u passed\n", n);
        fflush(stdout);
    }
    // The VM must also report normal exit. A completed dlclose alone is insufficient.
    return 0;
}
