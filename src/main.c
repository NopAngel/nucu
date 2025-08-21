#include <gtk/gtk.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <glib/gstdio.h>


typedef struct {
    GtkWidget *window;
    GtkWidget *path_entry;
    GtkWidget *file_list;
    GtkListStore *list_store;
    GtkListStore *sidebar_store;
    char current_path[1024];
} FileExplorer;

gboolean is_directory(const char *path) {
    struct stat statbuf;
    if (stat(path, &statbuf) != 0)
        return FALSE;
    return S_ISDIR(statbuf.st_mode);
}


const char* get_real_name(const char *display_name) {
    if (strncmp(display_name, "", 3) == 0 || 
        strncmp(display_name, "", 3) == 0) {
        return display_name + 3;
    }
    if (strcmp(display_name, "..") == 0) {
        return "../";
    }
    return display_name;
}


void load_directory(FileExplorer *explorer, const char *path) {
 
    gtk_list_store_clear(explorer->list_store);
    
    
    strncpy(explorer->current_path, path, sizeof(explorer->current_path) - 1);
    gtk_entry_set_text(GTK_ENTRY(explorer->path_entry), path);
    

    GDir *dir = g_dir_open(path, 0, NULL);
    if (!dir) {
        printf("Error al abrir directorio: %s\n", path);
        return;
    }
    

    if (strcmp(path, "/") != 0) {
        GtkTreeIter iter;
        gtk_list_store_append(explorer->list_store, &iter);
        gtk_list_store_set(explorer->list_store, &iter,
                          0, "..",  
                          1, "Directorio",
                          -1);
    }
    

    const gchar *filename;
    while ((filename = g_dir_read_name(dir)) != NULL) {
        if (filename[0] == '.') {
            continue;
        }
        
        char full_path[2048];
        snprintf(full_path, sizeof(full_path), "%s/%s", path, filename);
        
        GtkTreeIter iter;
        gtk_list_store_append(explorer->list_store, &iter);
        
        if (is_directory(full_path)) {
            gtk_list_store_set(explorer->list_store, &iter,
                              0, g_strdup_printf(" %s", filename),
                              1, "Directorio",
                              -1);
        } else {
            gtk_list_store_set(explorer->list_store, &iter,
                              0, g_strdup_printf(" %s", filename),
                              1, "Archivo",
                              -1);
        }
    }
    
    g_dir_close(dir);
}

void load_sidebar(FileExplorer *explorer) {
    gtk_list_store_clear(explorer->sidebar_store);
    
    const char *special_dirs[] = {
        "Documentos", "Documents",
        "Imágenes", "Pictures", 
        "Escritorio", "Desktop",
        "Descargas", "Downloads"
    };
    
    const char *paths[] = {
        g_get_user_special_dir(G_USER_DIRECTORY_DOCUMENTS),
        g_get_user_special_dir(G_USER_DIRECTORY_DOCUMENTS),
        g_get_user_special_dir(G_USER_DIRECTORY_PICTURES),
        g_get_user_special_dir(G_USER_DIRECTORY_PICTURES),
        g_get_user_special_dir(G_USER_DIRECTORY_DESKTOP),
        g_get_user_special_dir(G_USER_DIRECTORY_DESKTOP),
        g_get_user_special_dir(G_USER_DIRECTORY_DOWNLOAD),
        g_get_user_special_dir(G_USER_DIRECTORY_DOWNLOAD)
    };
    
   
    GtkTreeIter iter;
    gtk_list_store_append(explorer->sidebar_store, &iter);
    gtk_list_store_set(explorer->sidebar_store, &iter,
                      0, "🏠 Home",
                      1, g_get_home_dir(),
                      -1);
    

    for (int i = 0; i < 8; i += 2) {
        if (paths[i] != NULL) {
            GtkTreeIter iter;
            gtk_list_store_append(explorer->sidebar_store, &iter);
            
            // Usar nombre en español si existe, sino en inglés
            const char *display_name = special_dirs[i];
            if (g_file_test(paths[i], G_FILE_TEST_EXISTS)) {
                gtk_list_store_set(explorer->sidebar_store, &iter,
                                  0, display_name,
                                  1, paths[i],
                                  -1);
            } else if (i + 1 < 8 && paths[i + 1] != NULL && 
                      g_file_test(paths[i + 1], G_FILE_TEST_EXISTS)) {
                gtk_list_store_set(explorer->sidebar_store, &iter,
                                  0, special_dirs[i + 1],
                                  1, paths[i + 1],
                                  -1);
            }
        }
    }
}


void on_row_activated(GtkTreeView *tree_view, 
                     GtkTreePath *path,
                     GtkTreeViewColumn *column,
                     gpointer user_data) {
    FileExplorer *explorer = (FileExplorer *)user_data;
    
    GtkTreeIter iter;
    GtkTreeModel *model = gtk_tree_view_get_model(tree_view);
    
    if (gtk_tree_model_get_iter(model, &iter, path)) {
        gchar *display_name;
        gchar *type;
        
        gtk_tree_model_get(model, &iter, 0, &display_name, 1, &type, -1);
        
        const gchar *real_name = get_real_name(display_name);
        
        if (strcmp(type, "Directorio") == 0) {
            char new_path[2048];
            
            if (strcmp(real_name, "..") == 0) {
           
                gchar *parent_dir = g_path_get_dirname(explorer->current_path);
                load_directory(explorer, parent_dir);
                g_free(parent_dir);
            } else {
               
                snprintf(new_path, sizeof(new_path), "%s/%s", 
                        explorer->current_path, real_name);
                load_directory(explorer, new_path);
            }
        } else {
       
            printf("Open file: %s/%s\n", explorer->current_path, real_name);
            
            char file_path[2048];
            snprintf(file_path, sizeof(file_path), "%s/%s", 
                    explorer->current_path, real_name);
            
            
            GError *error = NULL;
            if (!g_app_info_launch_default_for_uri(g_filename_to_uri(file_path, NULL, NULL), NULL, &error)) {
                printf("ER for open file: %s\n", error->message);
                g_error_free(error);
            }
        }
        
        g_free(display_name);
        g_free(type);
    }
}


void on_sidebar_activated(GtkTreeView *tree_view, 
                         GtkTreePath *path,
                         GtkTreeViewColumn *column,
                         gpointer user_data) {
    FileExplorer *explorer = (FileExplorer *)user_data;
    
    GtkTreeIter iter;
    GtkTreeModel *model = gtk_tree_view_get_model(tree_view);
    
    if (gtk_tree_model_get_iter(model, &iter, path)) {
        gchar *display_name;
        gchar *dir_path;
        
        gtk_tree_model_get(model, &iter, 0, &display_name, 1, &dir_path, -1);
        
        if (dir_path && is_directory(dir_path)) {
            load_directory(explorer, dir_path);
        }
        
        g_free(display_name);
        g_free(dir_path);
    }
}


void on_navigate_clicked(GtkButton *button, gpointer user_data) {
    FileExplorer *explorer = (FileExplorer *)user_data;
    const gchar *new_path = gtk_entry_get_text(GTK_ENTRY(explorer->path_entry));
    
    if (is_directory(new_path)) {
        load_directory(explorer, new_path);
    } else {
        printf("Path not found: %s\n", new_path);
    }
}


void on_window_destroy(GtkWidget *widget, gpointer user_data) {
    gtk_main_quit();
}

int main(int argc, char *argv[]) {
    gtk_init(&argc, &argv);
    
    FileExplorer explorer;

    explorer.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(explorer.window), "Nucu");
    gtk_window_set_default_size(GTK_WINDOW(explorer.window), 1000, 600);
    g_signal_connect(explorer.window, "destroy", G_CALLBACK(on_window_destroy), NULL);
    
    
    GtkWidget *hpaned = gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_container_add(GTK_CONTAINER(explorer.window), hpaned);

    GtkWidget *sidebar_scrolled = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sidebar_scrolled),
                                  GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_paned_add1(GTK_PANED(hpaned), sidebar_scrolled);
    
    explorer.sidebar_store = gtk_list_store_new(2, G_TYPE_STRING, G_TYPE_STRING);
    GtkWidget *sidebar_list = gtk_tree_view_new_with_model(GTK_TREE_MODEL(explorer.sidebar_store));
    
    GtkTreeViewColumn *col = gtk_tree_view_column_new();
    gtk_tree_view_column_set_title(col, "Lugares");
    GtkCellRenderer *renderer = gtk_cell_renderer_text_new();
    gtk_tree_view_column_pack_start(col, renderer, TRUE);
    gtk_tree_view_column_add_attribute(col, renderer, "text", 0);
    gtk_tree_view_append_column(GTK_TREE_VIEW(sidebar_list), col);
    
    g_signal_connect(sidebar_list, "row-activated", 
                    G_CALLBACK(on_sidebar_activated), &explorer);
    
    gtk_container_add(GTK_CONTAINER(sidebar_scrolled), sidebar_list);
    

    GtkWidget *right_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_paned_add2(GTK_PANED(hpaned), right_vbox);
   
    GtkWidget *nav_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    gtk_box_pack_start(GTK_BOX(right_vbox), nav_hbox, FALSE, FALSE, 0);
    
    explorer.path_entry = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(explorer.path_entry), g_get_home_dir());
    gtk_box_pack_start(GTK_BOX(nav_hbox), explorer.path_entry, TRUE, TRUE, 0);
    
    GtkWidget *navigate_button = gtk_button_new_with_label("Ir");
    g_signal_connect(navigate_button, "clicked", G_CALLBACK(on_navigate_clicked), &explorer);
    gtk_box_pack_start(GTK_BOX(nav_hbox), navigate_button, FALSE, FALSE, 0);
    

    GtkWidget *scrolled_window = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolled_window),
                                  GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_box_pack_start(GTK_BOX(right_vbox), scrolled_window, TRUE, TRUE, 0);
    

    explorer.list_store = gtk_list_store_new(2, G_TYPE_STRING, G_TYPE_STRING);
    explorer.file_list = gtk_tree_view_new_with_model(GTK_TREE_MODEL(explorer.list_store));
    
    col = gtk_tree_view_column_new();
    gtk_tree_view_column_set_title(col, "Nombre");
    renderer = gtk_cell_renderer_text_new();
    gtk_tree_view_column_pack_start(col, renderer, TRUE);
    gtk_tree_view_column_add_attribute(col, renderer, "text", 0);
    gtk_tree_view_append_column(GTK_TREE_VIEW(explorer.file_list), col);
    
    col = gtk_tree_view_column_new();
    gtk_tree_view_column_set_title(col, "Tipo");
    renderer = gtk_cell_renderer_text_new();
    gtk_tree_view_column_pack_start(col, renderer, TRUE);
    gtk_tree_view_column_add_attribute(col, renderer, "text", 1);
    gtk_tree_view_append_column(GTK_TREE_VIEW(explorer.file_list), col);
    
    g_signal_connect(explorer.file_list, "row-activated", 
                    G_CALLBACK(on_row_activated), &explorer);
    
    gtk_container_add(GTK_CONTAINER(scrolled_window), explorer.file_list);
    

    load_directory(&explorer, g_get_home_dir());
    load_sidebar(&explorer);
    
    gtk_paned_set_position(GTK_PANED(hpaned), 200);
    
 
    gtk_widget_show_all(explorer.window);
    
    gtk_main();
    
    return 0;
}