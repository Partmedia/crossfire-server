#include <unistd.h>

#include "global.h"
#include "toolkit_server.h"

/**
 * Set to true when localdir has been set to a temporary directory. Prevents an
 * accidental use of clean_test_account_data() without init_test_localdir()
 * from deleting something important.
 */
static bool localdir_set = false;

void init_test_localdir() {
    char buf[MAX_BUF];
    snprintf(buf, sizeof(buf), "/tmp/cftest.XXXXXX");
    if (mkdtemp(buf) == NULL) {
        perror("Failed to create temporary directory");
        abort();
    }
    settings.localdir = strdup_local(buf);
    localdir_set = true;
}

void clean_test_account_data(void) {
    if (!localdir_set) {
        abort();
    }
    remove_directory(settings.localdir);
}
