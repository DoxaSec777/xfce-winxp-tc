#include <gio/gio.h>
#include <glib.h>
#include <string.h>
#include <wintc/comgtk.h>
#include <wintc/exec.h>
#include <wintc/shcommon.h>
#include <wintc/shellext.h>
#include <wintc/shlang.h>

#include "../public/actions.h"
#include "../public/dlgopenw.h"
#include "../public/drvmon.h"
#include "../public/fldropts.h"
#include "../public/fsclipbd.h"
#include "../public/fsop.h"
#include "../public/newmenu.h"
#include "../public/vwfs.h"

//
// PRIVATE ENUMS
//
enum
{
    PROP_SHEXT_HOST = 1,
    PROP_PATH_INFO,
    PROP_ICON_NAME
};

//
// FORWARD DECLARATIONS
//
static void wintc_sh_view_fs_ishext_view_interface_init(
    WinTCIShextViewInterface* iface
);

static void wintc_sh_view_fs_constructed(
    GObject* object
);
static void wintc_sh_view_fs_dispose(
    GObject* object
);
static void wintc_sh_view_fs_finalize(
    GObject* object
);
static void wintc_sh_view_fs_get_property(
    GObject*    object,
    guint       prop_id,
    GValue*     value,
    GParamSpec* pspec
);
static void wintc_sh_view_fs_set_property(
    GObject*      object,
    guint         prop_id,
    const GValue* value,
    GParamSpec*   pspec
);

static void wintc_sh_view_fs_activate_item(
    WinTCIShextView*      view,
    guint                 item_hash,
    WinTCShextActCallback callback,
    gpointer              user_data
);
static gint wintc_sh_view_fs_compare_items(
    WinTCIShextView* view,
    guint            item_hash1,
    guint            item_hash2
);
static GList* wintc_sh_view_fs_drag_execute(
    WinTCIShextView*    view,
    GList*              item_hashes,
    WinTCShextDndTarget target
);
static gboolean wintc_sh_view_fs_drag_test(
    WinTCIShextView*    view,
    GList*              item_hashes,
    WinTCShextDndTarget target
);
static gboolean wintc_sh_view_fs_drop_execute(
    WinTCIShextView*    view,
    GtkWindow*          wnd,
    guint               item_hash,
    const gchar* const* uris,
    gboolean            hint_copy,
    GError**            error
    );
static gboolean wintc_sh_view_fs_drop_test(
    WinTCIShextView*    view,
    guint               item_hash,
    const gchar* const* uris
);
static GActionGroup* wintc_sh_view_fs_get_actions(
    WinTCIShextView* view,
    GtkWindow*       wnd
);
static const gchar* wintc_sh_view_fs_get_display_name(
    WinTCIShextView* view
);
static const gchar* wintc_sh_view_fs_get_icon_name(
    WinTCIShextView* view
);
static GList* wintc_sh_view_fs_get_items(
    WinTCIShextView* view
);
static GMenuModel* wintc_sh_view_fs_get_operations_for_item(
    WinTCIShextView* view,
    guint            item_hash
);
static GMenuModel* wintc_sh_view_fs_get_operations_for_view(
    WinTCIShextView* view
);
static void wintc_sh_view_fs_get_parent_path(
    WinTCIShextView*    view,
    WinTCShextPathInfo* path_info
);
static void wintc_sh_view_fs_get_path(
    WinTCIShextView*    view,
    WinTCShextPathInfo* path_info
);
static GMenuModel* wintc_sh_view_fs_get_suggested_actions(
    WinTCIShextView* view,
    guint            item_hash
);
static guint wintc_sh_view_fs_get_unique_hash(
    WinTCIShextView* view
);
static gboolean wintc_sh_view_fs_has_parent(
    WinTCIShextView* view
);
static void wintc_sh_view_fs_refresh_items(
    WinTCIShextView* view
);
static WinTCShextOperation* wintc_sh_view_fs_spawn_operation(
    WinTCIShextView* view,
    gint             operation_id,
    GList*           targets,
    GError**         error
);
static void wintc_sh_view_fs_update_actions(
    WinTCIShextView* view,
    GActionGroup*    actions,
    GList*           items
);

static void clear_view_item(
    WinTCShextViewItem* item
);

static gchar* get_file_mime_icon(
    GFile* file
);
static void real_activate_item(
    WinTCShViewFS*        view_fs,
    WinTCShextViewItem*   item,
    WinTCShextActCallback callback,
    gpointer              user_data
);

static gchar* wintc_sh_view_fs_build_path_for_view_item(
    WinTCShViewFS*      view_fs,
    WinTCShextViewItem* item,
    gboolean            uri
);
static GList* wintc_sh_view_fs_convert_list_hashes(
    WinTCShViewFS* view_fs,
    GList*         list_items
);
static guint wintc_sh_view_fs_get_contextual_hash(
    WinTCShViewFS* view_fs,
    const gchar*   path
);
static gboolean wintc_sh_view_fs_is_hidden(
    WinTCShViewFS* view_fs,
    const gchar*   name
);
static void wintc_sh_view_fs_load_hidden(
    WinTCShViewFS* view_fs
);
static WinTCShextViewItem* wintc_sh_view_fs_get_view_item(
    WinTCShViewFS* view_fs,
    guint          item_hash
);

static void action_copymove(
    GSimpleAction* action,
    GVariant*      parameter,
    gpointer       user_data
);
static void action_delete(
    GSimpleAction* action,
    GVariant*      parameter,
    gpointer       user_data
);
static void action_new(
    GSimpleAction* action,
    GVariant*      parameter,
    gpointer       user_data
);
static void action_open(
    GSimpleAction* action,
    GVariant*      parameter,
    gpointer       user_data
);
static void action_open_with(
    GSimpleAction* action,
    GVariant*      parameter,
    gpointer       user_data
);
static void action_paste(
    GSimpleAction* action,
    GVariant*      parameter,
    gpointer       user_data
);

static void action_rename(
    GSimpleAction* action,
    GVariant*      parameter,
    gpointer       user_data
);
static void action_transfer(
    GSimpleAction* action,
    GVariant*      parameter,
    gpointer       user_data
);
static void action_create_shortcut(
    GSimpleAction* action,
    GVariant*      parameter,
    gpointer       user_data
);

static void on_file_monitor_changed(
    GFileMonitor*     self,
    GFile*            file,
    GFile*            other_file,
    GFileMonitorEvent event_type,
    gpointer          user_data
);
static void on_fs_operation_done(
    WinTCShFSOperation* self,
    WINTC_UNUSED(gpointer user_data)
);

static void cb_open_in_shell_window(
    WinTCShextActResult* result,
    gpointer             user_data
);

//
// STATIC DATA
//
static GActionEntry S_FS_ACTIONS[] = {
    {
        .name           = "copymove",
        .activate       = action_copymove,
        .parameter_type = "b",
        .state          = NULL,
        .change_state   = NULL
    },
    {
        .name           = "delete",
        .activate       = action_delete,
        .parameter_type = NULL,
        .state          = NULL,
        .change_state   = NULL
    },
    {
        .name           = "new",
        .activate       = action_new,
        .parameter_type = "i",
        .state          = NULL,
        .change_state   = NULL
    },
    {
        .name           = "open",
        .activate       = action_open,
        .parameter_type = NULL,
        .state          = NULL,
        .change_state   = NULL
    },
    {
        .name           = "open-with",
        .activate       = action_open_with,
        .parameter_type = NULL,
        .state          = NULL,
        .change_state   = NULL
    },
    {
        .name           = "paste",
        .activate       = action_paste,
        .parameter_type = NULL,
        .state          = NULL,
        .change_state   = NULL
    },
    {
        .name           = "rename",
        .activate       = action_rename,
        .parameter_type = NULL,
        .state          = NULL,
        .change_state   = NULL
    },
    {
        .name           = "copy-to",
        .activate       = action_transfer,
        .parameter_type = NULL,
        .state          = NULL,
        .change_state   = NULL
    },
    {
        .name           = "move-to",
        .activate       = action_transfer,
        .parameter_type = NULL,
        .state          = NULL,
        .change_state   = NULL
    },
    {
        .name           = "create-shortcut",
        .activate       = action_create_shortcut,
        .parameter_type = NULL,
        .state          = NULL,
        .change_state   = NULL
    }
};

//
// GLIB OOP/CLASS INSTANCE DEFINITIONS
//
struct _WinTCShViewFSClass
{
    GObjectClass __parent__;
};

struct _WinTCShViewFS
{
    GObject __parent__;

    // FS state
    //
    gboolean is_new; // Track if this view has ever been refreshed before
    gchar*   parent_path;
    gchar*   path;

    gchar*   guid_context;
    gchar*   guid_rel_path;

    GFileMonitor* fs_monitor;
    GHashTable*   fs_map_entries;
    GHashTable*   fs_map_hidden;

    WinTCShFSClipboard* fs_clipboard;
    WinTCShextHost*     shext_host;

    guint  next_new_hash; // For flagging a view item we just made as new

    GHashTable* map_actions_to_targets;

    // Visuals
    //
    gchar* custom_name;
    gchar* custom_icon;
};

//
// GLIB TYPE DEFINITIONS & CTORS
//
G_DEFINE_TYPE_WITH_CODE(
    WinTCShViewFS,
    wintc_sh_view_fs,
    G_TYPE_OBJECT,
    G_IMPLEMENT_INTERFACE(
        WINTC_TYPE_ISHEXT_VIEW,
        wintc_sh_view_fs_ishext_view_interface_init
    )
)

WINTC_SH_DEFINE_CB_VW_ACTIONS_CLEANUP(
    WinTCShViewFS,
    map_actions_to_targets
)

static void wintc_sh_view_fs_class_init(
    WinTCShViewFSClass* klass
)
{
    GObjectClass* object_class = G_OBJECT_CLASS(klass);

    object_class->constructed  = wintc_sh_view_fs_constructed;
    object_class->dispose      = wintc_sh_view_fs_dispose;
    object_class->finalize     = wintc_sh_view_fs_finalize;
    object_class->get_property = wintc_sh_view_fs_get_property;
    object_class->set_property = wintc_sh_view_fs_set_property;

    g_object_class_override_property(
        object_class,
        PROP_ICON_NAME,
        "icon-name"
    );

    g_object_class_install_property(
        object_class,
        PROP_SHEXT_HOST,
        g_param_spec_object(
            "shext-host",
            "ShextHost",
            "The shell extension host.",
            WINTC_TYPE_SHEXT_HOST,
            G_PARAM_WRITABLE | G_PARAM_CONSTRUCT_ONLY
        )
    );
    g_object_class_install_property(
        object_class,
        PROP_PATH_INFO,
        g_param_spec_pointer(
            "path-info",
            "PathInfo",
            "The path to open in the view.",
            G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY
        )
    );
}

static void wintc_sh_view_fs_init(
    WinTCShViewFS* self
)
{
    self->is_new       = TRUE;
    self->fs_clipboard = wintc_sh_fs_clipboard_new();

    WINTC_SH_INIT_VW_ACTIONS(self, map_actions_to_targets);
}

static void wintc_sh_view_fs_ishext_view_interface_init(
    WinTCIShextViewInterface* iface
)
{
    iface->activate_item           = wintc_sh_view_fs_activate_item;
    iface->compare_items           = wintc_sh_view_fs_compare_items;
    iface->drag_execute            = wintc_sh_view_fs_drag_execute;
    iface->drag_test               = wintc_sh_view_fs_drag_test;
    iface->drop_execute            = wintc_sh_view_fs_drop_execute;
    iface->drop_test               = wintc_sh_view_fs_drop_test;
    iface->get_actions             = wintc_sh_view_fs_get_actions;
    iface->get_display_name        = wintc_sh_view_fs_get_display_name;
    iface->get_icon_name           = wintc_sh_view_fs_get_icon_name;
    iface->get_items               = wintc_sh_view_fs_get_items;
    iface->get_operations_for_item = wintc_sh_view_fs_get_operations_for_item;
    iface->get_operations_for_view = wintc_sh_view_fs_get_operations_for_view;
    iface->get_parent_path         = wintc_sh_view_fs_get_parent_path;
    iface->get_path                = wintc_sh_view_fs_get_path;
    iface->get_suggested_actions   = wintc_sh_view_fs_get_suggested_actions;
    iface->get_unique_hash         = wintc_sh_view_fs_get_unique_hash;
    iface->has_parent              = wintc_sh_view_fs_has_parent;
    iface->refresh_items           = wintc_sh_view_fs_refresh_items;
    iface->spawn_operation         = wintc_sh_view_fs_spawn_operation;
    iface->update_actions          = wintc_sh_view_fs_update_actions;
}

//
// CLASS VIRTUAL METHODS
//
static void wintc_sh_view_fs_constructed(
    GObject* object
)
{
    (G_OBJECT_CLASS(wintc_sh_view_fs_parent_class))->constructed(object);

    WinTCShViewFS* view_fs = WINTC_SH_VIEW_FS(object);

    GIcon* icon;

    wintc_sh_drive_monitor_get_path_mount_info(
        wintc_sh_drive_monitor_get(view_fs->shext_host),
        view_fs->path,
        &icon,
        &(view_fs->custom_name)
    );

    // FIXME: We're not handling if the icon theme changes
    //
    if (icon)
    {
        view_fs->custom_icon = wintc_icon_get_available_name(icon);

        g_object_unref(icon);
    }
}

static void wintc_sh_view_fs_dispose(
    GObject* object
)
{
    WinTCShViewFS* view_fs = WINTC_SH_VIEW_FS(object);

    g_clear_object(&(view_fs->fs_clipboard));
    g_clear_object(&(view_fs->fs_monitor));
    g_clear_object(&(view_fs->shext_host));

    g_hash_table_destroy(
        g_steal_pointer(&(view_fs->map_actions_to_targets))
    );

    if (view_fs->fs_map_entries)
    {
        g_hash_table_destroy(
            g_steal_pointer(&(view_fs->fs_map_entries))
        );
    }

    (G_OBJECT_CLASS(wintc_sh_view_fs_parent_class))->dispose(object);
}

static void wintc_sh_view_fs_finalize(
    GObject* object
)
{
    WinTCShViewFS* view_fs = WINTC_SH_VIEW_FS(object);

    g_free(view_fs->guid_context);
    g_free(view_fs->parent_path);
    g_free(view_fs->path);
    g_free(view_fs->custom_icon);
    g_free(view_fs->custom_name);

    g_clear_pointer(&(view_fs->fs_map_hidden), g_hash_table_destroy);

    (G_OBJECT_CLASS(wintc_sh_view_fs_parent_class))->finalize(object);
}

static void wintc_sh_view_fs_get_property(
    GObject*    object,
    guint       prop_id,
    GValue*     value,
    GParamSpec* pspec
)
{
    WinTCIShextView* view    = WINTC_ISHEXT_VIEW(object);
    WinTCShViewFS*   view_fs = WINTC_SH_VIEW_FS(object);

    switch (prop_id)
    {
        case PROP_PATH_INFO:
        {
            WinTCShextPathInfo* path_info =
                g_new0(WinTCShextPathInfo, 1);

            path_info->base_path =
                g_strdup_printf("file://%s", view_fs->path);

            g_value_set_pointer(value, path_info);

            break;
        }

        case PROP_ICON_NAME:
            g_value_set_string(
                value,
                wintc_ishext_view_get_icon_name(view)
            );
            break;

        default:
            G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
            break;
    }
}

static void wintc_sh_view_fs_set_property(
    GObject*      object,
    guint         prop_id,
    const GValue* value,
    GParamSpec*   pspec
)
{
    WinTCShViewFS* view_fs = WINTC_SH_VIEW_FS(object);

    switch (prop_id)
    {
        case PROP_SHEXT_HOST:
            view_fs->shext_host = g_value_dup_object(value);
            break;

        case PROP_PATH_INFO:
        {
            const WinTCShextPathInfo* path_info = g_value_get_pointer(value);

            gchar*       guid      = NULL;
            const gchar* guid_path = NULL;
            gint         path_len  = g_utf8_strlen(path_info->base_path, -1);
            gchar*       raw_path  = NULL;

            // If there's an extended path, this may be from a GUID origin like
            // the shell desktop
            //
            if (path_info->extended_path)
            {
                if (!g_str_has_prefix(path_info->extended_path, "/"))
                {
                    g_critical(
                        "shell: fs view: invalid extended path: %s",
                        path_info->extended_path
                    );
                    break;
                }

                // Look up the GUID portion
                //
                guid = wintc_sh_guid_for_path(path_info->base_path);

                if (!guid)
                {
                    g_critical(
                        "shell: fs view: invalid base path: %s",
                        path_info->base_path
                    );
                    break;
                }

                // Resolve the path
                //
                WinTCShPlace place = wintc_sh_get_place_from_guid(guid);

                switch (place)
                {
                    case WINTC_SH_PLACE_DESKTOP:
                        guid_path =
                            g_get_user_special_dir(
                                G_USER_DIRECTORY_DESKTOP
                            );
                        break;

                    default:
                        g_critical(
                            "shell: fs view: unsupported place: %d",
                            place
                        );
                        break;
                }

                raw_path =
                    g_build_path(
                        G_DIR_SEPARATOR_S,
                        guid_path,
                        path_info->extended_path + 1,
                        NULL
                    );

                path_len = g_utf8_strlen(raw_path, -1);
            }
            else
            {
                if (path_len < 7)
                {
                    g_critical(
                        "shell: fs view: invalid path: %s",
                        path_info->base_path
                    );
                    break;
                }

                path_len -= 7;
                raw_path  = g_strdup(path_info->base_path + 7);
            }

            // Strip off trailing /, unless this is literally /
            //
            if (path_len > 1 && g_str_has_suffix(raw_path, "/"))
            {
                view_fs->path =
                    g_utf8_substring(
                        raw_path,
                        0,
                        g_utf8_strlen(raw_path, -1) - 1
                    );
            }
            else
            {
                view_fs->path = g_steal_pointer(&raw_path);
            }

            // Create parent path string, if this isn't a drive root
            //
            if (
                !wintc_sh_drive_monitor_get_path_mount_info(
                    wintc_sh_drive_monitor_get(view_fs->shext_host),
                    view_fs->path,
                    NULL,
                    NULL
                )
            )
            {
                view_fs->parent_path = g_path_get_dirname(view_fs->path);
            }

            if (guid)
            {
                view_fs->guid_context = guid;
                view_fs->guid_rel_path =
                    view_fs->path + strlen(guid_path);
            }

            g_free(raw_path);

            break;
        }

        default:
            G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
            break;
    }
}

//
// INTERFACE METHODS (WinTCIShextView)
//
static void wintc_sh_view_fs_activate_item(
    WinTCIShextView*      view,
    guint                 item_hash,
    WinTCShextActCallback callback,
    gpointer              user_data
)
{
    WinTCShViewFS* view_fs = WINTC_SH_VIEW_FS(view);

    // Retrieve the item itself
    //
    WinTCShextViewItem* item =
        wintc_sh_view_fs_get_view_item(view_fs, item_hash);

    if (!item)
    {
        g_critical(
            "%s",
            "shell: fs - attempt to activate non-existent item"
        );
        return;
    }

    real_activate_item(
        view_fs,
        item,
        callback,
        user_data
    );
}

static gint wintc_sh_view_fs_compare_items(
    WinTCIShextView* view,
    guint            item_hash1,
    guint            item_hash2
)
{
    WinTCShViewFS* view_fs = WINTC_SH_VIEW_FS(view);

    return wintc_shext_view_item_compare_by_fs_order(
        wintc_sh_view_fs_get_view_item(view_fs, item_hash1),
        wintc_sh_view_fs_get_view_item(view_fs, item_hash2)
    );
}

static GList* wintc_sh_view_fs_drag_execute(
    WinTCIShextView* view,
    GList*           item_hashes,
    WINTC_UNUSED(WinTCShextDndTarget target)
)
{
    WinTCShViewFS* view_fs = WINTC_SH_VIEW_FS(view);

    GList* list_uris = NULL;

    for (GList* iter = item_hashes; iter; iter = iter->next)
    {
        WinTCShextViewItem* item =
            wintc_sh_view_fs_get_view_item(
                view_fs,
                GPOINTER_TO_UINT(iter->data)
            );

        list_uris =
            g_list_prepend(
                list_uris,
                wintc_sh_view_fs_build_path_for_view_item(
                    view_fs,
                    item,
                    TRUE
                )
            );
    }

    return g_list_reverse(list_uris);
}

static gboolean wintc_sh_view_fs_drag_test(
    WINTC_UNUSED(WinTCIShextView*    view),
    WINTC_UNUSED(GList*              item_hashes),
    WINTC_UNUSED(WinTCShextDndTarget target)
)
{
    return TRUE;
}

static gboolean wintc_sh_view_fs_drop_execute(
    WinTCIShextView*    view,
    GtkWindow*          wnd,
    guint               item_hash,
    const gchar* const* uris,
    gboolean            hint_copy,
    WINTC_UNUSED(GError** error)
)
{
    WinTCShViewFS* view_fs = WINTC_SH_VIEW_FS(view);

    //
    // FIXME: Handle file on executable program/script later
    //

    // Determine where this is going
    //
    GList* sources     = wintc_list_new_from_const_strv(uris);
    gchar* target_path = NULL;

    if (item_hash)
    {
        WinTCShextViewItem* view_item =
            wintc_sh_view_fs_get_view_item(view_fs, item_hash);

        if (!(view_item->is_leaf))
        {
            target_path =
                wintc_sh_view_fs_build_path_for_view_item(
                    view_fs,
                    view_item,
                    FALSE
                );
        }
    }

    if (!target_path)
    {
        target_path = g_strdup(view_fs->path);
    }

    // Do the op
    //
    WinTCShFSOperation* op =
        wintc_sh_fs_operation_new(
            sources,
            target_path,
            hint_copy ?
                WINTC_SH_FS_OPERATION_COPY :
                WINTC_SH_FS_OPERATION_MOVE
        );

    g_signal_connect(
        op,
        "done",
        G_CALLBACK(on_fs_operation_done),
        sources
    );

    wintc_sh_fs_operation_do(op, wnd);

    g_free(target_path);

    return TRUE;
}

static gboolean wintc_sh_view_fs_drop_test(
    WinTCIShextView* view,
    guint            item_hash,
    WINTC_UNUSED(const gchar* const* uris)
)
{
    WinTCShViewFS* view_fs = WINTC_SH_VIEW_FS(view);

    // For now - treat the view itself as always writable
    //
    if (!item_hash)
    {
        return TRUE;
    }

    // Check the recipient item...
    // 
    WinTCShextViewItem* view_item =
        wintc_sh_view_fs_get_view_item(view_fs, item_hash);

    if (!(view_item->is_leaf)) // Folders are treated as writable
    {
        return TRUE;
    }

    // FIXME: Should allow drops for executable files/scripts - we don't store
    //        file type in the view item at the moment
    //
    return FALSE;
}

static GActionGroup* wintc_sh_view_fs_get_actions(
    WinTCIShextView* view,
    GtkWindow*       wnd
)
{
    WinTCShViewFS* view_fs = WINTC_SH_VIEW_FS(view);

    GSimpleActionGroup* actions = g_simple_action_group_new();

    WINTC_SH_CREATE_VW_ACTIONS_GROUP(
        view_fs,
        map_actions_to_targets,
        actions,
        S_FS_ACTIONS,
        wnd
    );

    static const gchar* s_selection_actions[] = {
        "rename", "copy-to", "move-to", "create-shortcut"
    };

    for (gsize i = 0; i < G_N_ELEMENTS(s_selection_actions); i++)
    {
        g_simple_action_set_enabled(
            G_SIMPLE_ACTION(
                g_action_map_lookup_action(
                    G_ACTION_MAP(actions),
                    s_selection_actions[i]
                )
            ),
            FALSE
        );
    }

    // Bind paste to clipboard
    //
    GAction* action_paste =
        g_action_map_lookup_action(
            G_ACTION_MAP(actions),
            "paste"
        );

    g_object_bind_property(
        G_OBJECT(view_fs->fs_clipboard),
        "can-paste",
        G_OBJECT(action_paste),
        "enabled",
        G_BINDING_SYNC_CREATE
    );

    return G_ACTION_GROUP(actions);
}

static const gchar* wintc_sh_view_fs_get_display_name(
    WinTCIShextView* view
)
{
    WinTCShViewFS* view_fs = WINTC_SH_VIEW_FS(view);

    if (view_fs->custom_name)
    {
        return view_fs->custom_name;
    }

    return g_strrstr(view_fs->path, G_DIR_SEPARATOR_S) + 1;
}

static const gchar* wintc_sh_view_fs_get_icon_name(
    WinTCIShextView* view
)
{
    WinTCShViewFS* view_fs = WINTC_SH_VIEW_FS(view);

    if (view_fs->custom_icon)
    {
        return view_fs->custom_icon;
    }

    return "inode-directory";
}

static GList* wintc_sh_view_fs_get_items(
    WinTCIShextView* view
)
{
    WinTCShViewFS* view_fs = WINTC_SH_VIEW_FS(view);

    if (view_fs->is_new)
    {
        wintc_sh_view_fs_refresh_items(view);
        return NULL;
    }

    return g_hash_table_get_values(view_fs->fs_map_entries);
}

static GMenuModel* wintc_sh_view_fs_get_operations_for_item(
    WinTCIShextView* view,
    guint            item_hash
)
{
    // Retrieve the view item itself
    //
    WinTCShViewFS* view_fs = WINTC_SH_VIEW_FS(view);

    WinTCShextViewItem* view_item =
        wintc_sh_view_fs_get_view_item(view_fs, item_hash);

    if (!view_item)
    {
        g_critical("%s", "shell: fs - no such item for menu");
        return NULL;
    }

    // FIXME: Extremely simplistic for now, does not cover shell extensions or
    //        anything!
    //
    GtkBuilder* builder;
    GMenuModel* menu;

    builder =
        gtk_builder_new_from_resource(
            view_item->is_leaf ?
              "/uk/oddmatics/wintc/shell/menufslf.ui" :
              "/uk/oddmatics/wintc/shell/menufsvw.ui"
        );

    wintc_lc_builder_preprocess_widget_text(builder);

    menu =
        G_MENU_MODEL(
            g_object_ref(
                gtk_builder_get_object(builder, "menu")
            )
        );

    g_object_unref(builder);

    return menu;
}

static GMenuModel* wintc_sh_view_fs_get_operations_for_view(
    WINTC_UNUSED(WinTCIShextView* view)
)
{
    GtkBuilder* builder;
    GMenuModel* menu;

    builder =
        gtk_builder_new_from_resource(
            "/uk/oddmatics/wintc/shell/menufs.ui"
        );

    wintc_lc_builder_preprocess_widget_text(builder);

    menu =
        G_MENU_MODEL(
            g_object_ref(
                gtk_builder_get_object(builder, "menu")
            )
        );

    // Populate New submenu
    //
    GMenu* section_new_templates =
        G_MENU(
            gtk_builder_get_object(
                builder,
                "section-new"
            )
        );

    GMenuModel* menu_new = wintc_sh_new_menu_get_menu();

    g_menu_insert_submenu(
        section_new_templates,
        0,
        "New",
        menu_new
    );

    g_object_unref(builder);

    return menu;
}

static void wintc_sh_view_fs_get_parent_path(
    WinTCIShextView*    view,
    WinTCShextPathInfo* path_info
)
{
    WinTCShViewFS* view_fs = WINTC_SH_VIEW_FS(view);

    // Special handling for if this is a FS view created underneath a shell
    // folder
    //
    if (view_fs->guid_context)
    {
        path_info->base_path =
            wintc_sh_path_for_guid(view_fs->guid_context);
        path_info->extended_path =
            g_path_get_dirname(view_fs->guid_rel_path);

        if (
            g_strcmp0(path_info->extended_path, "/") == 0 ||
            g_strcmp0(path_info->extended_path, ".") == 0
        )
        {
            g_free(g_steal_pointer(&(path_info->extended_path)));
        }

        return;
    }

    // Default handling: nav to parent, unless this is the drive root in which
    // case nav to My Computer
    //
    if (view_fs->parent_path)
    {
        path_info->base_path =
            g_strdup_printf("file://%s", view_fs->parent_path);
    }
    else
    {
        path_info->base_path =
            g_strdup(
                wintc_sh_get_place_path(
                    WINTC_SH_PLACE_DRIVES
                )
            );
    }
}

static void wintc_sh_view_fs_get_path(
    WinTCIShextView*    view,
    WinTCShextPathInfo* path_info
)
{
    WinTCShViewFS* view_fs = WINTC_SH_VIEW_FS(view);

    path_info->base_path =
        g_strdup_printf("file://%s", view_fs->path);
}

static GMenuModel* wintc_sh_view_fs_get_suggested_actions(
    WinTCIShextView* view,
    guint item_hash
)
{
    if (item_hash)
    {
        g_critical(
            "%s",
            "shell: vwfs suggested actions for item not implemented"
        );

        return NULL;
    }

    // Construct the suggested actions menu UI
    //
    GtkBuilder* builder =
        gtk_builder_new_from_resource("/uk/oddmatics/wintc/shell/amfsvw.ui");

    GMenuModel* menu = NULL;

    wintc_lc_builder_preprocess_widget_text(builder);

    wintc_builder_get_objects(
        builder,
        "menu", &menu,
        NULL
    );

    WinTCShViewFS* view_fs = WINTC_SH_VIEW_FS(view);
    GMenu* other_places = G_MENU(gtk_builder_get_object(builder, "other-places"));

    // The first link leads up a level: to the parent folder, or to
    // My Computer when this is the root of a drive.
    //
    if (view_fs->parent_path)
    {
        gchar*       name      = NULL;
        GIcon*       icon      = NULL;
        const gchar* icon_name = "folder";

        gboolean is_mount = wintc_sh_drive_monitor_get_path_mount_info(
            wintc_sh_drive_monitor_get(view_fs->shext_host),
            view_fs->parent_path,
            &icon,
            &name
        );

        if (is_mount)
        {
            icon_name = "drive-harddisk";
            if (G_IS_THEMED_ICON(icon))
            {
                const gchar* const* names =
                    g_themed_icon_get_names(G_THEMED_ICON(icon));

                if (names && names[0])
                {
                    icon_name = names[0];
                }
            }
        }

        if (!name)
        {
            name = g_filename_display_basename(view_fs->parent_path);
        }

        GMenuItem* parent = g_menu_item_new(name, NULL);

        g_menu_item_set_attribute(parent, "icon", "s", icon_name);
        g_menu_item_set_attribute(parent, "task-action", "s", "win.nav-up");
        g_menu_prepend_item(other_places, parent);

        g_object_unref(parent);
        g_clear_object(&icon);
        g_free(name);
    }
    else
    {
        GMenuModel* places = G_MENU_MODEL(other_places);
        gint        count  = g_menu_model_get_n_items(places);

        for (gint i = 1; i < count; i++)
        {
            gchar* place = NULL;
            g_menu_model_get_item_attribute(places, i, "place", "s", &place);
            gboolean is_computer = g_strcmp0(place, "drives") == 0;
            g_free(place);

            if (!is_computer)
            {
                continue;
            }

            GMenuItem* computer = g_menu_item_new_from_model(places, i);

            g_menu_remove(other_places, i);
            g_menu_prepend_item(other_places, computer);
            g_object_unref(computer);
            break;
        }
    }

    g_object_ref(menu);

    g_object_unref(builder);

    return menu;
}

static guint wintc_sh_view_fs_get_unique_hash(
    WinTCIShextView* view
)
{
    WinTCShViewFS* view_fs = WINTC_SH_VIEW_FS(view);

    return wintc_sh_view_fs_get_contextual_hash(
        view_fs,
        view_fs->path
    );
}

static gboolean wintc_sh_view_fs_has_parent(
    WINTC_UNUSED(WinTCIShextView* view)
)
{
    return TRUE;
}

static void wintc_sh_view_fs_refresh_items(
    WinTCIShextView* view
)
{
    WinTCShViewFS* view_fs = WINTC_SH_VIEW_FS(view);

    WINTC_LOG_DEBUG("%s", "shell: refresh fs view");

    view_fs->is_new = FALSE;

    _wintc_ishext_view_refreshing(view);

    if (view_fs->fs_map_entries)
    {
        g_hash_table_destroy(
            g_steal_pointer(&(view_fs->fs_map_entries))
        );
    }

    // FIXME: Error handling (no way of passing to caller)
    //
    GList* entries =
        wintc_sh_fs_get_names_as_list(
            view_fs->path,
            FALSE,
            0,
            FALSE,
            NULL
        );

    wintc_sh_view_fs_load_hidden(view_fs);

    // Spawn file monitor if needed
    //
    if (!view_fs->fs_monitor)
    {
        GFile* this_dir = g_file_new_for_path(view_fs->path);

        view_fs->fs_monitor =
            g_file_monitor_directory(
                this_dir,
                0,
                NULL,
                NULL
            );

        if (view_fs->fs_monitor)
        {
            g_signal_connect(
                view_fs->fs_monitor,
                "changed",
                G_CALLBACK(on_file_monitor_changed),
                view_fs
            );
        }

        g_object_unref(this_dir);
    }

    // Enumerate the entries now
    //
    gchar* entry_path;

    view_fs->fs_map_entries =
        g_hash_table_new_full(
            g_direct_hash,
            g_direct_equal,
            NULL,
            (GDestroyNotify) clear_view_item
        );

    for (GList* iter = entries; iter; iter = iter->next)
    {
        if (wintc_sh_view_fs_is_hidden(view_fs, (gchar*) iter->data))
        {
            g_clear_pointer(&(iter->data), g_free);
            continue;
        }

        GFile*              file;
        GIcon*              icon = NULL;
        gboolean            is_dir;
        WinTCShextViewItem* item = g_new(WinTCShextViewItem, 1);

        entry_path =
            g_build_path(
                G_DIR_SEPARATOR_S,
                view_fs->path,
                (gchar*) iter->data,
                NULL
            );

        file   = g_file_new_for_path(entry_path);
        is_dir = g_file_test(entry_path, G_FILE_TEST_IS_DIR);

        if (is_dir)
        {
            is_dir =
                !wintc_sh_drive_monitor_get_path_mount_info(
                    wintc_sh_drive_monitor_get(view_fs->shext_host),
                    entry_path,
                    &icon,
                    NULL
                );
        }

        item->display_name = (gchar*) g_steal_pointer(&(iter->data));
        item->icon_name    = is_dir ?
                                 g_strdup("inode-directory") :
                                 (
                                     icon ?
                                        wintc_icon_get_available_name(icon) :
                                        get_file_mime_icon(file)
                                 );
        item->is_leaf      = !is_dir;
        item->hash         = wintc_sh_view_fs_get_contextual_hash(
                                 view_fs,
                                 entry_path
                             );

        g_free(entry_path);
        g_object_unref(file);
        g_clear_object(&icon);

        g_hash_table_insert(
            view_fs->fs_map_entries,
            GUINT_TO_POINTER(item->hash),
            item
        );
    }

    g_list_free(entries);

    // Provide update
    //
    WinTCShextViewItemsUpdate update = { 0 };

    GList* items = g_hash_table_get_values(view_fs->fs_map_entries);

    update.data = items;
    update.done = TRUE;

    _wintc_ishext_view_items_added(view, &update);

    g_list_free(items);
}

static WinTCShextOperation* wintc_sh_view_fs_spawn_operation(
    WinTCIShextView* view,
    gint             operation_id,
    GList*           targets,
    WINTC_UNUSED(GError** error)
)
{
    // Spawn op
    //
    WinTCShextOperation* ret = g_new(WinTCShextOperation, 1);

    ret->view = view;

    switch (operation_id)
    {
        default:
            g_clear_pointer(&ret, g_free);
            g_critical("%s", "shell: fs - invalid op");

            break;
    }

    g_clear_list(&targets, NULL);

    return ret;
}

static void wintc_sh_view_fs_update_actions(
    WinTCIShextView* view,
    GActionGroup*    actions,
    GList*           items
)
{
    WinTCShViewFS* view_fs = WINTC_SH_VIEW_FS(view);

    WinTCShViewActions* ctx =
        g_hash_table_lookup(view_fs->map_actions_to_targets, actions);

    WINTC_SH_UPDATE_VW_ACTIONS_GROUP(ctx, items);

    g_simple_action_set_enabled(
        G_SIMPLE_ACTION(g_action_map_lookup_action(G_ACTION_MAP(actions), "rename")),
        items && !items->next
    );
    g_simple_action_set_enabled(
        G_SIMPLE_ACTION(g_action_map_lookup_action(G_ACTION_MAP(actions), "copy-to")),
        items != NULL
    );
    g_simple_action_set_enabled(
        G_SIMPLE_ACTION(g_action_map_lookup_action(G_ACTION_MAP(actions), "move-to")),
        items != NULL
    );
    g_simple_action_set_enabled(
        G_SIMPLE_ACTION(g_action_map_lookup_action(G_ACTION_MAP(actions), "create-shortcut")),
        items != NULL
    );
}

//
// PUBLIC FUNCTIONS
//
WinTCIShextView* wintc_sh_view_fs_new(
    WinTCShextHost*           shext_host,
    const WinTCShextPathInfo* path_info
)
{
    return WINTC_ISHEXT_VIEW(
        g_object_new(
            WINTC_TYPE_SH_VIEW_FS,
            "path-info",  path_info,
            "shext-host", shext_host,
            NULL
        )
    );
}

//
// PRIVATE FUNCTIONS
//
static void clear_view_item(
    WinTCShextViewItem* item
)
{
    g_free(item->display_name);
    g_free(item->icon_name);
    g_free(item);
}

static gchar* get_file_mime_icon(
    GFile* file
)
{
    GIcon* icon = wintc_sh_fs_get_file_icon(file);
    gchar* ret  = wintc_icon_get_available_name(icon);

    g_object_unref(icon);

    return ret;
}

static void real_activate_item(
    WinTCShViewFS*        view_fs,
    WinTCShextViewItem*   item,
    WinTCShextActCallback callback,
    gpointer              user_data
)
{
    GError* error = NULL;

    // If the target is a dir or has a shell extension then set that as
    // the target path
    //
    gchar* next_path;
    gchar* target_path = NULL;

    next_path =
        wintc_sh_view_fs_build_path_for_view_item(
            view_fs,
            item,
            FALSE
        );

    if (
        !(item->is_leaf) ||
        wintc_sh_drive_monitor_get_path_mount_info(
            wintc_sh_drive_monitor_get(view_fs->shext_host),
            next_path,
            NULL,
            NULL
        )
    )
    {
        target_path = g_strdup_printf("file://%s", next_path);
    }
    else
    {
        gchar* mime_type = wintc_query_mime_for_file(next_path, &error);

        if (mime_type)
        {
            if (
                wintc_shext_host_has_view_for_mime(
                    view_fs->shext_host,
                    mime_type
                )
            )
            {
                target_path = g_strdup_printf("file://%s", next_path);
            }

            g_free(mime_type);
        }
        else
        {
            wintc_log_error_and_clear(&error);
        }
    }

    // If there is a target path, then either navigate there, or open a new
    // window to navigate there
    //
    // Otherwise just run the command
    //
    WinTCShextActResult* result = g_new0(WinTCShextActResult, 1);

    result->view = WINTC_ISHEXT_VIEW(view_fs);

    if (target_path)
    {
        if (callback)
        {
            WinTCShextPathInfo* path_info = g_new0(WinTCShextPathInfo, 1);

            if (view_fs->guid_context)
            {
                path_info->base_path =
                    wintc_sh_path_for_guid(view_fs->guid_context);
                path_info->extended_path =
                    g_strdup(
                        next_path + (view_fs->guid_rel_path - view_fs->path)
                    );
            }
            else
            {
                path_info->base_path = g_steal_pointer(&target_path);
            }

            result->result = WINTC_SHEXT_ACT_RESULT_NAVIGATE;
            result->data   = path_info;
        }
        else
        {
            if (wintc_launch_command(target_path, &error))
            {
                result->result = WINTC_SHEXT_ACT_RESULT_NONE;
            }
            else
            {
                result->result = WINTC_SHEXT_ACT_RESULT_FAILED;
                result->data   = error;
            }
        }

        g_free(target_path);
    }
    else
    {
        if (wintc_launch_command(next_path, &error))
        {
            result->result = WINTC_SHEXT_ACT_RESULT_NONE;
        }
        else
        {
            result->result = WINTC_SHEXT_ACT_RESULT_FAILED;
            result->data   = error;
        }
    }

    if (callback)
    {
        callback(result, user_data);
    }
    else
    {
        if (result->result == WINTC_SHEXT_ACT_RESULT_FAILED)
        {
            wintc_log_error_and_clear((GError**) &result->data);
        }
    }

    wintc_shext_act_result_free(result);
    g_free(next_path);
}

static gchar* wintc_sh_view_fs_build_path_for_view_item(
    WinTCShViewFS*      view_fs,
    WinTCShextViewItem* item,
    gboolean            uri
)
{
    const gchar* format =
        uri ? "file://%s/%s" : "%s/%s";
    const gchar* base =
        g_strcmp0(view_fs->path, "/") == 0 ? "" : view_fs->path;

    return g_strdup_printf(
        format,
        base,
        item->display_name
    );
}

static GList* wintc_sh_view_fs_convert_list_hashes(
    WinTCShViewFS* view_fs,
    GList*         list_items
)
{
    // NOTE: This returns a new list of paths, owned by the caller - the list
    //       of hashes is left alone, because it belongs to the action context
    //       and may be used again
    //
    GList* list_paths = NULL;

    for (GList* iter = list_items; iter; iter = iter->next)
    {
        WinTCShextViewItem* item =
            wintc_sh_view_fs_get_view_item(
                view_fs,
                GPOINTER_TO_UINT(iter->data)
            );

        if (!item)
        {
            continue;
        }

        list_paths =
            g_list_prepend(
                list_paths,
                wintc_sh_view_fs_build_path_for_view_item(
                    view_fs,
                    item,
                    FALSE
                )
            );
    }

    return g_list_reverse(list_paths);
}

static gboolean wintc_sh_view_fs_is_hidden(
    WinTCShViewFS* view_fs,
    const gchar*   name
)
{
    // XP doesn't show hidden files by default - on Linux they are dotfiles
    // plus whatever the folder's .hidden file lists (same as GIO)
    //
    if (!name || name[0] == '.')
    {
        return TRUE;
    }

    return view_fs->fs_map_hidden &&
           g_hash_table_contains(view_fs->fs_map_hidden, name);
}

static void wintc_sh_view_fs_load_hidden(
    WinTCShViewFS* view_fs
)
{
    gchar* contents    = NULL;
    gchar* hidden_path =
        g_build_filename(view_fs->path, ".hidden", NULL);

    g_clear_pointer(&(view_fs->fs_map_hidden), g_hash_table_destroy);

    if (g_file_get_contents(hidden_path, &contents, NULL, NULL))
    {
        gchar** lines = g_strsplit(contents, "\n", -1);

        view_fs->fs_map_hidden =
            g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);

        for (gchar** line = lines; *line; line++)
        {
            if (**line)
            {
                g_hash_table_add(
                    view_fs->fs_map_hidden,
                    g_strdup(*line)
                );
            }
        }

        g_strfreev(lines);
        g_free(contents);
    }

    g_free(hidden_path);
}

static guint wintc_sh_view_fs_get_contextual_hash(
    WinTCShViewFS* view_fs,
    const gchar*   path
)
{
    guint  hash;

    if (view_fs->guid_context)
    {
        // Special case handling for FS views that are created underneath a shell
        // folder -- essentially insert the GUID path as part of the hash
        //
        gchar* tmp =
            g_strdup_printf(
                "::{%s}%s",
                view_fs->guid_context,
                path + (view_fs->guid_rel_path - view_fs->path)
            );

        hash = g_str_hash(tmp);

        g_free(tmp);
    }
    else
    {
        hash = g_str_hash(path);
    }

    return hash;
}

static WinTCShextViewItem* wintc_sh_view_fs_get_view_item(
    WinTCShViewFS* view_fs,
    guint          item_hash
)
{
    return
        (WinTCShextViewItem*)
        g_hash_table_lookup(
            view_fs->fs_map_entries,
            GUINT_TO_POINTER(item_hash)
        );
}

//
// CALLBACKS
//
static void action_copymove(
    WINTC_UNUSED(GSimpleAction* action),
    GVariant* parameter,
    gpointer  user_data
)
{
    WinTCShViewActions* ctx     = (WinTCShViewActions*) user_data;
    WinTCShViewFS*      view_fs = WINTC_SH_VIEW_FS(ctx->view);


    GError* error        = NULL;
    GList*  list_targets =
        wintc_sh_view_fs_convert_list_hashes(
            view_fs,
            ctx->targets
        );

    if (
        !wintc_sh_fs_clipboard_copymove(
            view_fs->fs_clipboard,
            list_targets,
            g_variant_get_boolean(parameter),
            &error
        )
    )
    {
        wintc_display_error_and_clear(&error, NULL);
    }
}

static void action_delete(
    WINTC_UNUSED(GSimpleAction* action),
    WINTC_UNUSED(GVariant* parameter),
    gpointer user_data
)
{
    WinTCShViewActions* ctx     = (WinTCShViewActions*) user_data;
    WinTCShViewFS*      view_fs = WINTC_SH_VIEW_FS(ctx->view);

    GList*              list_targets;
    WinTCShFSOperation* op;

    // Same as Windows, holding Shift deletes straight away instead of going
    // to the Recycle Bin (Shift+Delete, or Shift whilst picking Delete)
    //
    GdkModifierType state     = 0;
    gboolean        permanent =
        gtk_get_current_event_state(&state) &&
        (state & GDK_SHIFT_MASK);

    list_targets =
        wintc_sh_view_fs_convert_list_hashes(
            view_fs,
            ctx->targets
        );

    op =
        wintc_sh_fs_operation_new(
            list_targets,
            NULL,
            permanent ?
                WINTC_SH_FS_OPERATION_DELETE :
                WINTC_SH_FS_OPERATION_TRASH
        );

    g_list_free_full(list_targets, (GDestroyNotify) g_free);

    g_signal_connect(
        op,
        "done",
        G_CALLBACK(on_fs_operation_done),
        NULL
    );

    wintc_sh_fs_operation_do(op, ctx->wnd);
}

static void action_new(
    WINTC_UNUSED(GSimpleAction* action),
    GVariant* parameter,
    gpointer  user_data
)
{
    WinTCShViewActions* ctx     = (WinTCShViewActions*) user_data;
    WinTCShViewFS*      view_fs = WINTC_SH_VIEW_FS(ctx->view);

    GError* error = NULL;

    if (
        !wintc_sh_new_menu_create_file(
            view_fs->path,
            g_variant_get_int32(parameter),
            &(view_fs->next_new_hash),
            &error
        )
    )
    {
        wintc_display_error_and_clear(&error, ctx->wnd);
    }
}

static void action_open(
    WINTC_UNUSED(GSimpleAction* action),
    WINTC_UNUSED(GVariant* parameter),
    gpointer user_data
)
{
    WinTCShViewActions* ctx     = (WinTCShViewActions*) user_data;
    WinTCShViewFS*      view_fs = WINTC_SH_VIEW_FS(ctx->view);

    // Navigating the window replaces the view, which disposes it along with
    // this action context - so hold onto what we need here
    //
    GList*     targets = g_list_copy(ctx->targets);
    GtkWindow* wnd     = ctx->wnd;

    g_object_ref(view_fs);

    // If a single item is being opened from within a shell window (eg.
    // Explorer), and the user wants to browse folders in the same window,
    // then navigate that window rather than opening a new one
    //
    WinTCShextActCallback callback     = NULL;
    gpointer              user_data_cb = NULL;

    if (
        targets && !(targets->next) &&
        WINTC_IS_ISHEXT_SHELL_WINDOW(wnd)
    )
    {
        WinTCShFolderOptions* fldr_opts = wintc_sh_folder_options_new();

        if (wintc_sh_folder_options_get_browse_in_same_window(fldr_opts))
        {
            callback     = cb_open_in_shell_window;
            user_data_cb = wnd;
        }

        g_object_unref(fldr_opts);
    }

    // Iterate over to activate the items
    //
    // NOTE: The targets are item hashes, which is what the entry map is keyed
    //       by, so there is no need to convert them to paths here
    //
    for (GList* iter = targets; iter; iter = iter->next)
    {
        WinTCShextViewItem* item =
            wintc_sh_view_fs_get_view_item(
                view_fs,
                GPOINTER_TO_UINT(iter->data)
            );

        if (!item)
        {
            continue;
        }

        // Valid - attempt launch
        //
        real_activate_item(
            view_fs,
            item,
            callback,
            user_data_cb
        );
    }

    g_list_free(targets);
    g_object_unref(view_fs);
}

static void action_open_with(
    WINTC_UNUSED(GSimpleAction* action),
    WINTC_UNUSED(GVariant* parameter),
    gpointer user_data
)
{
    WinTCShViewActions* ctx     = (WinTCShViewActions*) user_data;
    WinTCShViewFS*      view_fs = WINTC_SH_VIEW_FS(ctx->view);

    // Only need the first item from the list
    //
    WinTCShextViewItem* item;
    gchar*              path;

    item =
        wintc_sh_view_fs_get_view_item(
            view_fs,
            GPOINTER_TO_UINT(ctx->targets->data)
        );

    path =
        wintc_sh_view_fs_build_path_for_view_item(
            view_fs,
            item,
            FALSE
        );

    // Spawn the dialog
    //
    GtkWidget* dlg = wintc_sh_open_with_dialog_new(path);

    gtk_window_present(GTK_WINDOW(dlg));

    g_free(path);
}

static void action_paste(
    WINTC_UNUSED(GSimpleAction* action),
    WINTC_UNUSED(GVariant* parameter),
    gpointer user_data
)
{
    WinTCShViewActions* ctx     = (WinTCShViewActions*) user_data;
    WinTCShViewFS*      view_fs = WINTC_SH_VIEW_FS(ctx->view);

    GError* error = NULL;

    if (
        !wintc_sh_fs_clipboard_paste(
            view_fs->fs_clipboard,
            view_fs->path,
            ctx->wnd,
            &error
        )
    )
    {
        wintc_display_error_and_clear(&error, ctx->wnd);
    }
}

static void action_rename(
    WINTC_UNUSED(GSimpleAction* action),
    WINTC_UNUSED(GVariant*      parameter),
    gpointer                    user_data
)
{
    WinTCShViewActions* ctx = user_data;
    if (!ctx->targets || ctx->targets->next)
    {
        return;
    }

    WinTCShViewFS* view_fs = WINTC_SH_VIEW_FS(ctx->view);
    WinTCShextViewItem* item = wintc_sh_view_fs_get_view_item(
        view_fs, GPOINTER_TO_UINT(ctx->targets->data)
    );
    if (!item)
    {
        return;
    }

    // A modal dialog can process view updates. Keep owned objects instead
    // of referring to the action context or selection after gtk_dialog_run.
    //
    GFile* dir  = g_file_new_for_path(view_fs->path);
    GFile* file = g_file_get_child(dir, item->display_name);
    GError* error = NULL;
    GFileInfo* info = g_file_query_info(
        file, G_FILE_ATTRIBUTE_STANDARD_EDIT_NAME,
        G_FILE_QUERY_INFO_NOFOLLOW_SYMLINKS, NULL, &error
    );
    if (!info)
    {
        wintc_display_error_and_clear(&error, ctx->wnd);
        g_object_unref(file);
        g_object_unref(dir);
        return;
    }

    const gchar* edit_name = g_file_info_get_edit_name(info);
    gchar* old_name = edit_name ? g_strdup(edit_name) :
        g_filename_display_name(item->display_name);
    g_object_unref(info);

    GtkWidget* dialog = gtk_dialog_new_with_buttons(
        "Rename", ctx->wnd, GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        "_Cancel", GTK_RESPONSE_CANCEL, "_OK", GTK_RESPONSE_OK, NULL
    );
    g_object_ref_sink(dialog);
    GtkWidget* entry = gtk_entry_new();
    GtkWidget* box = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    gtk_entry_set_text(GTK_ENTRY(entry), old_name);
    gtk_entry_set_width_chars(GTK_ENTRY(entry), 40);
    gtk_entry_set_activates_default(GTK_ENTRY(entry), TRUE);
    gtk_container_set_border_width(GTK_CONTAINER(box), 12);
    gtk_container_add(GTK_CONTAINER(box), entry);
    gtk_dialog_set_default_response(GTK_DIALOG(dialog), GTK_RESPONSE_OK);
    gtk_widget_show(entry);
    gtk_widget_grab_focus(entry);
    gtk_editable_select_region(GTK_EDITABLE(entry), 0, -1);

    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_OK)
    {
        const gchar* name = gtk_entry_get_text(GTK_ENTRY(entry));
        if (!*name || strchr(name, G_DIR_SEPARATOR) ||
            g_str_equal(name, ".") || g_str_equal(name, ".."))
        {
            g_set_error_literal(
                &error, G_IO_ERROR, G_IO_ERROR_INVALID_FILENAME,
                "Enter a valid file or folder name."
            );
        }
        else if (!g_str_equal(name, old_name))
        {
            GFile* dest = g_file_get_child_for_display_name(dir, name, &error);
            if (dest)
            {
                // No overwrite and no copy/delete fallback for Rename.
                //
                g_file_move(file, dest, G_FILE_COPY_NO_FALLBACK_FOR_MOVE |
                            G_FILE_COPY_NOFOLLOW_SYMLINKS, NULL, NULL, NULL, &error);
                g_object_unref(dest);
            }
        }
        if (error)
        {
            wintc_display_error_and_clear(&error, GTK_WINDOW(dialog));
        }
    }

    gtk_widget_destroy(dialog);
    g_object_unref(dialog);
    g_free(old_name);
    g_object_unref(file);
    g_object_unref(dir);
}

static void action_create_shortcut(
    WINTC_UNUSED(GSimpleAction* action),
    WINTC_UNUSED(GVariant*      parameter),
    gpointer                    user_data
)
{
    WinTCShViewActions* ctx     = (WinTCShViewActions*) user_data;
    WinTCShViewFS*      view_fs = WINTC_SH_VIEW_FS(ctx->view);

    GError* error        = NULL;
    GFile*  dir          = g_file_new_for_path(view_fs->path);
    GList*  list_targets =
        wintc_sh_view_fs_convert_list_hashes(
            view_fs,
            ctx->targets
        );

    // Same as Windows, the shortcut lands next to its target, named
    // "Shortcut to X", "Shortcut (2) to X" etc. - on Linux it is a symlink
    //
    for (GList* iter = list_targets; iter && !error; iter = iter->next)
    {
        const gchar* target = (gchar*) iter->data;
        gchar*       name   = g_path_get_basename(target);

        for (gint i = 1; ; i++)
        {
            // FIXME: Localise
            //
            gchar* link_name =
                i == 1 ?
                    g_strdup_printf("Shortcut to %s", name) :
                    g_strdup_printf("Shortcut (%d) to %s", i, name);
            GFile* link      = g_file_get_child(dir, link_name);

            gboolean made =
                g_file_make_symbolic_link(link, target, NULL, &error);

            g_object_unref(link);
            g_free(link_name);

            if (
                made ||
                !g_error_matches(error, G_IO_ERROR, G_IO_ERROR_EXISTS)
            )
            {
                break;
            }

            g_clear_error(&error);
        }

        g_free(name);
    }

    if (error)
    {
        wintc_display_error_and_clear(&error, ctx->wnd);
    }

    g_list_free_full(list_targets, (GDestroyNotify) g_free);
    g_object_unref(dir);
}

static void action_transfer(
    GSimpleAction*         action,
    WINTC_UNUSED(GVariant* parameter),
    gpointer               user_data
)
{
    WinTCShViewActions* ctx     = (WinTCShViewActions*) user_data;
    WinTCShViewFS*      view_fs = WINTC_SH_VIEW_FS(ctx->view);
    GtkWindow*          wnd     = ctx->wnd;

    gboolean move =
        g_str_equal(g_action_get_name(G_ACTION(action)), "move-to");

    // Resolve the selection before the modal dialog runs, view updates may
    // replace the action targets in the meantime
    //
    GList* list_targets =
        wintc_sh_view_fs_convert_list_hashes(
            view_fs,
            ctx->targets
        );

    if (!list_targets)
    {
        return;
    }

    // FIXME: Localise
    //
    GtkWidget* dialog =
        gtk_file_chooser_dialog_new(
            move ? "Move Items" : "Copy Items",
            wnd,
            GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER,
            "_Cancel",             GTK_RESPONSE_CANCEL,
            move ? "_Move" : "_Copy", GTK_RESPONSE_ACCEPT,
            NULL
        );

    g_object_ref_sink(dialog);

    gtk_window_set_modal(GTK_WINDOW(dialog), TRUE);
    gtk_window_set_destroy_with_parent(GTK_WINDOW(dialog), TRUE);
    gtk_file_chooser_set_create_folders(GTK_FILE_CHOOSER(dialog), TRUE);
    gtk_file_chooser_set_current_folder(
        GTK_FILE_CHOOSER(dialog),
        view_fs->path
    );
    gtk_dialog_set_default_response(
        GTK_DIALOG(dialog),
        GTK_RESPONSE_ACCEPT
    );

    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT)
    {
        gchar* dest =
            gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));

        if (dest)
        {
            WinTCShFSOperation* op =
                wintc_sh_fs_operation_new(
                    list_targets,
                    dest,
                    move ?
                        WINTC_SH_FS_OPERATION_MOVE :
                        WINTC_SH_FS_OPERATION_COPY
                );

            g_signal_connect(
                op,
                "done",
                G_CALLBACK(on_fs_operation_done),
                NULL
            );

            wintc_sh_fs_operation_do(op, wnd);
        }

        g_free(dest);
    }

    gtk_widget_destroy(dialog);
    g_object_unref(dialog);
    g_list_free_full(list_targets, (GDestroyNotify) g_free);
}

static void on_file_monitor_changed(
    WINTC_UNUSED(GFileMonitor* self),
    GFile*            file,
    WINTC_UNUSED(GFile* other_file),
    GFileMonitorEvent event_type,
    gpointer          user_data
)
{
    WinTCShViewFS* view_fs = WINTC_SH_VIEW_FS(user_data);

    GList*                    data      = NULL;
    gchar*                    file_path = NULL;
    gboolean                  is_dir;
    WinTCShextViewItem*       item;
    WinTCShextViewItemsUpdate update    = { 0 };

    // Hidden files never made it into the view, so ignore them coming and
    // going as well
    //
    gchar*   file_name = g_file_get_basename(file);
    gboolean is_hidden = wintc_sh_view_fs_is_hidden(view_fs, file_name);

    g_free(file_name);

    if (is_hidden)
    {
        return;
    }

    switch (event_type)
    {
        case G_FILE_MONITOR_EVENT_CREATED:
            file_path = g_file_get_path(file);
            is_dir    =
                g_file_query_file_type(file, 0, NULL) == G_FILE_TYPE_DIRECTORY;

            WINTC_LOG_DEBUG("shell: fs monitor - %s created", file_path);

            item = g_new0(WinTCShextViewItem, 1);

            item->display_name = g_file_get_basename(file);
            item->icon_name    = is_dir ?
                                     g_strdup("inode-directory") :
                                     get_file_mime_icon(file);
            item->is_leaf      = !is_dir;
            item->hash         = wintc_sh_view_fs_get_contextual_hash(
                                     view_fs,
                                     file_path
                                 );

            // Did we just make this item?
            //
            if (item->hash == view_fs->next_new_hash)
            {
                item->hint = WINTC_SHEXT_VIEW_ITEM_IS_NEW;
                view_fs->next_new_hash = 0;
            }

            g_hash_table_insert(
                view_fs->fs_map_entries,
                GUINT_TO_POINTER(item->hash),
                item
            );

            // Issue update
            //
            data = g_list_prepend(data, item);

            update.data = data;
            update.done = TRUE;

            _wintc_ishext_view_items_added(
                WINTC_ISHEXT_VIEW(view_fs),
                &update
            );

            break;

        case G_FILE_MONITOR_EVENT_DELETED:
            file_path = g_file_get_path(file);

            WINTC_LOG_DEBUG("shell: fs monitor - %s deleted", file_path);

            // Issue update
            data =
                g_list_prepend(
                    data,
                    GUINT_TO_POINTER(
                        wintc_sh_view_fs_get_contextual_hash(
                            view_fs,
                            file_path
                        )
                    )
                );

            update.data = data;
            update.done = TRUE;

            _wintc_ishext_view_items_removed(
                WINTC_ISHEXT_VIEW(view_fs),
                &update
            );

            break;

        default: break;
    }

    g_list_free(data);
    g_free(file_path);
}

static void on_fs_operation_done(
    WinTCShFSOperation* self,
    gpointer            user_data
)
{
    g_list_foreach((GList*) user_data, (GFunc) wintc_free_cb, NULL);
    g_object_unref(self);
}

static void cb_open_in_shell_window(
    WinTCShextActResult* result,
    gpointer             user_data
)
{
    GError* error = NULL;

    switch (result->result)
    {
        case WINTC_SHEXT_ACT_RESULT_FAILED:
            wintc_display_error_and_clear(
                (GError**) &(result->data),
                GTK_WINDOW(user_data)
            );
            break;

        case WINTC_SHEXT_ACT_RESULT_NAVIGATE:
            if (
                !wintc_ishext_shell_window_navigate(
                    WINTC_ISHEXT_SHELL_WINDOW(user_data),
                    (WinTCShextPathInfo*) result->data,
                    &error
                )
            )
            {
                wintc_display_error_and_clear(
                    &error,
                    GTK_WINDOW(user_data)
                );
            }
            break;

        default: break;
    }
}
