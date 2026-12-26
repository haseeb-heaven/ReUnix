/* ReUnix project code; not part of original Research Unix V7. */
/* W3 upstream dependency check: real upstream GIO 2.74.7 on the V7 guest. */

#include <gio/gio.h>
#include <stdio.h>

int main(void)
{
    GFile *file = g_file_new_for_path("/etc/passwd");
    gchar *base = g_file_get_basename(file);
    gchar *path = g_file_get_path(file);
    GInetAddress *address = g_inet_address_new_from_string("127.0.0.1");
    gchar *printed = address != NULL ? g_inet_address_to_string(address) : NULL;

    printf("REUNIX_W3_GIO file=%s path=%s inet=%s\n",
           base != NULL ? base : "(null)",
           path != NULL ? path : "(null)",
           printed != NULL ? printed : "(null)");

    g_free(printed);
    if (address != NULL)
        g_object_unref(address);
    g_free(path);
    g_free(base);
    g_object_unref(file);
    printf("REUNIX_W3_GIO_OK\n");
    fflush(stdout);
    return 0;
}
