/* ReUnix project code; not part of original Research Unix V7. */
/*
 * Standard GTK+ 3 + Pango + Cairo client test compiled via i386-trueunix-cc +
 * i386-trueunix-pkg-config and verified against /usr/bin/Xorg in QEMU.
 */

#include <gtk/gtk.h>
#include <stdio.h>

static int destroyed = 0;

static void on_destroy(GtkWidget *w, gpointer data)
{
    (void)w;
    (void)data;
    destroyed = 1;
    gtk_main_quit();
}

int main(int argc, char **argv)
{
    GtkWidget *win;
    GtkWidget *vbox;
    GtkWidget *lbl;
    GtkWidget *btn;

    gtk_init(&argc, &argv);
    if (gdk_display_get_default() == NULL) {
        printf("FAIL gtk3test no display\n");
        return 1;
    }

    win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(win), "True Unix MATE/GTK3");
    gtk_window_set_default_size(GTK_WINDOW(win), 420, 260);
    gtk_container_set_border_width(GTK_CONTAINER(win), 16);
    g_signal_connect(win, "destroy", G_CALLBACK(on_destroy), NULL);

    vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_add(GTK_CONTAINER(win), vbox);

    lbl = gtk_label_new("True Unix GTK3 + Pango + Cairo");
    btn = gtk_button_new_with_label("Launch UFiles");
    gtk_box_pack_start(GTK_BOX(vbox), lbl, FALSE, FALSE, 4);
    gtk_box_pack_start(GTK_BOX(vbox), btn, FALSE, FALSE, 4);

    gtk_widget_show_all(win);
    gtk_main();
    gtk_widget_destroy(win);

    if (!destroyed) {
        printf("FAIL gtk3test destroy signal\n");
        return 1;
    }
    printf("REUNIX_GTK3_OK\n");
    return 0;
}
