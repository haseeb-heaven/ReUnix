/* ReUnix project code; not part of original Research Unix V7. */

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "mw/mw_catalog.h"

int main(void)
{
    const mw_catalog_entry *results[64];
    int total;
    int gui_count = 0;
    int cli_count = 0;
    int n;
    int i;

    total = mw_catalog_count();
    assert(total >= 40);

    for (i = 0; i < total; i++) {
        const mw_catalog_entry *e = mw_catalog_at(i);
        assert(e != NULL);
        assert(e->id != NULL && e->display_name != NULL);
        assert(e->exec_path != NULL && e->launch_cmd != NULL);
        if (e->is_cli)
            cli_count++;
        else
            gui_count++;
    }
    assert(gui_count == 17);
    assert(cli_count >= 25);

    /* Unified lookup across both native GUI apps and AT&T Unix CLI tools. */
    assert(mw_catalog_find("files") != NULL);
    assert(!mw_catalog_find("files")->is_cli);
    assert(mw_catalog_find("diskusage") != NULL);
    assert(mw_catalog_find("taskmgr") != NULL);
    assert(mw_catalog_find("docview") != NULL);
    assert(mw_catalog_find("cli-grep") != NULL);
    assert(mw_catalog_find("cli-grep")->is_cli);

    /* Category filtering */
    n = mw_catalog_query(MW_CAT_GRAPHICS, "", results, 64);
    assert(n == 2);
    n = mw_catalog_query(MW_CAT_UTILITIES, "", results, 64);
    assert(n == cli_count);

    /* Case-insensitive search across display name, description, and exec path */
    n = mw_catalog_query(MW_CAT_ALL, "GRep", results, 64);
    assert(n >= 1 && strcmp(results[0]->display_name, "grep") == 0);
    n = mw_catalog_query(MW_CAT_ALL, "UFILES", results, 64);
    assert(n >= 1 && strcmp(results[0]->id, "files") == 0);
    n = mw_catalog_query(MW_CAT_ALL, "/usr/bin/hoc", results, 64);
    assert(n == 1 && strcmp(results[0]->display_name, "hoc") == 0);

    printf("mw_catalog tests passed (%d GUI, %d CLI, %d total)\n",
           gui_count, cli_count, total);
    return 0;
}
