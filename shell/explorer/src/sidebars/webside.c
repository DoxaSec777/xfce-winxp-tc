#include <glib.h>
#include <gtk/gtk.h>
#include <wintc/comgtk.h>
#include <wintc/exec.h>
#include <wintc/shcommon.h>
#include <wintc/shell.h>
#include <wintc/shellext.h>
#include <wintc/shlang.h>

#include "webclip.h"
#include "webside.h"

//
// PUBLIC CONSTANTS
//
const gchar* WINTC_EXPLORER_SIDEBAR_ID_WEB = "web";

//
// FORWARD DECLARATIONS
//
static void wintc_exp_web_sidebar_constructed(
    GObject* object
);
static void wintc_exp_web_sidebar_finalize(
    GObject* object
);

static void wintc_exp_web_sidebar_connect_signal(
    WinTCExpWebSidebar* sidebar_web
);
static void wintc_exp_web_sidebar_update_actions(
    WinTCExpWebSidebar* sidebar_web
);
static void wintc_exp_web_sidebar_update_details(
    WinTCExpWebSidebar* sidebar_web
);
static void wintc_exp_web_sidebar_add_detail(
    WinTCExpWebSidebar* sidebar_web,
    const gchar*        text,
    gboolean            bold,
    gboolean            spaced
);
static void wintc_exp_web_sidebar_add_detail_file(
    WinTCExpWebSidebar* sidebar_web,
    GFile*              file
);
static void wintc_exp_web_sidebar_add_detail_fs(
    WinTCExpWebSidebar* sidebar_web,
    const gchar*        uri
);
static gchar* wintc_exp_web_sidebar_format_size(
    guint64 size
);
static void wintc_exp_web_sidebar_toggle_group(
    WinTCExpWebSidebar* sidebar_web,
    GtkWidget*          event_header
);

static void on_browser_load_changed(
    WinTCShBrowser*         self,
    WinTCShBrowserLoadEvent load_event,
    gpointer                user_data
);
static void on_explorer_window_mode_changed(
    WinTCExplorerWindow* self,
    gpointer             user_data
);
static void on_explorer_window_selection_changed(
    WinTCExplorerWindow* self,
    gpointer             user_data
);
static gboolean on_link_button_activate_link(
    GtkLinkButton* self,
    gpointer       user_data
);
static gboolean on_link_button_activate_link_action(
    GtkLinkButton* self,
    gpointer       user_data
);
static gboolean on_link_button_activate_link_exec(
    GtkLinkButton* self,
    gpointer       user_data
);
static gboolean on_link_button_activate_link_place(
    GtkLinkButton* self,
    gpointer       user_data
);
static gboolean on_event_header_button_press_event(
    GtkWidget*      self,
    GdkEventButton* event,
    gpointer        user_data
);
static gboolean on_event_header_button_release_event(
    GtkWidget*      self,
    GdkEventButton* event,
    gpointer        user_data
);
static gboolean on_event_header_crossing_event(
    GtkWidget*        self,
    GdkEventCrossing* event,
    gpointer          user_data
);
static gboolean on_event_header_key_press_event(
    GtkWidget*   self,
    GdkEventKey* event,
    gpointer     user_data
);
static void on_event_header_realize(
    GtkWidget* self,
    gpointer   user_data
);

//
// STATIC DATA
//
GQuark S_QUARK_LINK_EXEC      = 0;
GQuark S_QUARK_LINK_OP_ID      = 0;
GQuark S_QUARK_LINK_PLACE_ID   = 0;
GQuark S_QUARK_GROUP_BOX       = 0;
GQuark S_QUARK_GROUP_CLIP      = 0;
GQuark S_QUARK_GROUP_HEADER    = 0;
GQuark S_QUARK_GROUP_LABEL     = 0;
GQuark S_QUARK_HEADER_PRESSED  = 0;

static const gchar* S_CLASS_COLLAPSED = "collapsed";

// Places that 'Other Places' links can point to
//
static const struct
{
    const gchar* name;
    WinTCShPlace place;
} S_LINK_PLACES[] = {
    { "controlpanel", WINTC_SH_PLACE_CONTROLPANEL },
    { "desktop",      WINTC_SH_PLACE_DESKTOP      },
    { "documents",    WINTC_SH_PLACE_DOCUMENTS    },
    { "drives",       WINTC_SH_PLACE_DRIVES       },
    { "recyclebin",   WINTC_SH_PLACE_RECYCLEBIN   }
};

//
// GTK OOP CLASS/INSTANCE DEFINITIONS
//
struct _WinTCExpWebSidebarClass
{
    WinTCExplorerSidebarClass __parent__;
};

struct _WinTCExpWebSidebar
{
    WinTCExplorerSidebar __parent__;

    GtkWidget*  box_details;
    GtkWidget*  clip_details;
    GtkWidget*  box_file_tasks;
    GtkWidget*  box_groups;
    GHashTable* map_collapsed_groups;

    gulong sigid_load_changed;
};

//
// GTK TYPE DEFINITION & CTORS
//
G_DEFINE_TYPE(
    WinTCExpWebSidebar,
    wintc_exp_web_sidebar,
    WINTC_TYPE_EXPLORER_SIDEBAR
)

static void wintc_exp_web_sidebar_class_init(
    WinTCExpWebSidebarClass* klass
)
{
    GObjectClass* object_class = G_OBJECT_CLASS(klass);

    object_class->constructed = wintc_exp_web_sidebar_constructed;
    object_class->finalize    = wintc_exp_web_sidebar_finalize;

    S_QUARK_LINK_OP_ID     = g_quark_from_static_string("link-op-id");
    S_QUARK_LINK_EXEC      = g_quark_from_static_string("link-exec");
    S_QUARK_LINK_PLACE_ID  = g_quark_from_static_string("link-place-id");
    S_QUARK_GROUP_BOX      = g_quark_from_static_string("group-box");
    S_QUARK_GROUP_CLIP     = g_quark_from_static_string("group-clip");
    S_QUARK_GROUP_HEADER   = g_quark_from_static_string("group-header");
    S_QUARK_GROUP_LABEL    = g_quark_from_static_string("group-label");
    S_QUARK_HEADER_PRESSED = g_quark_from_static_string("header-pressed");

    // The group template uses the clipper, so it must be registered before
    // the first group gets built
    //
    g_type_ensure(WINTC_TYPE_EXP_WEB_CLIP);
}

static void wintc_exp_web_sidebar_init(
    WinTCExpWebSidebar* self
)
{
    WinTCExplorerSidebar* sidebar = WINTC_EXPLORER_SIDEBAR(self);

    GtkBuilder* builder =
        gtk_builder_new_from_resource(
            "/uk/oddmatics/wintc/explorer/webside.ui"
        );

    wintc_builder_get_objects(
        builder,
        "main-scroll", &(sidebar->root_widget),
        "main-box",    &(self->box_groups),
        NULL
    );

    // Remember which groups the user collapsed, so they stay collapsed when
    // navigating, like XP does
    //
    self->map_collapsed_groups =
        g_hash_table_new_full(
            g_str_hash,
            g_str_equal,
            g_free,
            NULL
        );

    g_object_ref(sidebar->root_widget);

    g_object_unref(builder);
}

//
// CLASS VIRTUAL METHODS
//
static void wintc_exp_web_sidebar_constructed(
    GObject* object
)
{
    (G_OBJECT_CLASS(wintc_exp_web_sidebar_parent_class))
        ->constructed(object);

    WinTCExplorerSidebar* sidebar =
        WINTC_EXPLORER_SIDEBAR(object);
    WinTCExpWebSidebar* sidebar_web =
        WINTC_EXP_WEB_SIDEBAR(object);

    // May have to delay loading if Explorer has only just started and hasn't
    // got a browser yet
    //
    if (
        wintc_explorer_window_get_mode(
            WINTC_EXPLORER_WINDOW(sidebar->owner_explorer_wnd)
        ) == WINTC_EXPLORER_WINDOW_MODE_LOCAL
    )
    {
        wintc_exp_web_sidebar_connect_signal(sidebar_web);
        wintc_exp_web_sidebar_update_actions(sidebar_web);
    }
    else
    {
        g_signal_connect_object(
            sidebar->owner_explorer_wnd,
            "mode-changed",
            G_CALLBACK(on_explorer_window_mode_changed),
            object,
            G_CONNECT_DEFAULT
        );
    }
}

static void wintc_exp_web_sidebar_finalize(
    GObject* object
)
{
    WinTCExpWebSidebar* sidebar_web = WINTC_EXP_WEB_SIDEBAR(object);

    g_hash_table_destroy(sidebar_web->map_collapsed_groups);

    (G_OBJECT_CLASS(wintc_exp_web_sidebar_parent_class))
        ->finalize(object);
}

//
// PUBLIC FUNCTIONS
//
WinTCExplorerSidebar* wintc_exp_web_sidebar_new(
    WinTCExplorerWindow* wnd
)
{
    return WINTC_EXPLORER_SIDEBAR(
        g_object_new(
            WINTC_TYPE_EXP_WEB_SIDEBAR,
            "owner-explorer", wnd,
            NULL
        )
    );
}

//
// PRIVATE FUNCTIONS
//
static void wintc_exp_web_sidebar_connect_signal(
    WinTCExpWebSidebar* sidebar_web
)
{
    WinTCExplorerSidebar* sidebar =
        WINTC_EXPLORER_SIDEBAR(sidebar_web);
    
    sidebar_web->sigid_load_changed =
        g_signal_connect_object(
            wintc_explorer_window_get_browser(
                WINTC_EXPLORER_WINDOW(sidebar->owner_explorer_wnd)
            ),
            "load-changed",
            G_CALLBACK(on_browser_load_changed),
            sidebar_web,
            G_CONNECT_DEFAULT
        );

    g_signal_connect_object(
        sidebar->owner_explorer_wnd,
        "selection-changed",
        G_CALLBACK(on_explorer_window_selection_changed),
        sidebar_web,
        G_CONNECT_DEFAULT
    );
}

static void wintc_exp_web_sidebar_update_actions(
    WinTCExpWebSidebar* sidebar_web
)
{
    WinTCExplorerSidebar* sidebar = WINTC_EXPLORER_SIDEBAR(sidebar_web);

    // Retrieve the view (if we have one)
    //
    WinTCShBrowser* browser =
        wintc_explorer_window_get_browser(
            WINTC_EXPLORER_WINDOW(sidebar->owner_explorer_wnd)
        );

    WinTCIShextView* view =
        wintc_sh_browser_get_current_view(browser);

    // Retrieve the suggested actions model
    //
    GMenuModel* model =
        wintc_ishext_view_get_suggested_actions(view, 0);

    sidebar_web->box_details  = NULL; // Goes with the groups
    sidebar_web->clip_details = NULL;
    sidebar_web->box_file_tasks = NULL;

    wintc_container_clear(
        GTK_CONTAINER(sidebar_web->box_groups),
        TRUE
    );

    if (!model)
    {
        return;
    }

    // Iterate first level (groups)
    //
    gint n_groups = g_menu_model_get_n_items(model);

    for (gint i = 0; i < n_groups; i++)
    {
        // This SHOULD be a <section>, if it isn't then we have a problem
        //
        GMenuModel* section =
            g_menu_model_get_item_link(
                model,
                i,
                G_MENU_LINK_SECTION
            );

        if (!section)
        {
            g_critical("%s", "shell: web sidebar received an invalid menu");
            break;
        }

        // Construct this group
        //
        GVariant* v_label   = g_menu_model_get_item_attribute_value(
                                  model,
                                  i,
                                  "label",
                                  G_VARIANT_TYPE_STRING
                              );
        GVariant* v_icon    = g_menu_model_get_item_attribute_value(
                                  model,
                                  i,
                                  "icon",
                                  G_VARIANT_TYPE_STRING
                              );
        GVariant* v_special = g_menu_model_get_item_attribute_value(
                                  model,
                                  i,
                                  "special",
                                  G_VARIANT_TYPE_STRING
                              );

        const gchar* group_label =
            v_label ? g_variant_get_string(v_label, NULL) : "(no name)";
        const gchar* group_icon =
            v_icon  ? g_variant_get_string(v_icon,  NULL) : NULL;

        // Determine what type of group we're dealing with
        //  - Label only = normal group
        //  - Label and icon = 'hot' group
        //  - Special = file details or some other known special
        //
        GtkBuilder* builder =
            gtk_builder_new_from_resource(
                "/uk/oddmatics/wintc/explorer/websdgrp.ui"
            );

        GtkWidget* box_group     = NULL;
        GtkWidget* box_header    = NULL;
        GtkWidget* box_items     = NULL;
        GtkWidget* clip_items    = NULL;
        GtkWidget* event_header  = NULL;
        GtkWidget* img_icon      = NULL;
        GtkWidget* label_heading = NULL;

        wintc_lc_builder_preprocess_widget_text(builder);

        wintc_builder_get_objects(
            builder,
            "box-group",     &box_group,
            "box-header",    &box_header,
            "box-items",     &box_items,
            "clip-items",    &clip_items,
            "event-header",  &event_header,
            "img-icon",      &img_icon,
            "label-heading", &label_heading,
            NULL
        );

        gtk_label_set_text(
            GTK_LABEL(label_heading),
            group_label
        );
        gtk_image_set_from_icon_name(
            GTK_IMAGE(img_icon),
            group_icon,
            GTK_ICON_SIZE_MENU
        );

        gtk_box_pack_start(
            GTK_BOX(sidebar_web->box_groups),
            box_group,
            FALSE,
            FALSE,
            0
        );

        // Clicking the header collapses or expands the group
        //
        g_object_set_qdata(
            G_OBJECT(event_header),
            S_QUARK_GROUP_BOX,
            box_group
        );
        g_object_set_qdata(
            G_OBJECT(event_header),
            S_QUARK_GROUP_CLIP,
            clip_items
        );
        g_object_set_qdata(
            G_OBJECT(event_header),
            S_QUARK_GROUP_HEADER,
            box_header
        );
        g_object_set_qdata_full(
            G_OBJECT(event_header),
            S_QUARK_GROUP_LABEL,
            g_strdup(group_label),
            g_free
        );

        g_signal_connect(
            event_header,
            "button-press-event",
            G_CALLBACK(on_event_header_button_press_event),
            NULL
        );
        g_signal_connect(
            event_header,
            "button-release-event",
            G_CALLBACK(on_event_header_button_release_event),
            sidebar_web
        );
        g_signal_connect(
            event_header,
            "enter-notify-event",
            G_CALLBACK(on_event_header_crossing_event),
            NULL
        );
        g_signal_connect(
            event_header,
            "leave-notify-event",
            G_CALLBACK(on_event_header_crossing_event),
            NULL
        );
        g_signal_connect(
            event_header,
            "key-press-event",
            G_CALLBACK(on_event_header_key_press_event),
            sidebar_web
        );
        g_signal_connect(
            event_header,
            "realize",
            G_CALLBACK(on_event_header_realize),
            NULL
        );

        if (
            g_hash_table_contains(
                sidebar_web->map_collapsed_groups,
                group_label
            )
        )
        {
            wintc_exp_web_clip_set_expanded(
                WINTC_EXP_WEB_CLIP(clip_items),
                FALSE,
                FALSE
            );
            wintc_widget_add_style_class(box_group, S_CLASS_COLLAPSED);
        }

        if (
            v_special &&
            g_strcmp0(g_variant_get_string(v_special, NULL), "DETAILS") == 0
        )
        {
            sidebar_web->clip_details = clip_items;
            sidebar_web->box_details  =
                gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);

            wintc_widget_add_style_class(
                sidebar_web->box_details,
                "wintc-explorer-task-details"
            );

            gtk_box_pack_start(
                GTK_BOX(box_items),
                sidebar_web->box_details,
                FALSE,
                FALSE,
                0
            );

        }
        else if (v_special &&
                 !g_str_equal(g_variant_get_string(v_special, NULL), "FILE_TASKS"))
        {
            g_warning(
                "%s",
                "explorer: web sidebar - special item not supported!"
            );
        }
        else
        {
            if (v_special)
            {
                sidebar_web->box_file_tasks = box_items;
            }

            // Iterate second level (action items)
            //
            gint n_items = g_menu_model_get_n_items(section);

            for (gint j = 0; j < n_items; j++)
            {
                GVariant* v_item_label =
                    g_menu_model_get_item_attribute_value(
                        section,
                        j,
                        "label",
                        G_VARIANT_TYPE_STRING
                    );
                GVariant* v_item_icon =
                    g_menu_model_get_item_attribute_value(
                        section,
                        j,
                        "icon",
                        G_VARIANT_TYPE_STRING
                    );
                GVariant* v_item_op =
                    g_menu_model_get_item_attribute_value(
                        section,
                        j,
                        "operation",
                        G_VARIANT_TYPE_INT32
                    );
                GVariant* v_item_place =
                    g_menu_model_get_item_attribute_value(
                        section,
                        j,
                        "place",
                        G_VARIANT_TYPE_STRING
                    );
                GVariant* v_item_exec  =
                    g_menu_model_get_item_attribute_value(
                        section,
                        j,
                        "exec",
                        G_VARIANT_TYPE_STRING
                    );

                gchar* task_action = NULL;
                gchar* selection   = NULL;

                g_menu_model_get_item_attribute(section, j, "task-action", "s", &task_action);
                g_menu_model_get_item_attribute(section, j, "selection", "s", &selection);

                const gchar* item_label =
                    g_variant_get_string(v_item_label, NULL);
                const gchar* item_icon =
                    g_variant_get_string(v_item_icon, NULL);
                gint         item_op   = 0;

                if (v_item_op)
                {
                    item_op = g_variant_get_int32(v_item_op);
                }

                GtkBuilder* builder_button =
                    gtk_builder_new_from_resource(
                        "/uk/oddmatics/wintc/explorer/websditm.ui"
                    );

                GtkWidget* button_item      = NULL;
                GtkWidget* box_inner        = NULL;
                GtkWidget* img_item_icon    = NULL;
                GtkWidget* label_item_label = NULL;

                wintc_builder_get_objects(
                    builder_button,
                    "button-item",      &button_item,
                    "box-inner",        &box_inner,
                    "img-item-icon",    &img_item_icon,
                    "label-item-label", &label_item_label,
                    NULL
                );

                gtk_label_set_text(
                    GTK_LABEL(label_item_label),
                    item_label
                );
                gtk_image_set_from_icon_name(
                    GTK_IMAGE(img_item_icon),
                    item_icon,
                    GTK_ICON_SIZE_MENU
                );

                gtk_box_pack_start(
                    GTK_BOX(box_items),
                    button_item,
                    FALSE,
                    FALSE,
                    0
                );

                if (selection)
                {
                    g_object_set_data_full(
                        G_OBJECT(button_item), "task-selection", selection, g_free
                    );
                    gtk_widget_set_no_show_all(button_item, TRUE);
                    gtk_widget_show_all(box_inner);
                    gtk_widget_hide(button_item);
                }

                gint item_place = -1;

                if (v_item_place)
                {
                    const gchar* place_name =
                        g_variant_get_string(v_item_place, NULL);

                    for (guint k = 0; k < G_N_ELEMENTS(S_LINK_PLACES); k++)
                    {
                        if (g_strcmp0(S_LINK_PLACES[k].name, place_name) == 0)
                        {
                            item_place = (gint) S_LINK_PLACES[k].place;
                            break;
                        }
                    }
                }

                if (item_place >= 0)
                {
                    g_object_set_qdata(
                        G_OBJECT(button_item),
                        S_QUARK_LINK_PLACE_ID,
                        GINT_TO_POINTER(item_place)
                    );

                    g_signal_connect(
                        button_item,
                        "activate-link",
                        G_CALLBACK(on_link_button_activate_link_place),
                        sidebar_web
                    );
                }
                else if (v_item_exec)
                {
                    g_object_set_qdata_full(
                        G_OBJECT(button_item),
                        S_QUARK_LINK_EXEC,
                        g_variant_dup_string(v_item_exec, NULL),
                        (GDestroyNotify) g_free
                    );

                    g_signal_connect(
                        button_item,
                        "activate-link",
                        G_CALLBACK(on_link_button_activate_link_exec),
                        sidebar_web
                    );
                }
                else if (task_action)
                {
                    g_object_set_data_full(
                        G_OBJECT(button_item), "task-action", task_action, g_free
                    );
                    task_action = NULL;
                    g_signal_connect(
                        button_item,
                        "activate-link",
                        G_CALLBACK(on_link_button_activate_link_action),
                        sidebar_web
                    );
                }
                else if (item_op)
                {
                    g_object_set_qdata(
                        G_OBJECT(button_item),
                        S_QUARK_LINK_OP_ID,
                        GINT_TO_POINTER(item_op)
                    );

                    g_signal_connect(
                        button_item,
                        "activate-link",
                        G_CALLBACK(on_link_button_activate_link),
                        sidebar_web
                    );
                }
                else
                {
                    gtk_widget_set_sensitive(
                        button_item,
                        FALSE
                    );
                }

                g_free(task_action);
                g_object_unref(builder_button);

                wintc_clear_variant(&v_item_label);
                wintc_clear_variant(&v_item_icon);
                wintc_clear_variant(&v_item_op);
                wintc_clear_variant(&v_item_place);
                wintc_clear_variant(&v_item_exec);
            }
        }

        gtk_widget_show_all(box_group);

        g_object_unref(builder);

        wintc_clear_variant(&v_label);
        wintc_clear_variant(&v_icon);
        wintc_clear_variant(&v_special);

        g_object_unref(section);
    }

    g_object_unref(model);
    wintc_exp_web_sidebar_update_details(sidebar_web);
}

static void wintc_exp_web_sidebar_toggle_group(
    WinTCExpWebSidebar* sidebar_web,
    GtkWidget*          event_header
)
{
    GtkWidget*   box_group =
        g_object_get_qdata(G_OBJECT(event_header), S_QUARK_GROUP_BOX);
    GtkWidget*   clip      =
        g_object_get_qdata(G_OBJECT(event_header), S_QUARK_GROUP_CLIP);
    const gchar* label     =
        g_object_get_qdata(G_OBJECT(event_header), S_QUARK_GROUP_LABEL);

    gboolean expanded =
        !wintc_exp_web_clip_get_expanded(WINTC_EXP_WEB_CLIP(clip));

    wintc_exp_web_clip_set_expanded(
        WINTC_EXP_WEB_CLIP(clip),
        expanded,
        TRUE
    );

    if (expanded)
    {
        wintc_widget_remove_style_class(box_group, S_CLASS_COLLAPSED);

        g_hash_table_remove(
            sidebar_web->map_collapsed_groups,
            label
        );
    }
    else
    {
        wintc_widget_add_style_class(box_group, S_CLASS_COLLAPSED);

        g_hash_table_add(
            sidebar_web->map_collapsed_groups,
            g_strdup(label)
        );
    }
}

static void wintc_exp_web_sidebar_add_detail(
    WinTCExpWebSidebar* sidebar_web,
    const gchar*        text,
    gboolean            bold,
    gboolean            spaced
)
{
    GtkWidget* label = gtk_label_new(text);

    // Wrap within the pane rather than widening it (see the task labels)
    //
    gtk_label_set_line_wrap(GTK_LABEL(label), TRUE);
    gtk_label_set_line_wrap_mode(GTK_LABEL(label), PANGO_WRAP_WORD_CHAR);
    gtk_label_set_max_width_chars(GTK_LABEL(label), 1);
    gtk_label_set_xalign(GTK_LABEL(label), 0.0f);

    if (bold)
    {
        PangoAttrList* attrs = pango_attr_list_new();

        pango_attr_list_insert(attrs, pango_attr_weight_new(PANGO_WEIGHT_BOLD));
        gtk_label_set_attributes(GTK_LABEL(label), attrs);

        pango_attr_list_unref(attrs);
    }

    // XP puts the properties a bit apart, but the name and type together
    //
    if (spaced)
    {
        wintc_widget_add_style_class(label, "spaced");
    }

    gtk_box_pack_start(
        GTK_BOX(sidebar_web->box_details),
        label,
        FALSE,
        FALSE,
        0
    );
}

static void wintc_exp_web_sidebar_add_detail_file(
    WinTCExpWebSidebar* sidebar_web,
    GFile*              file
)
{
    GFileInfo* file_info =
        g_file_query_info(
            file,
            G_FILE_ATTRIBUTE_STANDARD_CONTENT_TYPE ","
            G_FILE_ATTRIBUTE_STANDARD_SIZE ","
            G_FILE_ATTRIBUTE_STANDARD_TYPE ","
            G_FILE_ATTRIBUTE_TIME_MODIFIED,
            G_FILE_QUERY_INFO_NONE,
            NULL,
            NULL
        );

    if (!file_info)
    {
        return;
    }

    gboolean is_dir =
        g_file_info_get_file_type(file_info) == G_FILE_TYPE_DIRECTORY;

    // Type
    //
    if (is_dir)
    {
        wintc_exp_web_sidebar_add_detail(
            sidebar_web,
            "File Folder", // FIXME: Localise
            FALSE,
            FALSE
        );
    }
    else
    {
        const gchar* content_type = g_file_info_get_content_type(file_info);
        gchar*       description  =
            content_type ? g_content_type_get_description(content_type) :
                           g_strdup("File"); // FIXME: Localise

        wintc_exp_web_sidebar_add_detail(
            sidebar_web,
            description,
            FALSE,
            FALSE
        );

        g_free(description);
    }

    // Date Modified - XP uses the long date and short time
    //
    GDateTime* dt_modified =
        g_file_info_get_modification_date_time(file_info);

    if (dt_modified)
    {
        GDateTime* dt_local  = g_date_time_to_local(dt_modified);
        gchar*     str_date  =
            g_date_time_format(dt_local, "%A, %B %-d, %Y, %-I:%M %p");
        gchar*     str_label =
            g_strdup_printf(
                "Date Modified: %s", // FIXME: Localise
                str_date
            );

        wintc_exp_web_sidebar_add_detail(
            sidebar_web,
            str_label,
            FALSE,
            TRUE
        );

        g_free(str_label);
        g_free(str_date);
        g_date_time_unref(dt_local);
        g_date_time_unref(dt_modified);
    }

    // Size, for files only
    //
    if (!is_dir)
    {
        gchar* str_size  =
            wintc_exp_web_sidebar_format_size(
                (guint64) g_file_info_get_size(file_info)
            );
        gchar* str_label =
            g_strdup_printf(
                "Size: %s", // FIXME: Localise
                str_size
            );

        wintc_exp_web_sidebar_add_detail(
            sidebar_web,
            str_label,
            FALSE,
            TRUE
        );

        g_free(str_label);
        g_free(str_size);
    }

    g_object_unref(file_info);
}

static void wintc_exp_web_sidebar_add_detail_fs(
    WinTCExpWebSidebar* sidebar_web,
    const gchar*        uri
)
{
    GFile*     root    = g_file_new_for_uri(uri);
    GFileInfo* fs_info =
        g_file_query_filesystem_info(
            root,
            G_FILE_ATTRIBUTE_FILESYSTEM_FREE ","
            G_FILE_ATTRIBUTE_FILESYSTEM_SIZE ","
            G_FILE_ATTRIBUTE_FILESYSTEM_TYPE,
            NULL,
            NULL
        );

    g_object_unref(root);

    if (!fs_info)
    {
        return;
    }

    static const struct
    {
        const gchar* attribute;
        const gchar* format;
    } s_fs_details[] = {
        { G_FILE_ATTRIBUTE_FILESYSTEM_TYPE, "File System: %s" },
        { G_FILE_ATTRIBUTE_FILESYSTEM_FREE, "Free Space: %s"  },
        { G_FILE_ATTRIBUTE_FILESYSTEM_SIZE, "Total Size: %s"  }
    }; // FIXME: Localise

    for (guint i = 0; i < G_N_ELEMENTS(s_fs_details); i++)
    {
        if (!g_file_info_has_attribute(fs_info, s_fs_details[i].attribute))
        {
            continue;
        }

        gchar* str_value = NULL;

        // Prefer the mount table's name for the file system, GIO can only
        // guess from statfs() (eg. 'ext3/ext4')
        //
        if (i == 0)
        {
            str_value = wintc_sh_drive_monitor_get_fs_name(uri);
        }

        if (!str_value)
        {
            str_value =
                i == 0 ?
                    g_strdup(
                        g_file_info_get_attribute_string(
                            fs_info,
                            s_fs_details[i].attribute
                        )
                    ) :
                    wintc_exp_web_sidebar_format_size(
                        g_file_info_get_attribute_uint64(
                            fs_info,
                            s_fs_details[i].attribute
                        )
                    );
        }

        gchar* str_label =
            g_strdup_printf(s_fs_details[i].format, str_value);

        wintc_exp_web_sidebar_add_detail(
            sidebar_web,
            str_label,
            FALSE,
            TRUE
        );

        g_free(str_label);
        g_free(str_value);
    }

    g_object_unref(fs_info);
}

static gchar* wintc_exp_web_sidebar_format_size(
    guint64 size
)
{
    // Same as XP's StrFormatByteSize - 1024 based, three significant digits,
    // truncated rather than rounded
    //
    static const gchar* s_units[] = { "KB", "MB", "GB", "TB", "PB" };

    if (size < 1024)
    {
        return g_strdup_printf(
            "%" G_GUINT64_FORMAT " bytes", // FIXME: Localise
            size
        );
    }

    gdouble value = (gdouble) size;
    guint   unit  = 0;

    value /= 1024.0f;

    while (value >= 1000.0f && unit < G_N_ELEMENTS(s_units) - 1)
    {
        value /= 1024.0f;
        unit++;
    }

    if (value < 10.0f)
    {
        return g_strdup_printf(
            "%.2f %s",
            (gdouble) ((guint64) (value * 100.0f)) / 100.0f,
            s_units[unit]
        );
    }

    if (value < 100.0f)
    {
        return g_strdup_printf(
            "%.1f %s",
            (gdouble) ((guint64) (value * 10.0f)) / 10.0f,
            s_units[unit]
        );
    }

    return g_strdup_printf(
        "%" G_GUINT64_FORMAT " %s",
        (guint64) value,
        s_units[unit]
    );
}

static gboolean wintc_exp_web_sidebar_add_detail_drive(
    WinTCExpWebSidebar* sidebar_web,
    WinTCShDriveMonitor* monitor,
    guint                item_hash
)
{
    gchar*       uri  = NULL;
    const gchar* type = NULL;

    if (!wintc_sh_drive_monitor_get_item_details(
            monitor, item_hash, &uri, &type
        ))
    {
        return FALSE;
    }

    if (type)
    {
        wintc_exp_web_sidebar_add_detail(sidebar_web, type, FALSE, FALSE);
    }
    if (uri)
    {
        wintc_exp_web_sidebar_add_detail_fs(sidebar_web, uri);
        g_free(uri);
    }
    return TRUE;
}

static void wintc_exp_web_sidebar_update_details(
    WinTCExpWebSidebar* sidebar_web
)
{
    WinTCExplorerSidebar* sidebar = WINTC_EXPLORER_SIDEBAR(sidebar_web);

    if (!(sidebar_web->box_details))
    {
        return;
    }

    gint previous_height =
        gtk_widget_get_allocated_height(sidebar_web->clip_details);

    wintc_container_clear(GTK_CONTAINER(sidebar_web->box_details), TRUE);

    WinTCExplorerWindow* wnd     =
        WINTC_EXPLORER_WINDOW(sidebar->owner_explorer_wnd);
    WinTCShBrowser*      browser =
        wintc_explorer_window_get_browser(wnd);
    WinTCIShextView*     view    =
        browser ? wintc_sh_browser_get_current_view(browser) : NULL;

    if (!view)
    {
        return;
    }

    GList*             selected   =
        wintc_explorer_window_get_selected_items(wnd);
    guint              n_selected = g_list_length(selected);
    WinTCShextPathInfo path_info  = { 0 };

    wintc_ishext_view_get_path(view, &path_info);

    gboolean is_fs =
        path_info.base_path &&
        !(path_info.extended_path) &&
        g_str_has_prefix(path_info.base_path, "file://");

    WinTCShDriveMonitor* monitor = wintc_sh_drive_monitor_get(
        wintc_sh_browser_get_shext_host(browser)
    );
    const gchar* selection = n_selected > 1 ? "multiple" : "none";

    if (n_selected > 1)
    {
        // XP only gives the count for multiple items
        //
        gchar* str_label =
            g_strdup_printf(
                "%u items selected.", // FIXME: Localise
                n_selected
            );

        wintc_exp_web_sidebar_add_detail(
            sidebar_web,
            str_label,
            FALSE,
            FALSE
        );

        g_free(str_label);
    }
    else if (n_selected == 1)
    {
        guint               item_hash = GPOINTER_TO_UINT(selected->data);
        WinTCShextViewItem* item      = NULL;
        GList*              items     = wintc_ishext_view_get_items(view);

        for (GList* iter = items; iter; iter = iter->next)
        {
            if (((WinTCShextViewItem*) iter->data)->hash == item_hash)
            {
                item = (WinTCShextViewItem*) iter->data;
                break;
            }
        }

        if (item)
        {
            selection = item->is_leaf ? "file" : "folder";

            wintc_exp_web_sidebar_add_detail(
                sidebar_web,
                item->display_name,
                TRUE,
                FALSE
            );

            gboolean is_drive = !is_fs &&
                wintc_exp_web_sidebar_add_detail_drive(
                    sidebar_web, monitor, item_hash
                );

            if (is_fs)
            {
                GFile* dir  = g_file_new_for_uri(path_info.base_path);
                GFile* file = g_file_get_child(dir, item->display_name);

                wintc_exp_web_sidebar_add_detail_file(sidebar_web, file);

                g_object_unref(file);
                g_object_unref(dir);
            }
            else if (!is_drive && !item->is_leaf)
            {
                wintc_exp_web_sidebar_add_detail(
                    sidebar_web,
                    "File Folder", // FIXME: Localise
                    FALSE,
                    FALSE
                );
            }
        }

        g_list_free(items);
    }
    else
    {
        // Nothing selected, describe the folder itself
        //
        wintc_exp_web_sidebar_add_detail(
            sidebar_web,
            wintc_ishext_view_get_display_name(view),
            TRUE,
            FALSE
        );

        if (is_fs)
        {
            GFile*       dir  = g_file_new_for_uri(path_info.base_path);
            const gchar* path = g_file_peek_path(dir);

            // A mount root describes the drive, not its directory entry.
            //
            gboolean is_drive = path &&
                wintc_sh_drive_monitor_get_path_mount_info(
                    monitor, path, NULL, NULL
                ) &&
                wintc_exp_web_sidebar_add_detail_drive(
                    sidebar_web, monitor, g_str_hash(path)
                );

            if (!is_drive)
            {
                wintc_exp_web_sidebar_add_detail_file(sidebar_web, dir);
            }

            g_object_unref(dir);
        }
        else
        {
            wintc_exp_web_sidebar_add_detail(
                sidebar_web,
                "System Folder", // FIXME: Localise
                FALSE,
                FALSE
            );
        }
    }

    if (sidebar_web->box_file_tasks)
    {
        GList* buttons = gtk_container_get_children(
                             GTK_CONTAINER(sidebar_web->box_file_tasks)
                         );

        for (GList* iter = buttons; iter; iter = iter->next)
        {
            const gchar* scope = g_object_get_data(iter->data, "task-selection");

            if (scope)
            {
                gtk_widget_set_visible(
                    GTK_WIDGET(iter->data),
                    g_str_equal(scope, selection) ||
                    (g_str_equal(scope, "none-folder") &&
                     (n_selected == 0 || g_str_equal(selection, "folder")))
                );
            }
        }

        g_list_free(buttons);
    }

    gtk_widget_show_all(sidebar_web->box_details);
    wintc_exp_web_clip_animate_height(
        WINTC_EXP_WEB_CLIP(sidebar_web->clip_details), previous_height
    );

    wintc_shext_path_info_free_data(&path_info);
    g_list_free(selected);
}

//
// CALLBACKS
//
static void on_browser_load_changed(
    WINTC_UNUSED(WinTCShBrowser* self),
    WinTCShBrowserLoadEvent load_event,
    gpointer                user_data
)
{
    WinTCExpWebSidebar* sidebar_web =
        WINTC_EXP_WEB_SIDEBAR(user_data);

    if (load_event != WINTC_SH_BROWSER_LOAD_FINISHED)
    {
        return;
    }

    wintc_exp_web_sidebar_update_actions(sidebar_web);
}

static void on_explorer_window_selection_changed(
    WINTC_UNUSED(WinTCExplorerWindow* self),
    gpointer user_data
)
{
    wintc_exp_web_sidebar_update_details(WINTC_EXP_WEB_SIDEBAR(user_data));
}

static void on_explorer_window_mode_changed(
    WinTCExplorerWindow* self,
    gpointer             user_data
)
{
    WinTCExpWebSidebar* sidebar_web =
        WINTC_EXP_WEB_SIDEBAR(user_data);

    if (
        sidebar_web->sigid_load_changed ||
        wintc_explorer_window_get_mode(self) !=
            WINTC_EXPLORER_WINDOW_MODE_LOCAL
    )
    {
        return;
    }

    wintc_exp_web_sidebar_connect_signal(sidebar_web);
}

static gboolean on_link_button_activate_link(
    GtkLinkButton* self,
    gpointer       user_data
)
{
    WinTCExplorerSidebar* sidebar = WINTC_EXPLORER_SIDEBAR(user_data);

    // Ask explorer for whatever happens to be selected right now
    //
    GList* item_hashes =
        wintc_explorer_window_get_selected_items(
            WINTC_EXPLORER_WINDOW(sidebar->owner_explorer_wnd)
        );

    // Ask the view to spawn the operation
    //
    WinTCShBrowser*      browser;
    GError*              error = NULL;
    WinTCShextOperation* operation;
    gint                 operation_id;
    WinTCIShextView*     view;
    GtkWindow*           wnd = GTK_WINDOW(sidebar->owner_explorer_wnd);

    browser =
        wintc_explorer_window_get_browser(
            WINTC_EXPLORER_WINDOW(sidebar->owner_explorer_wnd)
        );

    view =
        wintc_sh_browser_get_current_view(browser);

    operation_id =
        GPOINTER_TO_INT(
            g_object_get_qdata(G_OBJECT(self), S_QUARK_LINK_OP_ID)
        );

    operation =
        wintc_ishext_view_spawn_operation(
            view,
            operation_id,
            item_hashes,
            &error
        );

    if (!operation)
    {
        wintc_display_error_and_clear(&error, wnd);
        return TRUE;
    }

    if (!(operation->func) (operation->view, operation, wnd, &error))
    {
        wintc_display_error_and_clear(&error, wnd);
    }

    g_free(operation);

    return TRUE;
}

static gboolean on_link_button_activate_link_action(
    GtkLinkButton* self,
    gpointer       user_data
)
{
    WinTCExplorerSidebar* sidebar = WINTC_EXPLORER_SIDEBAR(user_data);
    GtkWidget* wnd = GTK_WIDGET(sidebar->owner_explorer_wnd);
    const gchar* detailed = g_object_get_data(G_OBJECT(self), "task-action");
    gchar* action = NULL;
    GVariant* target = NULL;

    if (g_action_parse_detailed_name(detailed, &action, &target, NULL))
    {
        if (g_str_has_prefix(action, "win."))
        {
            g_action_group_activate_action(G_ACTION_GROUP(wnd), action + 4, target);
        }
        else if (g_str_has_prefix(action, "control."))
        {
            GActionGroup* group = gtk_widget_get_action_group(wnd, "control");

            if (group)
            {
                g_action_group_activate_action(group, action + 8, target);
            }
        }
    }

    g_free(action);
    wintc_clear_variant(&target);

    return TRUE;
}

static gboolean on_link_button_activate_link_exec(
    GtkLinkButton* self,
    gpointer       user_data
)
{
    WinTCExplorerSidebar* sidebar = WINTC_EXPLORER_SIDEBAR(user_data);

    GError* error = NULL;

    if (
        !wintc_launch_command(
            g_object_get_qdata(G_OBJECT(self), S_QUARK_LINK_EXEC),
            &error
        )
    )
    {
        wintc_display_error_and_clear(
            &error,
            GTK_WINDOW(sidebar->owner_explorer_wnd)
        );
    }

    return TRUE;
}

static gboolean on_link_button_activate_link_place(
    GtkLinkButton* self,
    gpointer       user_data
)
{
    WinTCExplorerSidebar* sidebar = WINTC_EXPLORER_SIDEBAR(user_data);

    WinTCShBrowser*    browser;
    GError*            error     = NULL;
    WinTCShextPathInfo path_info = { 0 };
    WinTCShPlace       place;
    GtkWindow*         wnd = GTK_WINDOW(sidebar->owner_explorer_wnd);

    browser =
        wintc_explorer_window_get_browser(
            WINTC_EXPLORER_WINDOW(sidebar->owner_explorer_wnd)
        );

    place =
        (WinTCShPlace) GPOINTER_TO_INT(
            g_object_get_qdata(G_OBJECT(self), S_QUARK_LINK_PLACE_ID)
        );

    path_info.base_path = (gchar*) wintc_sh_get_place_path(place);

    if (!wintc_sh_browser_set_location(browser, &path_info, &error))
    {
        wintc_display_error_and_clear(&error, wnd);
    }

    return TRUE;
}

static gboolean on_event_header_button_press_event(
    GtkWidget*      self,
    GdkEventButton* event,
    WINTC_UNUSED(gpointer user_data)
)
{
    if (event->button != GDK_BUTTON_PRIMARY || event->type != GDK_BUTTON_PRESS)
    {
        return FALSE;
    }

    g_object_set_qdata(
        G_OBJECT(self),
        S_QUARK_HEADER_PRESSED,
        GINT_TO_POINTER(TRUE)
    );

    return TRUE;
}

static gboolean on_event_header_button_release_event(
    GtkWidget*      self,
    GdkEventButton* event,
    gpointer        user_data
)
{
    if (event->button != GDK_BUTTON_PRIMARY)
    {
        return FALSE;
    }

    gboolean pressed =
        GPOINTER_TO_INT(
            g_object_get_qdata(G_OBJECT(self), S_QUARK_HEADER_PRESSED)
        );

    g_object_set_qdata(
        G_OBJECT(self),
        S_QUARK_HEADER_PRESSED,
        GINT_TO_POINTER(FALSE)
    );

    // Like a button, only toggle if the mouse is still on the header
    //
    if (
        pressed                                            &&
        event->x >= 0                                      &&
        event->y >= 0                                      &&
        event->x < gtk_widget_get_allocated_width(self)    &&
        event->y < gtk_widget_get_allocated_height(self)
    )
    {
        wintc_exp_web_sidebar_toggle_group(
            WINTC_EXP_WEB_SIDEBAR(user_data),
            self
        );
    }

    return TRUE;
}

static gboolean on_event_header_crossing_event(
    GtkWidget*        self,
    GdkEventCrossing* event,
    WINTC_UNUSED(gpointer user_data)
)
{
    GtkWidget* box_header =
        g_object_get_qdata(G_OBJECT(self), S_QUARK_GROUP_HEADER);

    if (event->detail == GDK_NOTIFY_INFERIOR)
    {
        return FALSE;
    }

    // The whole header lights up while the mouse is over it, not just the
    // part under the pointer
    //
    if (event->type == GDK_ENTER_NOTIFY)
    {
        gtk_widget_set_state_flags(
            box_header,
            GTK_STATE_FLAG_PRELIGHT,
            FALSE
        );
    }
    else
    {
        gtk_widget_unset_state_flags(
            box_header,
            GTK_STATE_FLAG_PRELIGHT
        );
    }

    return FALSE;
}

static gboolean on_event_header_key_press_event(
    GtkWidget*   self,
    GdkEventKey* event,
    gpointer     user_data
)
{
    switch (event->keyval)
    {
        case GDK_KEY_Return:
        case GDK_KEY_KP_Enter:
        case GDK_KEY_space:
        case GDK_KEY_KP_Space:
            wintc_exp_web_sidebar_toggle_group(
                WINTC_EXP_WEB_SIDEBAR(user_data),
                self
            );
            return TRUE;

        default:
            return FALSE;
    }
}

static void on_event_header_realize(
    GtkWidget* self,
    WINTC_UNUSED(gpointer user_data)
)
{
    GdkCursor* cursor =
        gdk_cursor_new_from_name(
            gtk_widget_get_display(self),
            "pointer"
        );

    gdk_window_set_cursor(gtk_widget_get_window(self), cursor);

    g_clear_object(&cursor);
}
