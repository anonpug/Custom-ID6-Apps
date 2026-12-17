// SPDX-License-Identifier: MIT
// Exercise the real preferences path with an invalid port so no worker can start.
#include <assert.h>
#include <stdlib.h>
#include <sys/stat.h>
#include "methanol_native.h"

static double readTarget(const char *path) {
    MEthanolNative reader("",path,0);
    assert(!reader.init());
    return reader.state.prefs.target;
}

int main() {
    char directory[]="build-me/prefs-XXXXXX";
    assert(mkdtemp(directory));
    char path[128], temp[160];
    snprintf(path,sizeof path,"%s/MEthanol.prefs",directory);
    snprintf(temp,sizeof temp,"%s.tmp",path);
    const double initial=readTarget(path);
    assert(access(path,F_OK)!=0);
    {
        MEthanolNative app("",path,0);
        assert(!app.init());
        app.state.prefs.target=47;
        assert(app.save() && readTarget(path)==47);
        // Deny creation of the temporary file. Unchanged saves must skip I/O.
        assert(mkdir(temp,0700)==0);
        assert(app.save());
        app.state.prefs.target=53;
        assert(!app.save() && readTarget(path)==47);
        assert(rmdir(temp)==0);
        assert(app.save() && readTarget(path)==53);
    }
    // An abandoned .tmp must never shadow the last complete settings file.
    FILE *file=fopen(temp,"wb");
    assert(file && fputs("MEP2",file)>=0 && fclose(file)==0);
    assert(readTarget(path)==53 && unlink(temp)==0);
    file=fopen(path,"ab");
    assert(file && fputc(0,file)==0 && fclose(file)==0);
    assert(readTarget(path)==initial);
    file=fopen(path,"wb");
    assert(file && fputs("MEP2",file)>=0 && fclose(file)==0);
    assert(readTarget(path)==initial);
    assert(unlink(path)==0 && rmdir(directory)==0);
    puts("MEthanol file persistence and interrupted writes passed");
    return 0;
}
