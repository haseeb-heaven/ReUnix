/* ReUnix project code; not part of original Research Unix V7.
 *
 * Unified hybrid application catalog combining native UDE graphical apps
 * and installed V7/V10 Unix userland utilities under MATE-style categories.
 */

#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include "mw/mw_catalog.h"

static const char *const category_names[MW_CAT_COUNT] = {
    "All Apps",
    "Accessories",
    "Graphics",
    "Office",
    "System",
    "Utilities"
};

static const mw_catalog_entry catalog_entries[] = {
    /* System (Native GUI) */
    { "files", "UFiles", "Browse files & directories",
      "/usr/bin/mwsession", "files", "files", MW_CAT_SYSTEM, false, true },
    { "terminal", "UTerminal", "Unix V7/V10 shell terminal",
      "/usr/bin/mwsession", "terminal", "terminal", MW_CAT_SYSTEM, false, true },
    { "sysmon", "UMonitor", "CPU, memory, procs & disk",
      "/usr/bin/mwsession", "sysmon", "sysmon", MW_CAT_SYSTEM, false, true },
    { "settings", "USettings", "Themes, wallpaper & desktop",
      "/usr/bin/mwsession", "settings", "settings", MW_CAT_SYSTEM, false, true },
    { "sysinfo", "USysInfo", "OS, kernel, CPU & RAM info",
      "/usr/bin/mwsession", "sysinfo", "sysinfo", MW_CAT_SYSTEM, false, true },
    { "diskusage", "UDiskUsage", "Storage & directory analyzer",
      "/usr/bin/mwsession", "diskusage", "diskusage", MW_CAT_SYSTEM, false, true },
    { "taskmgr", "UTaskManager", "AT&T Unix process manager",
      "/usr/bin/mwsession", "taskmgr", "taskmgr", MW_CAT_SYSTEM, false, true },
    { "about", "UAbout", "ReUnix MATE-style system info",
      "/usr/bin/mwsession", "about", "about", MW_CAT_SYSTEM, false, true },

    /* Accessories (Native GUI) */
    { "editor", "UEditor", "Edit & save V7 text files",
      "/usr/bin/mwsession", "editor", "editor", MW_CAT_ACCESSORIES, false, true },
    { "archive", "UArchive", "Create & extract .tar",
      "/usr/bin/mwsession", "archive", "archive", MW_CAT_ACCESSORIES, false, true },
    { "calc", "UCalculator", "Scientific & standard calc",
      "/usr/bin/mwsession", "calc", "calc", MW_CAT_ACCESSORIES, false, true },
    { "clock", "UClock", "Clock, stopwatch & timer",
      "/usr/bin/mwsession", "clock", "clock", MW_CAT_ACCESSORIES, false, true },
    { "screenshot", "UScreenshot", "Capture screen to PPM",
      "/usr/bin/mwsession", "screenshot", "screenshot", MW_CAT_ACCESSORIES, false, true },

    /* Graphics (Native GUI) */
    { "viewer", "UViewer", "Image viewer (PPM & BMP)",
      "/usr/bin/mwsession", "viewer", "viewer", MW_CAT_GRAPHICS, false, true },
    { "paint", "UPaint", "Draw shapes & save PPM",
      "/usr/bin/mwsession", "paint", "paint", MW_CAT_GRAPHICS, false, true },

    /* Office (Native GUI) */
    { "calendar", "UCalendar", "Calendar & date planner",
      "/usr/bin/mwsession", "calendar", "calendar", MW_CAT_OFFICE, false, true },
    { "docview", "UDocumentViewer", "Read Unix docs & logs",
      "/usr/bin/mwsession", "docview", "docview", MW_CAT_OFFICE, false, true },

    /* Utilities (Installed V7/V10 Unix CLI tools) */
    { "cli-sh", "sh", "V7 Bourne shell",
      "/bin/sh", "help", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-ed", "ed", "V7 line text editor",
      "/bin/ed", "ed", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-ls", "ls", "List directory contents",
      "/bin/ls", "ls", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-cp", "cp", "Copy files",
      "/bin/cp", "cp", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-mv", "mv", "Move or rename files",
      "/bin/mv", "mv", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-rm", "rm", "Remove files",
      "/bin/rm", "rm", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-mkdir", "mkdir", "Create directories",
      "/bin/mkdir", "mkdir", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-cat", "cat", "Concatenate & print files",
      "/bin/cat", "cat", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-head", "head", "Display first lines of file",
      "/usr/bin/head", "head", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-tail", "tail", "Display last lines of file",
      "/usr/bin/tail", "tail", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-grep", "grep", "Search patterns in files",
      "/bin/grep", "grep", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-sort", "sort", "Sort lines of text files",
      "/bin/sort", "sort", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-cut", "cut", "Select fields from lines",
      "/usr/bin/cut", "cut", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-paste", "paste", "Merge lines horizontally",
      "/usr/bin/paste", "paste", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-wc", "wc", "Word, line & byte counts",
      "/bin/wc", "wc", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-diff", "diff", "Compare files line by line",
      "/bin/diff", "diff", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-ps", "ps", "Report process status",
      "/usr/bin/ps", "ps", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-kill", "kill", "Send signal to a process",
      "/bin/kill", "kill", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-id", "id", "Print user & group IDs",
      "/usr/bin/id", "id", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-groups", "groups", "Print user group names",
      "/usr/bin/groups", "groups", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-uname", "uname", "Print system information",
      "/usr/bin/uname", "uname -a", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-date", "date", "Print system date & time",
      "/bin/date", "date", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-vmstat", "vmstat", "Virtual memory statistics",
      "/usr/bin/vmstat", "vmstat", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-tar", "tar", "Tape archive utility",
      "/bin/tar", "tar", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-compress", "compress", "LZW file compression",
      "/usr/bin/compress", "compress", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-cpio", "cpio", "Copy archives in & out",
      "/usr/bin/cpio", "cpio", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-df", "df", "Report filesystem disk space",
      "/bin/df", "df", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-du", "du", "Estimate directory disk usage",
      "/bin/du", "du", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-mk", "mk", "V10 build automation tool",
      "/usr/bin/mk", "mk", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-hoc", "hoc", "High-order calculator CLI",
      "/usr/bin/hoc", "hoc", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-printf", "printf", "Format & print data",
      "/usr/bin/printf", "printf", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-seq", "seq", "Print sequence of numbers",
      "/usr/bin/seq", "seq 1 5", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-strings", "strings", "Extract printable strings",
      "/usr/bin/strings", "strings", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-xargs", "xargs", "Build args from stdin",
      "/usr/bin/xargs", "xargs", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-fold", "fold", "Wrap input lines to width",
      "/usr/bin/fold", "fold", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-expand", "expand", "Convert tabs to spaces",
      "/usr/bin/expand", "expand", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-fmt", "fmt", "Simple optimal text formatter",
      "/usr/bin/fmt", "fmt", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-dirname", "dirname", "Strip filename from path",
      "/usr/bin/dirname", "dirname /usr/bin", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-printenv", "printenv", "Print environment vars",
      "/usr/bin/printenv", "printenv", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-renice", "renice", "Alter process priority",
      "/usr/bin/renice", "renice", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-tput", "tput", "Terminal capability query",
      "/usr/bin/tput", "tput", "terminal", MW_CAT_UTILITIES, true, true },
    { "cli-clear", "clear", "Clear terminal screen",
      "/usr/bin/clear", "clear", "terminal", MW_CAT_UTILITIES, true, true }
};

static char lower_ascii(char ch)
{
    if (ch >= 'A' && ch <= 'Z')
        return (char)(ch + ('a' - 'A'));
    return ch;
}

static bool contains_ci(const char *hay, const char *needle)
{
    size_t i;

    if (needle == NULL || needle[0] == '\0')
        return true;
    if (hay == NULL)
        return false;
    for (i = 0; hay[i] != '\0'; i++) {
        size_t j = 0;
        while (needle[j] != '\0' && hay[i + j] != '\0' &&
               lower_ascii(hay[i + j]) == lower_ascii(needle[j])) {
            j++;
        }
        if (needle[j] == '\0')
            return true;
    }
    return false;
}

int mw_catalog_count(void)
{
    return (int)(sizeof(catalog_entries) / sizeof(catalog_entries[0]));
}

const mw_catalog_entry *mw_catalog_at(int index)
{
    if (index < 0 || index >= mw_catalog_count())
        return NULL;
    return &catalog_entries[index];
}

const mw_catalog_entry *mw_catalog_find(const char *id)
{
    int i;

    if (id == NULL)
        return NULL;
    for (i = 0; i < mw_catalog_count(); i++) {
        if (strcmp(catalog_entries[i].id, id) == 0)
            return &catalog_entries[i];
    }
    return NULL;
}

const char *mw_catalog_category_name(mw_catalog_category cat)
{
    int idx = (int)cat;

    if (idx < 0 || idx >= MW_CAT_COUNT)
        idx = 0;
    return category_names[idx];
}

int mw_catalog_query(int category, const char *query,
                     const mw_catalog_entry **out, int max_out)
{
    int count = 0;
    int i;

    for (i = 0; i < mw_catalog_count(); i++) {
        const mw_catalog_entry *e = &catalog_entries[i];

        if (!e->available)
            continue;
        if (category != MW_CAT_ALL && (int)e->category != category)
            continue;
        if (!(contains_ci(e->display_name, query) ||
              contains_ci(e->description, query) ||
              contains_ci(e->exec_path, query) ||
              contains_ci(e->id, query))) {
            continue;
        }
        if (out != NULL && count < max_out)
            out[count] = e;
        count++;
    }
    return count;
}
