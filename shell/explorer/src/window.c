#include <canberra.h>
#include <canberra-gtk.h>
#include <glib.h>
#include <gtk/gtk.h>
#include <webkit2/webkit2.h>
#include <wintc/comctl.h>
#include <wintc/comgtk.h>
#include <wintc/shell.h>
#include <wintc/shellext.h>
#include <wintc/shlang.h>

#include "application.h"
#include "loader.h"
#include "sidebar.h"
#include "sidebars/fldrside.h"
#include "sidebars/webside.h"
#include "toolbar.h"
#include "toolbars/stdbar.h"
#include "window.h"

#define EXPLORER_HISTORY_LIMIT 10 // FIXME: Check Windows

//
// PRIVATE ENUMS
//
enum
{
    PROP_NULL,
    PROP_SHEXT_HOST,
    PROP_FOLDER_OPTIONS,
    PROP_EXPLORER_LOADER,
    PROP_INITIAL_PATH,
    PROP_ACTIVE_SIDEBAR,
    N_PROPERTIES
};

enum
{
    SIGNAL_SELECTION_CHANGED = 0,
    N_SIGNALS
};

typedef enum _WinTCExplorerNavMode
{
    WINTC_EXPLORER_NAV_NONE,
    WINTC_EXPLORER_NAV_DEFAULT,
    WINTC_EXPLORER_NAV_GOING_BACK,
    WINTC_EXPLORER_NAV_GOING_FORWARD
} WinTCExplorerNavMode;

//
// FORWARD DECLARATIONS
//
static void wintc_explorer_window_ishext_ui_host_interface_init(
    WinTCIShextUIHostInterface* iface
);
static void wintc_explorer_window_ishext_shell_window_interface_init(
    WinTCIShextShellWindowInterface* iface
);

static void wintc_explorer_window_constructed(
    GObject* object
);
static void wintc_explorer_window_dispose(
    GObject* object
);
static void wintc_explorer_window_finalize(
    GObject* object
);
static void wintc_explorer_window_get_property(
    GObject*    object,
    guint       prop_id,
    GValue*     value,
    GParamSpec* pspec
);
static void wintc_explorer_window_set_property(
    GObject*      object,
    guint         prop_id,
    const GValue* value,
    GParamSpec*   pspec
);

static GtkWidget* wintc_explorer_window_get_ext_widget(
    WinTCIShextUIHost* host,
    guint              ext_id,
    GType              expected_type,
    gpointer           ctx
);

static WinTCIShextView* wintc_explorer_window_x_get_current_view(
    WinTCIShextShellWindow* shwnd
);
static void wintc_explorer_window_x_get_location(
    WinTCIShextShellWindow* shwnd,
    WinTCShextPathInfo*     path_info
);
static WinTCShextBrowserMode wintc_explorer_window_x_get_mode(
    WinTCIShextShellWindow* shwnd
);
gboolean wintc_explorer_window_x_navigate(
    WinTCIShextShellWindow*   shwnd,
    const WinTCShextPathInfo* path_info,
    GError**                  error
);
gboolean wintc_explorer_window_x_navigate_simple(
    WinTCIShextShellWindow* shwnd,
    const gchar*            path,
    GError**                error
);

static void wintc_explorer_window_do_navigation_via_path(
    WinTCExplorerWindow* wnd,
    const gchar*         specified_path
);
static void wintc_explorer_window_do_navigation_via_path_info(
    WinTCExplorerWindow*       wnd,
    const WinTCShextPathInfo*  path_info
);
static void wintc_explorer_window_do_navigation_internet(
    WinTCExplorerWindow* wnd,
    const gchar*         specified_path
);
static void wintc_explorer_window_do_navigation_local(
    WinTCExplorerWindow*      wnd,
    const WinTCShextPathInfo* path_info
);
static gboolean wintc_explorer_window_prepare_path_info_from_path(
    WinTCExplorerWindow* wnd,
    const gchar*         specified_path,
    WinTCShextPathInfo*  path_info,
    GError**             error
);
static void wintc_explorer_window_switch_mode_to(
    WinTCExplorerWindow*    wnd,
    WinTCExplorerWindowMode mode
);
static void wintc_explorer_window_track_selection(
    WinTCExplorerWindow* wnd,
    GList*               items
);
static void wintc_explorer_window_update_file_menu(
    WinTCExplorerWindow* wnd
);
static void wintc_explorer_window_update_history(
    WinTCExplorerWindow* wnd
);

static void action_about(
    GSimpleAction* action,
    GVariant*      parameter,
    gpointer       user_data
);
static void action_close(
    GSimpleAction* action,
    GVariant*      parameter,
    gpointer       user_data
);
static void action_nav_back(
    GSimpleAction* action,
    GVariant*      parameter,
    gpointer       user_data
);
static void action_nav_forward(
    GSimpleAction* action,
    GVariant*      parameter,
    gpointer       user_data
);
static void action_nav_go(
    GSimpleAction* action,
    GVariant*      parameter,
    gpointer       user_data
);
static void action_nav_up(
    GSimpleAction* action,
    GVariant*      parameter,
    gpointer       user_data
);
static void action_refresh(
    GSimpleAction* action,
    GVariant*      parameter,
    gpointer       user_data
);
static void action_select_all(
    GSimpleAction* action,
    GVariant*      parameter,
    gpointer       user_data
);
static void action_select_invert(
    GSimpleAction* action,
    GVariant*      parameter,
    gpointer       user_data
);

static gboolean wintc_explorer_window_activate_view_action(
    WinTCExplorerWindow* wnd,
    const gchar*         action_name,
    GVariant*            parameter
);
static void wintc_explorer_window_handle_key(
    WinTCExplorerWindow* wnd,
    GdkEventKey*         event
);
static void wintc_explorer_window_set_menu_accel(
    GtkBuilder*     builder,
    const gchar*    id,
    guint           accel_key,
    GdkModifierType accel_mods
);

static void on_browser_load_changed(
    WinTCShBrowser*         self,
    WinTCShBrowserLoadEvent load_event,
    gpointer                user_data
);
static void on_menuitem_file_select(
    GtkMenuItem* self,
    gpointer     user_data
);
static void on_listview_browser_event_after(
    GtkWidget* self,
    GdkEvent*  event,
    gpointer   user_data
);
static void on_webkit_browser_notify_title(
    GObject*    self,
    GParamSpec* pspec,
    gpointer    user_data
);
static void on_webkit_browser_load_changed(
    WebKitWebView*  self,
    WebKitLoadEvent load_event,
    gpointer        user_data
);

//
// STATIC DATA
//
static const gchar* S_TITLE_LOCAL        = "Windows Explorer";
static const gchar* S_TITLE_FORMAT_LOCAL = "%s";

static const gchar* S_TITLE_INTERNET        =
    "Microsoft Internet Explorer";
static const gchar* S_TITLE_FORMAT_INTERNET =
    "%s - Microsoft Internet Explorer";

static void action_view_mode(
    GSimpleAction* action,
    GVariant*      value,
    gpointer       user_data
);
static void action_status_bar(
    GSimpleAction* action,
    GVariant*      value,
    gpointer       user_data
);
static void wintc_explorer_window_update_status_bar(
    WinTCExplorerWindow* wnd
);
static void on_status_row_inserted(
    GtkTreeModel* model,
    GtkTreePath*  path,
    GtkTreeIter*  iter,
    gpointer      user_data
);
static void on_status_row_deleted(
    GtkTreeModel* model,
    GtkTreePath*  path,
    gpointer      user_data
);

static GActionEntry s_window_actions[] = {
    {
        .name         = "status-bar",
        .state        = "false",
        .change_state = action_status_bar
    },
    {
        .name           = "view-mode",
        .parameter_type = "s",
        .state          = "'icons'",
        .change_state   = action_view_mode
    },
    {
        .name           = "about",
        .activate       = action_about,
        .parameter_type = NULL,
        .state          = NULL,
        .change_state   = NULL
    },
    {
        .name           = "close",
        .activate       = action_close,
        .parameter_type = NULL,
        .state          = NULL,
        .change_state   = NULL
    },
    {
        .name           = "nav-back",
        .activate       = action_nav_back,
        .parameter_type = NULL,
        .state          = NULL,
        .change_state   = NULL
    },
    {
        .name           = "nav-forward",
        .activate       = action_nav_forward,
        .parameter_type = NULL,
        .state          = NULL,
        .change_state   = NULL
    },
    {
        .name           = "nav-go",
        .activate       = action_nav_go,
        .parameter_type = "s",
        .state          = NULL,
        .change_state   = NULL
    },
    {
        .name           = "nav-up",
        .activate       = action_nav_up,
        .parameter_type = NULL,
        .state          = NULL,
        .change_state   = NULL
    },
    {
        .name           = "refresh",
        .activate       = action_refresh,
        .parameter_type = NULL,
        .state          = NULL,
        .change_state   = NULL
    },
    {
        .name           = "select-all",
        .activate       = action_select_all,
        .parameter_type = NULL,
        .state          = NULL,
        .change_state   = NULL
    },
    {
        .name           = "select-invert",
        .activate       = action_select_invert,
        .parameter_type = NULL,
        .state          = NULL,
        .change_state   = NULL
    }
};

static GParamSpec* wintc_explorer_window_properties[N_PROPERTIES] = { 0 };
static gint        wintc_explorer_window_signals[N_SIGNALS]       = { 0 };

//
// GTK OOP CLASS/INSTANCE DEFINITIONS
//
struct _WinTCExplorerWindowClass
{
    GtkApplicationWindowClass __parent__;
};

struct _WinTCExplorerWindow
{
    GtkApplicationWindow __parent__;

    // Shell stuff
    //
    WinTCShBrowser*       browser;
    WinTCShFolderOptions* fldr_opts;
    WinTCShextHost*       shext_host;

    GHashTable* map_lib_to_toolbar_info;
    GtkWidget*  latest_toolbar;

    // State
    //
    gchar* initial_path;

    WinTCShextPathInfo local_path;
    gchar*             internet_path;

    WinTCExplorerWindowMode mode;

    WinTCExplorerLoader* loader;

    gchar*                active_sidebar_id;
    WinTCExplorerSidebar* active_sidebar;

    WinTCShextUIController* ctl_adr;
    WinTCExplorerToolbar*   toolbar_std;

    GList*               history_backward;
    GList*               history_forward;
    gboolean             nav_interactive;
    WinTCExplorerNavMode nav_mode;

    // UI
    //
    WinTCShListViewBehaviour* behaviour_icons;
    GActionGroup*             view_actions;

    GList* last_selection;

    // File menu (dynamic, built from the current view)
    //
    GMenu*     menu_file;
    GtkWidget* menuitem_file;

    GtkWidget* pane_view;
    GtkWidget* status_bar;
    GtkWidget* status_count;
    GtkWidget* status_place;
    guint      status_update_id;

    GtkWidget* box_toolbars;

    GtkWidget* scrollwnd_main;
    GtkWidget* listview_browser;
    GtkWidget* webkit_browser;

    GtkWidget* throbber;
    guint      throbber_anim_id;
};

//
// GTK TYPE DEFINITION & CTORS
//
G_DEFINE_TYPE_WITH_CODE(
    WinTCExplorerWindow,
    wintc_explorer_window,
    GTK_TYPE_APPLICATION_WINDOW,
    G_IMPLEMENT_INTERFACE(
        WINTC_TYPE_ISHEXT_UI_HOST,
        wintc_explorer_window_ishext_ui_host_interface_init
    )
    G_IMPLEMENT_INTERFACE(
        WINTC_TYPE_ISHEXT_SHELL_WINDOW,
        wintc_explorer_window_ishext_shell_window_interface_init
    )
)

static void wintc_explorer_window_class_init(
    WinTCExplorerWindowClass* klass
)
{
    GObjectClass* object_class = G_OBJECT_CLASS(klass);

    object_class->constructed  = wintc_explorer_window_constructed;
    object_class->dispose      = wintc_explorer_window_dispose;
    object_class->finalize     = wintc_explorer_window_finalize;
    object_class->get_property = wintc_explorer_window_get_property;
    object_class->set_property = wintc_explorer_window_set_property;

    wintc_explorer_window_properties[PROP_SHEXT_HOST] =
        g_param_spec_object(
            "shext-host",
            "ShextHost",
            "The shell extension host object to use.",
            WINTC_TYPE_SHEXT_HOST,
            G_PARAM_WRITABLE | G_PARAM_CONSTRUCT_ONLY
        );
    wintc_explorer_window_properties[PROP_FOLDER_OPTIONS] =
        g_param_spec_object(
            "folder-options",
            "FolderOptions",
            "The folder options object to use",
            WINTC_TYPE_SH_FOLDER_OPTIONS,
            G_PARAM_WRITABLE | G_PARAM_CONSTRUCT_ONLY
        );
    wintc_explorer_window_properties[PROP_EXPLORER_LOADER] =
        g_param_spec_object(
            "explorer-loader",
            "ExplorerLoader",
            "The explorer sidebar and toolbar loader host object to use.",
            WINTC_TYPE_EXPLORER_LOADER,
            G_PARAM_WRITABLE | G_PARAM_CONSTRUCT_ONLY
        );
    wintc_explorer_window_properties[PROP_INITIAL_PATH] =
        g_param_spec_string(
            "initial-path",
            "InitialPath",
            "The initial path for the window to open.",
            NULL,
            G_PARAM_WRITABLE | G_PARAM_CONSTRUCT_ONLY
        );
    wintc_explorer_window_properties[PROP_ACTIVE_SIDEBAR] =
        g_param_spec_string(
            "active-sidebar",
            "ActiveSidebar",
            "The currently active sidebar.",
            NULL,
            G_PARAM_READWRITE
        );

    g_object_class_install_properties(
        object_class,
        N_PROPERTIES,
        wintc_explorer_window_properties
    );

    wintc_explorer_window_signals[SIGNAL_SELECTION_CHANGED] =
        g_signal_new(
            "selection-changed",
            G_TYPE_FROM_CLASS(object_class),
            G_SIGNAL_RUN_FIRST,
            0,
            NULL,
            NULL,
            g_cclosure_marshal_VOID__VOID,
            G_TYPE_NONE,
            0
        );
}

static void wintc_explorer_window_init(
    WinTCExplorerWindow* self
)
{
    GtkBuilder* builder;
    GError*     error = NULL;
    GtkWidget*  main_box;

    self->map_lib_to_toolbar_info =
        g_hash_table_new_full(
            g_str_hash,
            g_str_equal,
            NULL,
            (GDestroyNotify) wintc_shext_toolbar_info_free
        );

    // Define GActions
    //
    g_action_map_add_action_entries(
        G_ACTION_MAP(self),
        s_window_actions,
        G_N_ELEMENTS(s_window_actions),
        self
    );

    // FIXME: Defaulting nav-up to disabled, in future this will depend on the
    //        initial location of the explorer window
    //
    g_simple_action_set_enabled(
        G_SIMPLE_ACTION(
            g_action_map_lookup_action(
                G_ACTION_MAP(self),
                "nav-up"
            )
        ),
        FALSE
    );

    // Windows sizes new windows (CW_USEDEFAULT) to 3/4 of the monitor's work
    // area, eg. 768x553 at 1024x768 with the taskbar
    //
    GdkDisplay*  display  = gdk_display_get_default();
    GdkMonitor*  monitor  = NULL;
    GdkRectangle workarea = { 0, 0, 667, 467 }; // ie. 500x350 below

    if (display)
    {
        monitor = gdk_display_get_primary_monitor(display);

        if (!monitor && gdk_display_get_n_monitors(display) > 0)
        {
            monitor = gdk_display_get_monitor(display, 0);
        }
    }

    if (monitor)
    {
        gdk_monitor_get_workarea(monitor, &workarea);
    }

    gtk_window_set_default_size(
        GTK_WINDOW(self),
        workarea.width  * 3 / 4,
        workarea.height * 3 / 4
    );

    // Initialize UI
    //
    g_type_ensure(WINTC_TYPE_CTL_ANIMATION);

    builder =
        gtk_builder_new_from_resource(
            "/uk/oddmatics/wintc/explorer/explorer.ui"
        );

    wintc_lc_builder_preprocess_widget_text(builder);

    main_box = GTK_WIDGET(gtk_builder_get_object(builder, "main-box"));

    self->box_toolbars =
        GTK_WIDGET(gtk_builder_get_object(builder, "box-toolbars"));
    self->pane_view =
        GTK_WIDGET(gtk_builder_get_object(builder, "pane-view"));
    self->throbber =
        GTK_WIDGET(gtk_builder_get_object(builder, "throbber"));
    self->menuitem_file =
        GTK_WIDGET(gtk_builder_get_object(builder, "menuitem-file"));

    // Show the shortcuts in the Edit menu like Windows does
    //
    wintc_explorer_window_set_menu_accel(
        builder,
        "menuitem-cut",
        GDK_KEY_X,
        GDK_CONTROL_MASK
    );
    wintc_explorer_window_set_menu_accel(
        builder,
        "menuitem-copy",
        GDK_KEY_C,
        GDK_CONTROL_MASK
    );
    wintc_explorer_window_set_menu_accel(
        builder,
        "menuitem-paste",
        GDK_KEY_V,
        GDK_CONTROL_MASK
    );
    wintc_explorer_window_set_menu_accel(
        builder,
        "menuitem-select-all",
        GDK_KEY_A,
        GDK_CONTROL_MASK
    );

    self->status_bar   = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    self->status_count = gtk_label_new(NULL);
    self->status_place = gtk_label_new("My Computer"); // FIXME: Localise

    wintc_widget_add_style_class(self->status_bar, "wintc-explorer-status");
    wintc_widget_add_style_class(self->status_place, "place");
    gtk_label_set_xalign(GTK_LABEL(self->status_count), 0.0f);
    gtk_label_set_xalign(GTK_LABEL(self->status_place), 0.0f);
    gtk_box_pack_start(GTK_BOX(self->status_bar), self->status_count,
                       TRUE, TRUE, 0);
    gtk_box_pack_end(GTK_BOX(self->status_bar), self->status_place,
                     FALSE, FALSE, 0);
    gtk_widget_set_no_show_all(self->status_bar, TRUE);
    gtk_widget_show(self->status_count);
    gtk_widget_show(self->status_place);
    gtk_box_pack_end(GTK_BOX(main_box), self->status_bar, FALSE, FALSE, 0);

    gtk_container_add(GTK_CONTAINER(self), main_box);

    // Set up the File menu, the content is populated from the current view
    // each time the menu is opened
    //
    self->menu_file = g_menu_new();

    gtk_menu_item_set_submenu(
        GTK_MENU_ITEM(self->menuitem_file),
        gtk_menu_new_from_model(G_MENU_MODEL(self->menu_file))
    );

    g_signal_connect(
        self->menuitem_file,
        "select",
        G_CALLBACK(on_menuitem_file_select),
        self
    );

    wintc_explorer_window_update_file_menu(self);

    g_object_unref(builder);

    // FIXME: Temporary pane setup
    //
    self->scrollwnd_main = gtk_scrolled_window_new(NULL, NULL);

    gtk_paned_pack2(
        GTK_PANED(self->pane_view),
        self->scrollwnd_main,
        TRUE,
        TRUE
    );

    // FIXME: Standard toolbar is being manually inserted and relies on old
    //        code for now
    //
    self->toolbar_std =
        wintc_exp_standard_toolbar_new(self);

    gtk_container_add(
        GTK_CONTAINER(self->box_toolbars),
        wintc_explorer_toolbar_get_toolbar(self->toolbar_std)
    );

    // Init toolbars
    //
    GList* list_toolbars =
        wintc_shext_ext_get_toolbar_apis(
            WINTC_SHEXT_SHWND_KIND_BROWSER
        );

    for (GList* iter = list_toolbars; iter; iter = iter->next)
    {
        WinTCShextToolbarInfo* toolbar_info =
            (WinTCShextToolbarInfo*) iter->data;

        if (!toolbar_info->fn_shext(self, &error))
        {
            wintc_log_error_and_clear(&error);
            continue;
        }

        if (!(self->latest_toolbar))
        {
            g_warning(
                "explorer: %s was loaded but didn't create a toolbar",
                toolbar_info->soname
            );

            continue;
        }

        toolbar_info->toolbar = g_steal_pointer(&(self->latest_toolbar));

        g_hash_table_insert(
            self->map_lib_to_toolbar_info,
            toolbar_info->soname,
            g_steal_pointer(&(iter->data)) // toolbar_info
        );
    }

    g_clear_list(
        &list_toolbars,
        (GDestroyNotify) wintc_shext_toolbar_info_free
    );

    // FIXME: Manually insert the Address Bar, hacky
    //
    WinTCShextToolbarInfo* tb_adrbar =
        g_hash_table_lookup(
            self->map_lib_to_toolbar_info,
            "libwintc-toolbar-address.so"
        );

    if (tb_adrbar)
    {
        gtk_container_add(
            GTK_CONTAINER(self->box_toolbars),
            tb_adrbar->toolbar
        );
    }
    else
    {
        g_warning("%s", "explorer: could not find Address Bar");
    }

    // Attempt to set the throbber pixbuf
    //
    GdkPixbuf* throbber_pixbuf =
        wintc_explorer_application_get_throbber_pixbuf();

    if (throbber_pixbuf)
    {
        self->throbber_anim_id =
            wintc_ctl_animation_add_framesheet(
                WINTC_CTL_ANIMATION(self->throbber),
                throbber_pixbuf,
                50
            );
    }
}

static void wintc_explorer_window_ishext_ui_host_interface_init(
    WinTCIShextUIHostInterface* iface
)
{
    iface->get_ext_widget = wintc_explorer_window_get_ext_widget;
}

static void wintc_explorer_window_ishext_shell_window_interface_init(
    WinTCIShextShellWindowInterface* iface
)
{
    iface->get_location     = wintc_explorer_window_x_get_location;
    iface->get_mode         = wintc_explorer_window_x_get_mode;
    iface->navigate         = wintc_explorer_window_x_navigate;
    iface->navigate_simple  = wintc_explorer_window_x_navigate_simple;
    iface->get_current_view = wintc_explorer_window_x_get_current_view;
}

//
// CLASS VIRTUAL METHODS
//
static void wintc_explorer_window_constructed(
    GObject* object
)
{
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(object);

    if (!wnd->shext_host)
    {
        g_critical("%s", "explorer: window has no shext host");
        return;
    }

    if (!wnd->fldr_opts)
    {
        wnd->fldr_opts = wintc_sh_folder_options_new();
    }

    // Handle initial path
    //
    wnd->nav_interactive = TRUE;

    // Both the Windows Explorer launcher and folder shortcuts use the same
    // task pane. The Folders button remains an explicit choice.
    wintc_explorer_window_toggle_sidebar(
        wnd,
        WINTC_EXPLORER_SIDEBAR_ID_WEB
    );

    wintc_explorer_window_do_navigation_via_path(
        wnd,
        wnd->initial_path ? wnd->initial_path :
            wintc_sh_get_place_path(WINTC_SH_PLACE_DOCUMENTS)
    );

    (G_OBJECT_CLASS(wintc_explorer_window_parent_class))->constructed(object);
}

static void wintc_explorer_window_dispose(
    GObject* object
)
{
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(object);

    g_clear_handle_id(&(wnd->status_update_id), g_source_remove);
    g_clear_object(&(wnd->behaviour_icons));
    g_clear_object(&(wnd->view_actions));
    g_clear_object(&(wnd->menu_file));
    g_clear_object(&(wnd->browser));
    g_clear_object(&(wnd->fldr_opts));
    g_clear_object(&(wnd->shext_host));

    g_clear_object(&(wnd->listview_browser));
    g_clear_object(&(wnd->webkit_browser));

    g_clear_object(&(wnd->loader));
    g_clear_object(&(wnd->active_sidebar));
    g_clear_object(&(wnd->ctl_adr));
    g_clear_object(&(wnd->toolbar_std));

    g_clear_list(
        &(wnd->history_backward),
        (GDestroyNotify) wintc_shext_path_info_free
    );
    g_clear_list(
        &(wnd->history_forward),
        (GDestroyNotify) wintc_shext_path_info_free
    );
    g_clear_list(&(wnd->last_selection), NULL);

    if (wnd->map_lib_to_toolbar_info)
    {
        g_hash_table_destroy(
            g_steal_pointer(&(wnd->map_lib_to_toolbar_info))
        );
    }

    (G_OBJECT_CLASS(wintc_explorer_window_parent_class))->dispose(object);
}

static void wintc_explorer_window_finalize(
    GObject* object
)
{
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(object);

    g_free(wnd->active_sidebar_id);
    g_free(wnd->initial_path);
    g_free(wnd->internet_path);
    wintc_shext_path_info_free_data(&(wnd->local_path));

    (G_OBJECT_CLASS(wintc_explorer_window_parent_class))->finalize(object);
}

static void wintc_explorer_window_get_property(
    GObject*    object,
    guint       prop_id,
    GValue*     value,
    GParamSpec* pspec
)
{
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(object);

    switch (prop_id)
    {
        case PROP_ACTIVE_SIDEBAR:
            g_value_set_string(value, wnd->active_sidebar_id);
            break;

        default:
            G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
            break;
    }
}

static void wintc_explorer_window_set_property(
    GObject*      object,
    guint         prop_id,
    const GValue* value,
    GParamSpec*   pspec
)
{
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(object);

    switch (prop_id)
    {
        case PROP_SHEXT_HOST:
            wnd->shext_host = g_value_dup_object(value);
            break;

        case PROP_FOLDER_OPTIONS:
            wnd->fldr_opts = g_value_dup_object(value);
            break;

        case PROP_EXPLORER_LOADER:
            wnd->loader = g_value_dup_object(value);
            break;

        case PROP_INITIAL_PATH:
        {
            const gchar* uri = g_value_get_string(value);

            if (!uri)
            {
                break;
            }

            // FIXME: We don't handle extended paths yet!
            //
            WinTCShextPathInfo path_info = { 0 };

            wintc_shext_path_info_demangle_uri(
                &path_info,
                uri
            );

            wnd->initial_path =
                g_steal_pointer(&(path_info.base_path));

            wintc_shext_path_info_free_data(&path_info);

            break;
        }

        case PROP_ACTIVE_SIDEBAR:
            // Check if this is a nothing burger
            //
            if (
                g_strcmp0(
                    wnd->active_sidebar_id,
                    g_value_get_string(value)
                ) == 0
            )
            {
                break;
            }

            if (wnd->active_sidebar)
            {
                gtk_container_remove(
                    GTK_CONTAINER(wnd->pane_view),
                    gtk_paned_get_child1(GTK_PANED(wnd->pane_view))
                );

                g_clear_object(&(wnd->active_sidebar));
            }

            g_free(wnd->active_sidebar_id);
            wnd->active_sidebar_id = g_value_dup_string(value);

            if (wnd->active_sidebar_id)
            {
                GType sidebar_type =
                    wintc_explorer_loader_lookup_sidebar_type(
                        wnd->loader,
                        wnd->active_sidebar_id
                    );

                if (!sidebar_type)
                {
                    // Safety - set toolbar to NULL
                    //
                    g_object_set(
                        wnd,
                        "active-sidebar", NULL,
                        NULL
                    );
                    break;
                }

                wnd->active_sidebar =
                    WINTC_EXPLORER_SIDEBAR(
                        g_object_new(
                            sidebar_type,
                            "owner-explorer", wnd,
                            NULL
                        )
                    );

                gtk_paned_pack1(
                    GTK_PANED(wnd->pane_view),
                    wintc_explorer_sidebar_get_root_widget(
                        wnd->active_sidebar
                    ),
                    FALSE,
                    FALSE
                );

                // Set split width based on if an actual sidebar is visible or
                // if it's the web view sidebar
                //
                static const gchar* k_paned_nosplit = "nosplit";

                if (sidebar_type == WINTC_TYPE_EXP_WEB_SIDEBAR)
                {
                    wintc_widget_add_style_class(
                        wnd->pane_view,
                        k_paned_nosplit
                    );
                }
                else
                {
                    wintc_widget_remove_style_class(
                        wnd->pane_view,
                        k_paned_nosplit
                    );
                }
            }

            break;

        default:
            G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
            break;
    }
}

//
// INTERFACE METHODS (WinTCIShextUIHost)
//
static GtkWidget* wintc_explorer_window_get_ext_widget(
    WinTCIShextUIHost* host,
    guint              ext_id,
    GType              expected_type,
    gpointer           ctx
)
{
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(host);

    switch ((WinTCShextShellWindowExtension) ext_id)
    {
        // Toolbars - ctx is the toolbar created by the shell extension, we
        // simply host it
        //
        case WINTC_SHEXT_SHWND_HOSTEXT_TOOLBAR:
            if (
                expected_type != GTK_TYPE_TOOLBAR ||
                !GTK_IS_TOOLBAR(ctx)
            )
            {
                g_critical(
                    "%s",
                    "explorer: toolbar requested, but toolbar not expected"
                );
                return NULL;
            }

            if (wnd->latest_toolbar)
            {
                g_critical(
                    "%s",
                    "explorer: attempted to create more than one toolbar"
                );
                return NULL;
            }

            wnd->latest_toolbar = GTK_WIDGET(ctx);
            g_object_ref(wnd->latest_toolbar);

            return ctx;

        default:
            g_critical("explorer: invalid extension requested: %d", ext_id);
            return NULL;
    }
}

//
// INTERFACE METHODS (WinTCIShextShellWindow)
//
static WinTCIShextView* wintc_explorer_window_x_get_current_view(
    WinTCIShextShellWindow* shwnd
)
{
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(shwnd);

    if (wnd->mode != WINTC_EXPLORER_WINDOW_MODE_LOCAL || !(wnd->browser))
    {
        return NULL;
    }

    return wintc_sh_browser_get_current_view(wnd->browser);
}

static void wintc_explorer_window_x_get_location(
    WinTCIShextShellWindow* shwnd,
    WinTCShextPathInfo*     path_info
)
{
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(shwnd);

    // FIXME: temp - using internal API modes
    //
    switch (wnd->mode)
    {
        case WINTC_EXPLORER_WINDOW_MODE_LOCAL:
            if (!wnd->local_path.base_path)
            {
                return;
            }

            wintc_shext_path_info_copy(
                path_info,
                &(wnd->local_path)
            );

            break;

        case WINTC_EXPLORER_WINDOW_MODE_INTERNET:
            wintc_shext_path_info_free_data(path_info);

            path_info->base_path = g_strdup(wnd->internet_path);

            break;

        default:
            g_critical("explorer: in invalid state %d", wnd->mode);
            break;
    }
}

static WinTCShextBrowserMode wintc_explorer_window_x_get_mode(
    WinTCIShextShellWindow* shwnd
)
{
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(shwnd);

    // FIXME: temp - translating from internal API atm
    //
    return (WinTCShextBrowserMode) wnd->mode;
}

gboolean wintc_explorer_window_x_navigate(
    WinTCIShextShellWindow*   shwnd,
    const WinTCShextPathInfo* path_info,
    WINTC_UNUSED(GError** error)
)
{
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(shwnd);

    // FIXME: Shift the implementation to here
    //
    wintc_explorer_window_do_navigation_via_path_info(
        wnd,
        path_info
    );

    return TRUE;
}

gboolean wintc_explorer_window_x_navigate_simple(
    WinTCIShextShellWindow* shwnd,
    const gchar*            path,
    WINTC_UNUSED(GError** error)
)
{
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(shwnd);

    // FIXME: Shift the implementation to here
    //
    wintc_explorer_window_do_navigation_via_path(
        wnd,
        path
    );

    return TRUE;
}

//
// PUBLIC FUNCTIONS
//
GtkWidget* wintc_explorer_window_new(
    WinTCExplorerApplication* app,
    WinTCShextHost*           shext_host,
    WinTCShFolderOptions*     fldr_opts,
    WinTCExplorerLoader*      loader,
    const gchar*              initial_path
)
{
    return GTK_WIDGET(
        g_object_new(
            WINTC_TYPE_EXPLORER_WINDOW,
            "application",     GTK_APPLICATION(app),
            "shext-host",      shext_host,
            "folder-options",  fldr_opts,
            "explorer-loader", loader,
            "initial-path",    initial_path,
            NULL
        )
    );
}

WinTCShBrowser* wintc_explorer_window_get_browser(
    WinTCExplorerWindow* wnd
)
{
    return wnd->browser;
}

void wintc_explorer_window_get_location(
    WinTCExplorerWindow* wnd,
    WinTCShextPathInfo*  path_info
)
{
    switch (wnd->mode)
    {
        case WINTC_EXPLORER_WINDOW_MODE_LOCAL:
            if (!wnd->local_path.base_path)
            {
                return;
            }

            wintc_shext_path_info_copy(
                path_info,
                &(wnd->local_path)
            );

            break;

        case WINTC_EXPLORER_WINDOW_MODE_INTERNET:
            wintc_shext_path_info_free_data(path_info);

            path_info->base_path = g_strdup(wnd->internet_path);

            break;

        default:
            g_critical("explorer: cannot get location - invalid mode");
            break;
    }
}

WinTCExplorerWindowMode wintc_explorer_window_get_mode(
    WinTCExplorerWindow* wnd
)
{
    return wnd->mode;
}

GList* wintc_explorer_window_get_selected_items(
    WinTCExplorerWindow* wnd
)
{
    if (wnd->mode != WINTC_EXPLORER_WINDOW_MODE_LOCAL)
    {
        return NULL;
    }

    // FIXME: Depends what's focused, or focused last I guess - for now just
    //        use the icon view
    //
    return wintc_sh_list_view_behaviour_get_selected_items(
        wnd->behaviour_icons
    );
}

void wintc_explorer_window_toggle_sidebar(
    WinTCExplorerWindow* wnd,
    const gchar*         sidebar_id
)
{
    const gchar* to_select =
        g_strcmp0(wnd->active_sidebar_id, sidebar_id) == 0 ?
            NULL : sidebar_id;

    // Closing Folders or Search restores the common tasks.
    //
    if (!to_select)
    {
        to_select = WINTC_EXPLORER_SIDEBAR_ID_WEB;
    }

    g_object_set(
        wnd,
        "active-sidebar", to_select,
        NULL
    );
}

//
// PRIVATE FUNCTIONS
//
static void wintc_explorer_window_do_navigation_via_path(
    WinTCExplorerWindow* wnd,
    const gchar*         specified_path
)
{
    GError*            error     = NULL;
    WinTCShextPathInfo path_info = { 0 };

    if (
        !wintc_explorer_window_prepare_path_info_from_path(
            wnd,
            specified_path,
            &path_info,
            &error
        )
    )
    {
        wintc_display_error_and_clear(&error, GTK_WINDOW(wnd));
        return;
    }

    //
    // Hand over to the path_info func to do the remaining routing
    //
    wintc_explorer_window_do_navigation_via_path_info(
        wnd,
        &path_info
    );

    wintc_shext_path_info_free_data(&path_info);
}

static void wintc_explorer_window_do_navigation_via_path_info(
    WinTCExplorerWindow*       wnd,
    const WinTCShextPathInfo*  path_info
)
{
    wintc_ctl_animation_play(
        WINTC_CTL_ANIMATION(wnd->throbber),
        wnd->throbber_anim_id,
        0,
        WINTC_CTL_ANIMATION_INFINITE
    );

    if (!path_info->base_path)
    {
        g_critical(
            "%s",
            "explorer: nav via path info, no base path"
        );

        return;
    }

    // Don't bother navigating if there's nowhere to go!
    //
    if (g_strcmp0(path_info->base_path, "") == 0)
    {
        return;
    }

    // Update the browser history
    //
    wintc_explorer_window_update_history(wnd);

    // Check out how we should navigate - local or IE?
    //
    const gchar* uri_scheme = g_uri_peek_scheme(path_info->base_path);

    if (
        g_strcmp0(uri_scheme, "http")  == 0 ||
        g_strcmp0(uri_scheme, "https") == 0
    )
    {
        wintc_explorer_window_do_navigation_internet(
            wnd,
            path_info->base_path
        );
    }
    else
    {
        wintc_explorer_window_do_navigation_local(
            wnd,
            path_info
        );
    }
}

static void wintc_explorer_window_do_navigation_internet(
    WinTCExplorerWindow* wnd,
    const gchar*         uri
)
{
    wintc_explorer_window_switch_mode_to(
        wnd,
        WINTC_EXPLORER_WINDOW_MODE_INTERNET
    );

    webkit_web_view_load_uri(
        WEBKIT_WEB_VIEW(wnd->webkit_browser),
        uri
    );
}

static void wintc_explorer_window_do_navigation_local(
    WinTCExplorerWindow*      wnd,
    const WinTCShextPathInfo* path_info
)
{
    GError* error = NULL;

    wintc_explorer_window_switch_mode_to(
        wnd,
        WINTC_EXPLORER_WINDOW_MODE_LOCAL
    );

    // Attempt the navigation
    //
    if (
        !wintc_sh_browser_set_location(
            wnd->browser,
            path_info,
            &error
        )
    )
    {
        wintc_nice_error_and_clear(&error, GTK_WINDOW(wnd));
        return;
    }

    wintc_shext_path_info_copy(
        &(wnd->local_path),
        path_info
    );
}

static gboolean wintc_explorer_window_prepare_path_info_from_path(
    WinTCExplorerWindow* wnd,
    const gchar*         specified_path,
    WinTCShextPathInfo*  path_info,
    GError**             error
)
{
    // If the path starts with '::' then assume it's a GUID and shouldn't be
    // touched
    //
    if (g_str_has_prefix(specified_path, "::"))
    {
        path_info->base_path = g_strdup(specified_path);

        return TRUE;
    }

    // If the path starts with a leading slash '/' then assume an absolute file
    // system path
    //
    if (g_str_has_prefix(specified_path, "/"))
    {
        path_info->base_path =
            g_strdup_printf("file://%s", specified_path);

        return TRUE;
    }

    // If the path looks like a website URL with no scheme, prepend the scheme
    // (eg. bbc.co.uk/news)
    //
    static GRegex* regex_looks_webish = NULL;

    if (!regex_looks_webish)
    {
        regex_looks_webish =
            g_regex_new(
                "^[a-z0-9-]+(\\.[a-z0-9-]+)+(\\/.*)?$",
                G_REGEX_CASELESS,
                0,
                error
            );

        if (!regex_looks_webish)
        {
            return FALSE;
        }
    }

    if (g_regex_match(regex_looks_webish, specified_path, 0, NULL))
    {
        path_info->base_path =
            g_strdup_printf("http://%s", specified_path);

        return TRUE;
    }

    // If the path is a URL, handle it here
    //
    if (g_uri_peek_scheme(specified_path))
    {
        path_info->base_path = g_strdup(specified_path);

        return TRUE;
    }

    // Resolution now depends on mode...
    //
    switch (wnd->mode)
    {
        // For the local system, assume it's a relative path
        //
        case WINTC_EXPLORER_WINDOW_MODE_LOCAL:
            path_info->base_path     = g_strdup(wnd->local_path.base_path);
            path_info->extended_path = g_strdup(specified_path);

            break;

        // For the Internet, treat it as a search query
        //
        // FIXME: Handle configurable search engine here
        //
        case WINTC_EXPLORER_WINDOW_MODE_INTERNET:
            path_info->base_path =
                g_strdup_printf(
                    "https://www.google.com/search?q=\"%s\"",
                    specified_path
                );

            break;

        default: break;
    }

    return FALSE;
}

static void wintc_explorer_window_switch_mode_to(
    WinTCExplorerWindow*    wnd,
    WinTCExplorerWindowMode mode
)
{
    if (mode == wnd->mode)
    {
        return;
    }

    // Close existing mode
    //
    switch (wnd->mode)
    {
        case WINTC_EXPLORER_WINDOW_MODE_LOCAL:
            if (wnd->listview_browser)
            {
                gtk_container_remove(
                    GTK_CONTAINER(wnd->scrollwnd_main),
                    wnd->listview_browser
                );
            }

            break;

        case WINTC_EXPLORER_WINDOW_MODE_INTERNET:
            if (wnd->webkit_browser)
            {
                gtk_container_remove(
                    GTK_CONTAINER(wnd->scrollwnd_main),
                    wnd->webkit_browser
                );
            }

            break;

        default: break;
    }

    // Open new mode
    //
    gchar* wnd_title = NULL;

    wnd->mode = mode;

    switch (wnd->mode)
    {
        case WINTC_EXPLORER_WINDOW_MODE_LOCAL:
            if (!wnd->listview_browser)
            {
                wnd->listview_browser = wintc_ctl_list_view_new();

                wintc_ctl_list_view_set_auto_arrange(
                    WINTC_CTL_LIST_VIEW(wnd->listview_browser),
                    TRUE
                );

                g_object_ref(wnd->listview_browser);

                // Set up shell browser
                //
                wnd->browser =
                    wintc_sh_browser_new(
                        wnd->shext_host,
                        wnd->fldr_opts
                    );

                g_signal_connect(
                    wnd->browser,
                    "load-changed",
                    G_CALLBACK(on_browser_load_changed),
                    wnd
                );

                // Link up with UI
                //
                wnd->behaviour_icons =
                    wintc_sh_list_view_behaviour_new(
                        WINTC_CTL_LIST_VIEW(wnd->listview_browser),
                        wnd->browser
                    );

                g_signal_connect(
                    wnd->listview_browser,
                    "event-after",
                    G_CALLBACK(on_listview_browser_event_after),
                    wnd
                );

                GtkTreeModel* model = wintc_ctl_list_view_get_model(
                    WINTC_CTL_LIST_VIEW(wnd->listview_browser)
                );

                g_signal_connect_object(model, "row-inserted",
                    G_CALLBACK(on_status_row_inserted), wnd, 0);
                g_signal_connect_object(model, "row-deleted",
                    G_CALLBACK(on_status_row_deleted), wnd, 0);

                gtk_widget_show(wnd->listview_browser);
            }

            // Update view
            //
            wnd_title = g_strdup_printf("%s", S_TITLE_LOCAL);

            gtk_window_set_icon_name(
                GTK_WINDOW(wnd),
                "explorer"
            );

            gtk_container_add(
                GTK_CONTAINER(wnd->scrollwnd_main),
                wnd->listview_browser
            );

            gtk_widget_grab_focus(
                wnd->listview_browser
            );

            break;

        case WINTC_EXPLORER_WINDOW_MODE_INTERNET:
            if (!wnd->webkit_browser)
            {
                wnd->webkit_browser = webkit_web_view_new();

                g_object_ref(wnd->webkit_browser);

                // Connect signals
                //
                g_signal_connect(
                    wnd->webkit_browser,
                    "load-changed",
                    G_CALLBACK(on_webkit_browser_load_changed),
                    wnd
                );
                g_signal_connect(
                    wnd->webkit_browser,
                    "notify::title",
                    G_CALLBACK(on_webkit_browser_notify_title),
                    wnd
                );

                gtk_widget_show(wnd->webkit_browser);
            }

            // Update view
            //
            wnd_title = g_strdup_printf("%s", S_TITLE_INTERNET);

            gtk_window_set_icon_name(
                GTK_WINDOW(wnd),
                "text-html"
            );

            gtk_container_add(
                GTK_CONTAINER(wnd->scrollwnd_main),
                wnd->webkit_browser
            );

            gtk_widget_grab_focus(
                wnd->webkit_browser
            );

            break;

        default:
            g_critical("explorer: unknown window mode %d", mode);
            break;
    }

    gtk_window_set_title(
        GTK_WINDOW(wnd),
        wnd_title
    );

    g_free(wnd_title);

    wintc_explorer_window_update_status_bar(wnd);

    // Emit signal for things like toolbars etc.
    //
    _wintc_ishext_shell_window_mode_changed(
        WINTC_ISHEXT_SHELL_WINDOW(wnd)
    );
}

static void wintc_explorer_window_track_selection(
    WinTCExplorerWindow* wnd,
    GList*               items
)
{
    GList* iter_last = wnd->last_selection;
    GList* iter_new  = items;

    while (
        iter_last && iter_new &&
        iter_last->data == iter_new->data
    )
    {
        iter_last = iter_last->next;
        iter_new  = iter_new->next;
    }

    if (!iter_last && !iter_new)
    {
        return;
    }

    // The selection is different, let anyone interested (eg. the details in
    // the web view sidebar) know about it
    //
    g_list_free(wnd->last_selection);
    wnd->last_selection = g_list_copy(items);
    wintc_explorer_window_update_status_bar(wnd);

    g_signal_emit(
        wnd,
        wintc_explorer_window_signals[SIGNAL_SELECTION_CHANGED],
        0
    );
}

static void wintc_explorer_window_update_file_menu(
    WinTCExplorerWindow* wnd
)
{
    GList*           items = NULL;
    GMenuModel*      model = NULL;
    WinTCIShextView* view  = NULL;

    g_menu_remove_all(wnd->menu_file);

    // Retrieve the operations from the view - either for the selected item,
    // or for the view itself if nothing is selected
    //
    if (
        wnd->mode == WINTC_EXPLORER_WINDOW_MODE_LOCAL &&
        wnd->browser
    )
    {
        view = wintc_sh_browser_get_current_view(wnd->browser);
    }

    if (view)
    {
        items = wintc_explorer_window_get_selected_items(wnd);
    }

    wintc_explorer_window_track_selection(wnd, items);

    if (view)
    {
        if (items)
        {
            model =
                wintc_ishext_view_get_operations_for_item(
                    view,
                    GPOINTER_TO_UINT(items->data)
                );
        }
        else
        {
            model = wintc_ishext_view_get_operations_for_view(view);
        }

        // NOTE: The view takes ownership of the item list
        //
        if (wnd->view_actions)
        {
            wintc_ishext_view_update_actions(
                view,
                wnd->view_actions,
                g_steal_pointer(&items)
            );
        }

        g_list_free(items);
    }

    if (model)
    {
        gint n_items = g_menu_model_get_n_items(model);

        for (gint i = 0; i < n_items; i++)
        {
            GMenuItem* item = g_menu_item_new_from_model(model, i);

            g_menu_append_item(wnd->menu_file, item);

            g_object_unref(item);
        }

        g_object_unref(model);
    }

    // Close is always present at the end
    //
    GMenu* section_close = g_menu_new();

    g_menu_append(
        section_close,
        wintc_lc_get_control_text(WINTC_CTLTXT_CLOSE, WINTC_PUNC_NONE),
        "win.close"
    );

    g_menu_append_section(
        wnd->menu_file,
        NULL,
        G_MENU_MODEL(section_close)
    );

    g_object_unref(section_close);
    g_list_free(items);
}

static void wintc_explorer_window_update_history(
    WinTCExplorerWindow* wnd
)
{
    WinTCShextPathInfo path_info = { 0 };

    if (wnd->mode != WINTC_EXPLORER_WINDOW_MODE_INVALID)
    {
        wintc_explorer_window_get_location(
            wnd,
            &path_info
        );
    }

    switch (wnd->nav_mode)
    {
        // No specific state - do not record history
        //
        case WINTC_EXPLORER_NAV_NONE: break;

        // Default - push to back history, erase forward history
        //
        case WINTC_EXPLORER_NAV_DEFAULT:
        {
            // Push
            //
            WinTCShextPathInfo* n_path_info = g_new0(WinTCShextPathInfo, 1);

            wintc_shext_path_info_move(
                n_path_info,
                &path_info
            );

            wnd->history_backward =
                g_list_prepend(
                    wnd->history_backward,
                    n_path_info
                );

            // Erase
            //
            g_list_free_full(
                g_steal_pointer(&(wnd->history_forward)),
                (GDestroyNotify) wintc_shext_path_info_free
            );

            break;
        }

        // Going back - push to forward history, pop back history
        //
        case WINTC_EXPLORER_NAV_GOING_BACK:
        {
            // Push
            //
            WinTCShextPathInfo* n_path_info = g_new0(WinTCShextPathInfo, 1);

            wintc_shext_path_info_move(
                n_path_info,
                &path_info
            );

            wnd->history_forward =
                g_list_prepend(
                    wnd->history_forward,
                    n_path_info
                );

            // Pop
            //
            GList* popped = wnd->history_backward;

            wnd->history_backward =
                g_list_remove_link(
                    wnd->history_backward,
                    popped
                );

            g_list_free_full(
                popped,
                (GDestroyNotify) wintc_shext_path_info_free
            );

            break;
        }

        // Going forward - push to back history, pop forward history
        //
        case WINTC_EXPLORER_NAV_GOING_FORWARD:
        {
            // Push
            //
            WinTCShextPathInfo* n_path_info = g_new0(WinTCShextPathInfo, 1);

            wintc_shext_path_info_move(
                n_path_info,
                &path_info
            );

            wnd->history_backward =
                g_list_prepend(
                    wnd->history_backward,
                    n_path_info
                );

            // Pop
            //
            GList* popped = wnd->history_forward;

            wnd->history_forward =
                g_list_remove_link(
                    wnd->history_forward,
                    popped
                );

            g_list_free_full(
                popped,
                (GDestroyNotify) wintc_shext_path_info_free
            );

            break;
        }
    }

    //
    // FIXME: Update actions
    //
    GAction* action_nav_back =
        g_action_map_lookup_action(
            G_ACTION_MAP(wnd),
            "nav-back"
        );
    GAction* action_nav_forward =
        g_action_map_lookup_action(
            G_ACTION_MAP(wnd),
            "nav-forward"
        );

    g_simple_action_set_enabled(
        G_SIMPLE_ACTION(action_nav_back),
        !!wnd->history_backward
    );
    g_simple_action_set_enabled(
        G_SIMPLE_ACTION(action_nav_forward),
        !!wnd->history_forward
    );

    // Finish up
    //
    wnd->nav_mode = WINTC_EXPLORER_NAV_NONE;

    wintc_shext_path_info_free_data(&path_info);
}

static gboolean wintc_explorer_window_activate_view_action(
    WinTCExplorerWindow* wnd,
    const gchar*         action_name,
    GVariant*            parameter
)
{
    if (
        !wnd->view_actions ||
        !g_action_group_get_action_enabled(wnd->view_actions, action_name)
    )
    {
        if (parameter)
        {
            g_variant_unref(g_variant_ref_sink(parameter));
        }

        return FALSE;
    }

    g_action_group_activate_action(
        wnd->view_actions,
        action_name,
        parameter
    );

    return TRUE;
}

static void wintc_explorer_window_handle_key(
    WinTCExplorerWindow* wnd,
    GdkEventKey*         event
)
{
    // Keyboard shortcuts from Windows Explorer
    //
    GActionGroup*   wnd_actions = G_ACTION_GROUP(wnd);
    const gchar*    wnd_action  = NULL;
    GdkModifierType mods        =
        event->state & gtk_accelerator_get_default_mod_mask();

    switch (gdk_keyval_to_lower(event->keyval))
    {
        case GDK_KEY_F2:
            if (!mods)
            {
                wintc_explorer_window_activate_view_action(wnd, "rename", NULL);
            }
            break;

        // NOTE: Shift+Delete is picked up by the delete action itself
        //
        case GDK_KEY_Delete:
        case GDK_KEY_KP_Delete:
            wintc_explorer_window_activate_view_action(wnd, "delete", NULL);
            break;

        case GDK_KEY_c:
            if (mods == GDK_CONTROL_MASK)
            {
                wintc_explorer_window_activate_view_action(
                    wnd,
                    "copymove",
                    g_variant_new_boolean(FALSE)
                );
            }

            break;

        case GDK_KEY_x:
            if (mods == GDK_CONTROL_MASK)
            {
                // The Recycle Bin only knows cut
                //
                if (
                    !wintc_explorer_window_activate_view_action(
                        wnd,
                        "copymove",
                        g_variant_new_boolean(TRUE)
                    )
                )
                {
                    wintc_explorer_window_activate_view_action(
                        wnd,
                        "cut",
                        NULL
                    );
                }
            }

            break;

        case GDK_KEY_v:
            if (mods == GDK_CONTROL_MASK)
            {
                wintc_explorer_window_activate_view_action(
                    wnd,
                    "paste",
                    NULL
                );
            }

            break;

        case GDK_KEY_F5:
            wnd_action = "refresh";
            break;

        case GDK_KEY_BackSpace:
            wnd_action = "nav-up";
            break;

        case GDK_KEY_Left:
            if (mods == GDK_MOD1_MASK)
            {
                wnd_action = "nav-back";
            }

            break;

        case GDK_KEY_Right:
            if (mods == GDK_MOD1_MASK)
            {
                wnd_action = "nav-forward";
            }

            break;

        default:
            break;
    }

    if (
        wnd_action &&
        g_action_group_get_action_enabled(wnd_actions, wnd_action)
    )
    {
        g_action_group_activate_action(wnd_actions, wnd_action, NULL);
    }
}

static void wintc_explorer_window_set_menu_accel(
    GtkBuilder*     builder,
    const gchar*    id,
    guint           accel_key,
    GdkModifierType accel_mods
)
{
    // Only for display, the keys themselves are handled in
    // wintc_explorer_window_handle_key() so they don't steal Ctrl+C etc. from
    // the address bar
    //
    GtkWidget* label =
        gtk_bin_get_child(GTK_BIN(gtk_builder_get_object(builder, id)));

    if (GTK_IS_ACCEL_LABEL(label))
    {
        gtk_accel_label_set_accel(
            GTK_ACCEL_LABEL(label),
            accel_key,
            accel_mods
        );
    }
}

//
// CALLBACKS
//
static void action_close(
    WINTC_UNUSED(GSimpleAction* action),
    WINTC_UNUSED(GVariant*      parameter),
    gpointer user_data
)
{
    gtk_window_close(GTK_WINDOW(user_data));
}

static void action_about(
    WINTC_UNUSED(GSimpleAction* action),
    WINTC_UNUSED(GVariant*      parameter),
    gpointer user_data
)
{
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(user_data);

    wintc_sh_about(GTK_WINDOW(wnd), "Windows", NULL, NULL);
}

static void action_nav_back(
    WINTC_UNUSED(GSimpleAction* action),
    WINTC_UNUSED(GVariant*      parameter),
    gpointer user_data
)
{
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(user_data);

    WinTCShextPathInfo path_info = { 0 };

    wintc_shext_path_info_copy(
        &path_info,
        (WinTCShextPathInfo*) wnd->history_backward->data
    );

    wnd->nav_mode        = WINTC_EXPLORER_NAV_GOING_BACK;
    wnd->nav_interactive = TRUE;

    wintc_explorer_window_do_navigation_via_path_info(
        wnd,
        &path_info
    );

    wintc_shext_path_info_free_data(&path_info);
}

static void action_nav_forward(
    WINTC_UNUSED(GSimpleAction* action),
    WINTC_UNUSED(GVariant*      parameter),
    gpointer user_data
)
{
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(user_data);

    WinTCShextPathInfo path_info = { 0 };

    wintc_shext_path_info_copy(
        &path_info,
        (WinTCShextPathInfo*) wnd->history_forward->data
    );

    wnd->nav_interactive = TRUE;
    wnd->nav_mode        = WINTC_EXPLORER_NAV_GOING_FORWARD;

    wintc_explorer_window_do_navigation_via_path_info(
        wnd,
        &path_info
    );

    wintc_shext_path_info_free_data(&path_info);
}

static void action_nav_go(
    WINTC_UNUSED(GSimpleAction* action),
    GVariant* parameter,
    gpointer  user_data
)
{
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(user_data);

    wnd->nav_interactive = TRUE;
    wnd->nav_mode        = WINTC_EXPLORER_NAV_DEFAULT;

    wintc_explorer_window_do_navigation_via_path(
        wnd,
        g_variant_get_string(parameter, NULL)
    );
}

static void action_nav_up(
    WINTC_UNUSED(GSimpleAction* action),
    WINTC_UNUSED(GVariant*      parameter),
    gpointer user_data
)
{
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(user_data);

    wintc_sh_browser_navigate_to_parent(wnd->browser);
}

static void action_refresh(
    WINTC_UNUSED(GSimpleAction* action),
    WINTC_UNUSED(GVariant*      parameter),
    gpointer user_data
)
{
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(user_data);

    wintc_sh_browser_refresh(wnd->browser);
}

static void wintc_explorer_window_update_status_bar(
    WinTCExplorerWindow* wnd
)
{
    if (!gtk_widget_get_visible(wnd->status_bar))
    {
        return;
    }

    if (wnd->mode != WINTC_EXPLORER_WINDOW_MODE_LOCAL || !wnd->listview_browser)
    {
        gtk_label_set_text(GTK_LABEL(wnd->status_count), "");
        gtk_label_set_text(GTK_LABEL(wnd->status_place), "");
        return;
    }

    GList* selected = wintc_sh_list_view_behaviour_get_selected_items(
        wnd->behaviour_icons
    );
    GtkTreeModel* model = wintc_ctl_list_view_get_model(
        WINTC_CTL_LIST_VIEW(wnd->listview_browser)
    );
    guint count = selected ? g_list_length(selected) :
        (guint) gtk_tree_model_iter_n_children(model, NULL);
    const gchar* format = selected ?
        (count == 1 ? "%u object selected" : "%u objects selected") :
        (count == 1 ? "%u object" : "%u objects"); // FIXME: Localise
    gchar* text = g_strdup_printf(format, count);

    gtk_label_set_text(GTK_LABEL(wnd->status_count), text);
    gtk_label_set_text(GTK_LABEL(wnd->status_place), "My Computer");
    g_free(text);
    g_list_free(selected);
}

static gboolean update_status_bar_idle(gpointer user_data)
{
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(user_data);

    wnd->status_update_id = 0;
    wintc_explorer_window_update_status_bar(wnd);
    return G_SOURCE_REMOVE;
}

static void on_status_row_deleted(
    WINTC_UNUSED(GtkTreeModel* model),
    WINTC_UNUSED(GtkTreePath* path),
    gpointer user_data
)
{
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(user_data);

    if (gtk_widget_get_visible(wnd->status_bar) && !wnd->status_update_id)
    {
        wnd->status_update_id = g_idle_add(update_status_bar_idle, wnd);
    }
}

static void on_status_row_inserted(
    GtkTreeModel* model,
    GtkTreePath*  path,
    WINTC_UNUSED(GtkTreeIter* iter),
    gpointer user_data
)
{
    on_status_row_deleted(model, path, user_data);
}

static void action_status_bar(
    GSimpleAction* action,
    GVariant*      value,
    gpointer       user_data
)
{
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(user_data);

    gtk_widget_set_visible(wnd->status_bar, g_variant_get_boolean(value));
    g_simple_action_set_state(action, value);
    wintc_explorer_window_update_status_bar(wnd);
}

static void action_view_mode(
    GSimpleAction* action,
    GVariant*      value,
    gpointer       user_data
)
{
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(user_data);
    const gchar* requested = g_variant_get_string(value, NULL);
    WinTCCtlListViewMode mode;

    if (!wnd->behaviour_icons || !gtk_widget_get_mapped(wnd->listview_browser))
    {
        return;
    }

    if (g_str_equal(requested, "tiles"))
    {
        mode = WINTC_CTL_LIST_VIEW_MODE_TILE;
    }
    else if (g_str_equal(requested, "icons"))
    {
        mode = WINTC_CTL_LIST_VIEW_MODE_LARGE_ICON;
    }
    else if (g_str_equal(requested, "list"))
    {
        mode = WINTC_CTL_LIST_VIEW_MODE_LIST;
    }
    else if (g_str_equal(requested, "details"))
    {
        mode = WINTC_CTL_LIST_VIEW_MODE_DETAILS;
    }
    else
    {
        return;
    }

    wintc_sh_list_view_behaviour_set_view_mode(wnd->behaviour_icons, mode);
    g_simple_action_set_state(action, value);
}

static void action_select_all(
    WINTC_UNUSED(GSimpleAction* action),
    WINTC_UNUSED(GVariant*      parameter),
    gpointer user_data
)
{
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(user_data);

    if (!wnd->listview_browser || !gtk_widget_get_mapped(wnd->listview_browser))
    {
        return;
    }

    wintc_ctl_list_view_select_all(WINTC_CTL_LIST_VIEW(wnd->listview_browser));
    wintc_explorer_window_update_file_menu(wnd);
}

static void action_select_invert(
    WINTC_UNUSED(GSimpleAction* action),
    WINTC_UNUSED(GVariant*      parameter),
    gpointer user_data
)
{
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(user_data);

    if (!wnd->listview_browser || !gtk_widget_get_mapped(wnd->listview_browser))
    {
        return;
    }

    wintc_ctl_list_view_invert_selection(
        WINTC_CTL_LIST_VIEW(wnd->listview_browser)
    );
    wintc_explorer_window_update_file_menu(wnd);
}

static void on_browser_load_changed(
    WinTCShBrowser*         self,
    WinTCShBrowserLoadEvent load_event,
    gpointer                user_data
)
{
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(user_data);

    ca_context* ctx;
    gchar*      wnd_title = NULL;

    WINTC_LOG_DEBUG("explorer: shell browser load changed to %d", load_event);

    switch (load_event)
    {
        case WINTC_SH_BROWSER_LOAD_STARTED:
            wintc_ctl_animation_play(
                WINTC_CTL_ANIMATION(wnd->throbber),
                wnd->throbber_anim_id,
                10,
                WINTC_CTL_ANIMATION_INFINITE
            );

            // Play the lovely navigation sound
            //
            ctx = ca_gtk_context_get();

            ca_context_play(
                ctx,
                0,
                CA_PROP_EVENT_ID, "browser-navigate",
                NULL
            );

            // Update history
            //
            if (wnd->nav_interactive)
            {
                wnd->nav_interactive = FALSE;
            }
            else
            {
                wnd->nav_mode = WINTC_EXPLORER_NAV_DEFAULT;
                wintc_explorer_window_update_history(wnd);
            }

            // Update our local state and emit on the window
            //
            wintc_shext_path_info_free_data(&(wnd->local_path));

            wintc_sh_browser_get_location(
                wnd->browser,
                &(wnd->local_path)
            );

            _wintc_ishext_shell_window_location_changed(
                WINTC_ISHEXT_SHELL_WINDOW(wnd)
            );

            // Update action(s)
            //
            g_simple_action_set_enabled(
                G_SIMPLE_ACTION(
                    g_action_map_lookup_action(
                        G_ACTION_MAP(wnd),
                        "nav-up"
                    )
                ),
                wintc_sh_browser_can_navigate_to_parent(self)
            );

            break;

        case WINTC_SH_BROWSER_LOAD_FINISHED:
            {
                const gchar* view_mode = "icons";

                switch (wintc_ctl_list_view_get_view_mode(
                    WINTC_CTL_LIST_VIEW(wnd->listview_browser)))
                {
                    case WINTC_CTL_LIST_VIEW_MODE_TILE:
                        view_mode = "tiles";
                        break;
                    case WINTC_CTL_LIST_VIEW_MODE_LIST:
                        view_mode = "list";
                        break;
                    case WINTC_CTL_LIST_VIEW_MODE_DETAILS:
                        view_mode = "details";
                        break;
                    default:
                        break;
                }
                g_simple_action_set_state(
                    G_SIMPLE_ACTION(g_action_map_lookup_action(
                        G_ACTION_MAP(wnd), "view-mode"
                    )),
                    g_variant_new_string(view_mode)
                );
            }

            wnd_title =
                g_strdup_printf(
                    S_TITLE_FORMAT_LOCAL,
                    wintc_sh_browser_get_view_display_name(self)
                );

            gtk_window_set_icon_name(
                GTK_WINDOW(wnd),
                wintc_ishext_view_get_icon_name(
                    wintc_sh_browser_get_current_view(self)
                )
            );

            wintc_ctl_animation_play(
                WINTC_CTL_ANIMATION(wnd->throbber),
                wnd->throbber_anim_id,
                0,
                WINTC_CTL_ANIMATION_INFINITE
            );

            // Expose the view's actions to the menu bar (File menu)
            //
            g_clear_object(&(wnd->view_actions));

            wnd->view_actions =
                wintc_ishext_view_get_actions(
                    wintc_sh_browser_get_current_view(self),
                    GTK_WINDOW(wnd)
                );

            gtk_widget_insert_action_group(
                GTK_WIDGET(wnd),
                "control",
                wnd->view_actions
            );

            wintc_explorer_window_update_file_menu(wnd);
            wintc_explorer_window_update_status_bar(wnd);

            break;
    }

    if (wnd_title)
    {
        gtk_window_set_title(
            GTK_WINDOW(wnd),
            wnd_title
        );

        g_free(wnd_title);
    }
}

static void on_webkit_browser_notify_title(
    WINTC_UNUSED(GObject*   self),
    WINTC_UNUSED(GParamSpec* pspec),
    gpointer user_data
)
{
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(user_data);

    if (wnd->mode != WINTC_EXPLORER_WINDOW_MODE_INTERNET)
    {
        return;
    }

    // Just set the new title
    //
    const gchar* title =
        webkit_web_view_get_title(
            WEBKIT_WEB_VIEW(wnd->webkit_browser)
        );

    if (!title)
    {
        return;
    }

    gchar* wnd_title =
        g_strdup_printf(
            S_TITLE_FORMAT_INTERNET,
            title
        );

    gtk_window_set_title(
        GTK_WINDOW(wnd),
        wnd_title
    );

    g_free(wnd_title);
}

static void on_webkit_browser_load_changed(
    WINTC_UNUSED(WebKitWebView* self),
    WebKitLoadEvent load_event,
    gpointer        user_data
)
{
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(user_data);

    // Throbber logic...
    //
    switch (load_event)
    {
        case WEBKIT_LOAD_STARTED:
            wintc_ctl_animation_play(
                WINTC_CTL_ANIMATION(wnd->throbber),
                wnd->throbber_anim_id,
                10,
                WINTC_CTL_ANIMATION_INFINITE
            );

            break;

        case WEBKIT_LOAD_FINISHED:
            wintc_ctl_animation_play(
                WINTC_CTL_ANIMATION(wnd->throbber),
                wnd->throbber_anim_id,
                0,
                WINTC_CTL_ANIMATION_INFINITE
            );

            break;

        default: break;
    }

    // Location logic
    //
    ca_context* ctx;

    switch (load_event)
    {
        case WEBKIT_LOAD_STARTED:
        case WEBKIT_LOAD_REDIRECTED:
            ctx = ca_gtk_context_get();

            ca_context_play(
                ctx,
                0,
                CA_PROP_EVENT_ID, "browser-navigate",
                NULL
            );

            // Fall-through...

        case WEBKIT_LOAD_COMMITTED:
            // Update history
            //
            if (wnd->nav_interactive)
            {
                wnd->nav_interactive = FALSE;
            }
            else
            {
                wnd->nav_mode = WINTC_EXPLORER_NAV_DEFAULT;
                wintc_explorer_window_update_history(wnd);
            }

            // Update our local state and emit signal
            //
            wintc_strdup_replace(
                &(wnd->internet_path),
                webkit_web_view_get_uri(
                    WEBKIT_WEB_VIEW(wnd->webkit_browser)
                )
            );

            _wintc_ishext_shell_window_location_changed(
                WINTC_ISHEXT_SHELL_WINDOW(wnd)
            );

            break;

        default: break;
    }
}

static void on_menuitem_file_select(
    WINTC_UNUSED(GtkMenuItem* self),
    gpointer user_data
)
{
    wintc_explorer_window_update_file_menu(
        WINTC_EXPLORER_WINDOW(user_data)
    );
}

static void on_listview_browser_event_after(
    WINTC_UNUSED(GtkWidget* self),
    GdkEvent* event,
    gpointer  user_data
)
{
    // The selection may have changed, so update the File menu now - it must
    // be up to date BEFORE it is popped up, otherwise GTK will not size the
    // menu correctly
    //
    // Use event-after so we see the updated selection even when the list
    // view consumes the event. A context menu can grab the button release,
    // so synchronize the selection on secondary button press as well.
    //
    WinTCExplorerWindow* wnd = WINTC_EXPLORER_WINDOW(user_data);

    switch (event->type)
    {
        case GDK_BUTTON_PRESS:
            if (((GdkEventButton*) event)->button == GDK_BUTTON_SECONDARY)
            {
                wintc_explorer_window_update_file_menu(wnd);
            }
            break;

        case GDK_BUTTON_RELEASE:
        case GDK_KEY_RELEASE:
            wintc_explorer_window_update_file_menu(wnd);
            break;

        case GDK_KEY_PRESS:
            wintc_explorer_window_handle_key(wnd, (GdkEventKey*) event);
            break;

        default:
            break;
    }
}
