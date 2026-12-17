// Empty process linked to the same runtime libraries as both loader tests.
#include <stdio.h>
#include <stdlib.h>
static void cleanup(void) { puts("control atexit"); fflush(stdout); }
int main(void) { puts("control main"); fflush(stdout); return atexit(cleanup); }
