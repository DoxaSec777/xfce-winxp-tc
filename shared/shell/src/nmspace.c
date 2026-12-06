#include <glib.h>
#include <gtk/gtk.h>
#include <wintc/comgtk.h>
#include <wintc/shcommon.h>
#include <wintc/shellext.h>

#include "../public/drvmon.h"
#include "../public/nmspace.h"
#include "../public/vwcpl.h"
#include "../public/vwdesk.h"
#include "../public/vwdrives.h"
#include "../public/vwfs.h"
#include "../public/vwtrash.h"

//
// PRIVATE ENUMS
//
enum
{
    TOPLEVEL_USER_DOCUMENTS
};

//
// FORWARD DECLARATIONS
//
static void cb_activate_item_default(
    WinTCShextHost*       shext_host,
    WinTCIShextView*      view,
    WinTCShextViewItem*   item,
    WinTCShextActCallback callback,
    gpointer              user_data
);

static WinTCIShextView* factory_view_by_guid_cb(
    WinTCShextHost*           shext_host,
    WinTCShextViewAssoc       assoc,
    const gchar*              assoc_str,
    const WinTCShextPathInfo* path_info
);
static WinTCIShextView* factory_view_for_filesystem(
    WinTCShextHost*           shext_host,
    WinTCShextViewAssoc       assoc,
    const gchar*              assoc_str,
    const WinTCShextPathInfo* path_info
);

//
// PUBLIC CONSTANTS
//
const gchar* WINTC_SH_GUID_CATEGORY_DRIVES =
    "4cd9ad86-1950-4412-a511-25d92d085519";
const gchar* WINTC_SH_GUID_CATEGORY_LOCAL_FILES =
    "3e93a6c1-efc5-435f-996f-5e0eb97e92a5";
const gchar* WINTC_SH_GUID_CATEGORY_REMOVABLES =
    "5cb97e0a-00ca-448c-8c89-6e79892ef3bb";
const gchar* WINTC_SH_GUID_CATEGORY_OTHER =
    "a388a67e-bdaf-47bf-844f-c68549ff574b";

//
// STATIC DATA
//
static WinTCShextViewItem S_TOPLEVEL_ITEMS[] = {
    {
        NULL, // Set up at runtime, '<user>'s Documents'
        "folder",
        FALSE,
        0,
        WINTC_SHEXT_VIEW_ITEM_DEFAULT,
        NULL
    }
};

//
// PUBLIC FUNCTIONS
//
gboolean wintc_sh_init_builtin_extensions(
    WinTCShextHost* shext_host
)
{
    // Register toplevels
    //
    WINTC_RETURN_VAL_IF_FAIL(
        wintc_shext_host_register_toplevel_category(
            shext_host,
            WINTC_SH_GUID_CATEGORY_DRIVES,
            "Hard Disk Drives"
        ),
        FALSE
    );
    WINTC_RETURN_VAL_IF_FAIL(
        wintc_shext_host_register_toplevel_category(
            shext_host,
            WINTC_SH_GUID_CATEGORY_LOCAL_FILES,
            "Files Stored on This Computer"
        ),
        FALSE
    );
    WINTC_RETURN_VAL_IF_FAIL(
        wintc_shext_host_register_toplevel_category(
            shext_host,
            WINTC_SH_GUID_CATEGORY_REMOVABLES,
            "Devices with Removable Storage"
        ),
        FALSE
    );
    WINTC_RETURN_VAL_IF_FAIL(
        wintc_shext_host_register_toplevel_category(
            shext_host,
            WINTC_SH_GUID_CATEGORY_OTHER,
            "Other"
        ),
        FALSE
    );

    // XP lists '<user>'s Documents' under Files Stored on This Computer, the
    // equivalent here is the user's home directory
    //
    // Control Panel is left out, XP only shows it in My Computer when the
    // folder option for it is on (off by default)
    //
    WinTCShextViewItem* item_docs = &S_TOPLEVEL_ITEMS[TOPLEVEL_USER_DOCUMENTS];

    if (!(item_docs->priv))
    {
        item_docs->display_name =
            g_strdup_printf(
                "%s's Documents", // FIXME: Localise
                g_get_user_name()
            );
        item_docs->priv =
            g_filename_to_uri(g_get_home_dir(), NULL, NULL);
        item_docs->hash =
            g_str_hash(item_docs->priv);
    }

    WINTC_RETURN_VAL_IF_FAIL(
        wintc_shext_host_add_toplevel_item(
            shext_host,
            WINTC_SH_GUID_CATEGORY_LOCAL_FILES,
            item_docs->priv,
            item_docs,
            (WinTCShextActivateItemFunc) cb_activate_item_default,
            NULL
        ),
        FALSE
    );

    // Trigger drive monitor spawn for this host
    //
    wintc_sh_drive_monitor_get(shext_host);

    // Register views
    //
    WINTC_RETURN_VAL_IF_FAIL(
        wintc_shext_host_register_view(
            shext_host,
            WINTC_SH_GUID_CPL,
            factory_view_by_guid_cb
        ),
        FALSE
    );
    WINTC_RETURN_VAL_IF_FAIL(
        wintc_shext_host_register_view(
            shext_host,
            WINTC_SH_GUID_DESKTOP,
            factory_view_by_guid_cb
        ),
        FALSE
    );
    WINTC_RETURN_VAL_IF_FAIL(
        wintc_shext_host_register_view(
            shext_host,
            WINTC_SH_GUID_DRIVES,
            factory_view_by_guid_cb
        ),
        FALSE
    );
    WINTC_RETURN_VAL_IF_FAIL(
        wintc_shext_host_register_view(
            shext_host,
            WINTC_SH_GUID_RECYCLEBIN,
            factory_view_by_guid_cb
        ),
        FALSE
    );
    WINTC_RETURN_VAL_IF_FAIL(
        wintc_shext_host_use_view_for_mime(
            shext_host,
            "x-scheme-handler/file",
            factory_view_for_filesystem
        ),
        FALSE
    );

    return TRUE;
}

void wintc_sh_init_namespace_tree(
    WINTC_UNUSED(GtkTreeModel*   tree_model),
    WINTC_UNUSED(WinTCShextHost* shext_host)
)
{
    g_critical("%s Not Implemented", __func__);
}


//
// CALLBACKS
//
static void cb_activate_item_default(
    WINTC_UNUSED(WinTCShextHost* shext_host),
    WinTCIShextView*      view,
    WinTCShextViewItem*   item,
    WinTCShextActCallback callback,
    gpointer              user_data
)
{
    WinTCShextPathInfo*  path_info = g_new0(WinTCShextPathInfo, 1);
    WinTCShextActResult* result    = g_new0(WinTCShextActResult, 1);

    path_info->base_path = g_strdup(item->priv);

    result->view   = view;
    result->result = WINTC_SHEXT_ACT_RESULT_NAVIGATE;
    result->data   = path_info;

    if (callback)
    {
        callback(result, user_data);
    }

    wintc_shext_act_result_free(result);
}

static WinTCIShextView* factory_view_by_guid_cb(
    WinTCShextHost*           shext_host,
    WINTC_UNUSED(WinTCShextViewAssoc assoc),
    const gchar*              assoc_str,
    const WinTCShextPathInfo* path_info
)
{
    WINTC_LOG_DEBUG("shell: create new shell view for %s", assoc_str);

    WinTCShPlace place = wintc_sh_get_place_from_guid(assoc_str);

    switch (place)
    {
        case WINTC_SH_PLACE_CONTROLPANEL:
            return wintc_sh_view_cpl_new();

        case WINTC_SH_PLACE_DESKTOP:
            // If there is an extended path, then forward onto the FS view
            //
            if (path_info->extended_path)
            {
                return wintc_sh_view_fs_new(shext_host, path_info);
            }

            return wintc_sh_view_desktop_new(shext_host);

        case WINTC_SH_PLACE_DRIVES:
            return wintc_sh_view_drives_new(shext_host);

        case WINTC_SH_PLACE_RECYCLEBIN:
            return wintc_sh_view_trash_new();

        default:
            g_critical("shell: no view for GUID %s", assoc_str);
            return NULL;
    }
}

static WinTCIShextView* factory_view_for_filesystem(
    WinTCShextHost* shext_host,
    WINTC_UNUSED(WinTCShextViewAssoc assoc),
    WINTC_UNUSED(const gchar*        assoc_str),
    const WinTCShextPathInfo* path_info
)
{
    WINTC_LOG_DEBUG(
        "shell: create new fs view for %s",
        path_info->base_path
    );

    return wintc_sh_view_fs_new(shext_host, path_info);
}
