#include <gio/gunixmounts.h>
#include <glib.h>
#include <stdlib.h>
#include <string.h>
#include <wintc/comgtk.h>
#include <wintc/shellext.h>

#include "../public/drvmon.h"
#include "../public/nmspace.h"

//
// PRIVATE ENUMS
//
enum
{
    PROP_NULL,
    PROP_SHEXT_HOST,
    N_PROPERTIES
};

enum
{
    WINTC_SH_DRIVE_TYPE_UNKNOWN,
    WINTC_SH_DRIVE_TYPE_FIXED,
    WINTC_SH_DRIVE_TYPE_REMOVABLE,
    WINTC_SH_DRIVE_TYPE_MEDIA_CONTAINER
};

//
// PRIVATE STRUCTURES
//
typedef struct _WinTCShellDrive
{
    WinTCShDriveMonitor* drvmon;

    GDrive*         drive;
    const gchar*    guid_category;
    gint            drive_type;
    gboolean        suppress;
} WinTCShellDrive;

typedef struct _WinTCShPendingMount
{
    WinTCShDriveMonitor* drvmon;

    WinTCIShextView*      view;
    WinTCShextActCallback callback;
    gpointer              user_data;

    GMountOperation* mount_op;
} WinTCShPendingMount;

//
// FORWARD DECLARATIONS
//
static void wintc_sh_drive_monitor_constructed(
    GObject* object
);
static void wintc_sh_drive_monitor_dispose(
    GObject* object
);
static void wintc_sh_drive_monitor_set_property(
    GObject*      object,
    guint         prop_id,
    const GValue* value,
    GParamSpec*   pspec
);

static void wintc_sh_drive_monitor_add_drive(
    WinTCShDriveMonitor* drvmon,
    GDrive*              drive
);
static void wintc_sh_drive_monitor_add_icon(
    WinTCShDriveMonitor*       drvmon,
    const gchar*               obj_path,
    const gchar*               guid_category,
    gchar*                     display_name,
    gchar*                     icon_name,
    gpointer                   priv,
    WinTCShextActivateItemFunc activate_cb
);
static void wintc_sh_drive_monitor_add_mount(
    WinTCShDriveMonitor* drvmon,
    GMount*              mount
);
static void wintc_sh_drive_monitor_add_volume(
    WinTCShDriveMonitor* drvmon,
    GVolume*             volume
);

static void wintc_sh_drive_monitor_get_drive_info(
    WinTCShDriveMonitor* drvmon,
    GDrive*              drive,
    GIcon**              icon,
    gchar**              display_name
);
static WinTCShellDrive* wintc_sh_drive_monitor_get_shell_drive(
    WinTCShDriveMonitor* drvmon,
    GObject*             volume_or_mount
);
static WinTCShellDrive* wintc_sh_drive_monitor_find_shell_drive_by_device(
    WinTCShDriveMonitor* drvmon,
    const gchar*         dev_path
);

static void wintc_sh_drive_monitor_register_drive_icon(
    WinTCShDriveMonitor* drvmon,
    WinTCShellDrive*     sh_drive
);

static gchar* wintc_sh_drive_monitor_format_name(
    const gchar* label,
    const gchar* type_name,
    const gchar* dev_path
);
static GIcon* wintc_sh_drive_monitor_get_type_icon(
    GDrive* drive
);
static const gchar* wintc_sh_drive_monitor_get_type_name(
    GDrive* drive
);
static gchar* wintc_sh_drive_monitor_get_volume_name(
    GVolume*         volume,
    WinTCShellDrive* sh_drive
);
static gchar* wintc_sh_drive_monitor_lookup_label(
    const gchar* dev_path
);

static void wintc_sh_drive_monitor_remove_drive(
    WinTCShDriveMonitor* drvmon,
    GDrive*              drive
);
static void wintc_sh_drive_monitor_remove_icon(
    WinTCShDriveMonitor* drvmon,
    const gchar*         obj_path,
    const gchar*         guid_category
);
static void wintc_sh_drive_monitor_remove_mount(
    WinTCShDriveMonitor* drvmon,
    GMount*              mount
);
static void wintc_sh_drive_monitor_remove_volume(
    WinTCShDriveMonitor* drvmon,
    GVolume*             volume
);

static void clear_view_item(
    WinTCShextViewItem* item
);

static void cb_async_drive_poll(
    GObject*      source_object,
    GAsyncResult* res,
    gpointer      user_data
);
static void cb_async_volume_mount(
    GObject*      source_object,
    GAsyncResult* res,
    gpointer      user_data
);

static void cb_shext_activate_item_default(
    WinTCShextHost*       shext_host,
    WinTCIShextView*      view,
    WinTCShextViewItem*   item,
    WinTCShextActCallback callback,
    gpointer              user_data
);
static void cb_shext_activate_item_drive(
    WinTCShextHost*       shext_host,
    WinTCIShextView*      view,
    WinTCShextViewItem*   item,
    WinTCShextActCallback callback,
    gpointer              user_data
);
static void cb_shext_activate_item_mount(
    WinTCShextHost*       shext_host,
    WinTCIShextView*      view,
    WinTCShextViewItem*   item,
    WinTCShextActCallback callback,
    gpointer              user_data
);
static void cb_shext_activate_item_volume(
    WinTCShextHost*       shext_host,
    WinTCIShextView*      view,
    WinTCShextViewItem*   item,
    WinTCShextActCallback callback,
    gpointer              user_data
);

static void on_volume_monitor_drive_changed(
    GVolumeMonitor* self,
    GDrive*         drive,
    gpointer        user_data
);
static void on_volume_monitor_drive_connected(
    GVolumeMonitor* self,
    GDrive*         drive,
    gpointer        user_data
);
static void on_volume_monitor_drive_disconnected(
    GVolumeMonitor* self,
    GDrive*         drive,
    gpointer        user_data
);
static void on_volume_monitor_mount_added(
    GVolumeMonitor* self,
    GMount*         mount,
    gpointer        user_data
);
static void on_volume_monitor_mount_removed(
    GVolumeMonitor* self,
    GMount*         mount,
    gpointer        user_data
);
static void on_volume_monitor_volume_added(
    GVolumeMonitor* self,
    GVolume*        volume,
    gpointer        user_data
);
static void on_volume_monitor_volume_removed(
    GVolumeMonitor* self,
    GVolume*        volume,
    gpointer        user_data
);

//
// STATIC DATA
//
static const gchar* S_TYPE_CD        = "CD Drive";
static const gchar* S_TYPE_CD_RW     = "CD-RW Drive";
static const gchar* S_TYPE_DVD       = "DVD Drive";
static const gchar* S_TYPE_DVD_RW    = "DVD-RW Drive";
static const gchar* S_TYPE_LOCAL     = "Local Disk";
static const gchar* S_TYPE_REMOVABLE = "Removable Disk";

static GHashTable* S_MAP_SHEXT_HOST_TO_DRVMON   = NULL;
static GQuark      S_QUARK_DRVMON_SH_DRIVE = 0;
static GQuark      S_QUARK_DRVMON_VOLUME_UUID   = 0;

static GParamSpec* wintc_sh_drive_monitor_properties[N_PROPERTIES] = { 0 };

//
// GLIB OOP/CLASS INSTANCE DEFINITIONS
//
struct _WinTCShDriveMonitorClass
{
    GObjectClass __parent__;
};

struct _WinTCShDriveMonitor
{
    GObject __parent__;

    // State
    //
    WinTCShextHost* shext_host;

    GHashTable* map_drive_to_sh_drive;
    GHashTable* map_id_to_icon;
};

//
// GLIB TYPE DEFINITIONS & CTORS
//
G_DEFINE_TYPE(
    WinTCShDriveMonitor,
    wintc_sh_drive_monitor,
    G_TYPE_OBJECT
)

static void wintc_sh_drive_monitor_class_init(
    WinTCShDriveMonitorClass* klass
)
{
    GObjectClass* object_class = G_OBJECT_CLASS(klass);

    object_class->constructed  = wintc_sh_drive_monitor_constructed;
    object_class->dispose      = wintc_sh_drive_monitor_dispose;
    object_class->set_property = wintc_sh_drive_monitor_set_property;

    wintc_sh_drive_monitor_properties[PROP_SHEXT_HOST] =
        g_param_spec_object(
            "shext-host",
            "ShextHost",
            "The shell extension host.",
            WINTC_TYPE_SHEXT_HOST,
            G_PARAM_WRITABLE | G_PARAM_CONSTRUCT_ONLY
        );

    g_object_class_install_properties(
        object_class,
        N_PROPERTIES,
        wintc_sh_drive_monitor_properties
    );

    // Set up our quark(s)
    //
    S_QUARK_DRVMON_SH_DRIVE =
        g_quark_from_static_string("drvmon-drive-mapping");
    S_QUARK_DRVMON_VOLUME_UUID =
        g_quark_from_static_string("drvmon-volume-uuid");
}

static void wintc_sh_drive_monitor_init(
    WinTCShDriveMonitor* self
)
{
    self->map_drive_to_sh_drive =
        g_hash_table_new_full(
            g_direct_hash,
            g_direct_equal,
            NULL,
            (GDestroyNotify) g_rc_box_release
        );
    self->map_id_to_icon =
        g_hash_table_new_full(
            g_str_hash,
            g_str_equal,
            g_free,
            (GDestroyNotify) clear_view_item
        );
}

//
// CLASS VIRTUAL METHODS
//
static void wintc_sh_drive_monitor_constructed(
    GObject* object
)
{
    WinTCShDriveMonitor* drvmon = WINTC_SH_DRIVE_MONITOR(object);

    GList* drives      = NULL;
    GList* mounts      = NULL;
    GList* volumes     = NULL;

    // Grab volume monitor
    //
    static GVolumeMonitor* s_monitor = NULL;

    if (!s_monitor)
    {
        s_monitor = g_volume_monitor_get();
    }

    // Always insert the root / because the volume monitor hides it
    //
    GIcon* root_icon;
    gchar* root_name;

    wintc_sh_drive_monitor_get_drive_info(
        drvmon,
        NULL,
        &root_icon,
        &root_name
    );

    wintc_sh_drive_monitor_add_icon(
        drvmon,
        "/",
        WINTC_SH_GUID_CATEGORY_DRIVES,
        g_steal_pointer(&root_name),
        wintc_icon_get_available_name(root_icon),
        "file:///",
        (WinTCShextActivateItemFunc) cb_shext_activate_item_default
    );

    g_object_unref(root_icon);

    // Enum drives
    //
    drives = g_volume_monitor_get_connected_drives(s_monitor);

    for (GList* iter = drives; iter; iter = iter->next)
    {
        wintc_sh_drive_monitor_add_drive(drvmon, G_DRIVE(iter->data));
    }

    // No drives? Possibly GVFS isn't installed
    //
    if (!drives)
    {
        WINTC_LOG_DEBUG(
            "shell: drvmon: no drives found, GVFS may not be installed"
        );

        goto cleanup;
    }

    // Enum volumes
    //
    volumes = g_volume_monitor_get_volumes(s_monitor);

    for (GList* iter = volumes; iter; iter = iter->next)
    {
        wintc_sh_drive_monitor_add_volume(drvmon, G_VOLUME(iter->data));
    }

    // Enum mounts
    //
    mounts = g_volume_monitor_get_mounts(s_monitor);

    for (GList* iter = mounts; iter; iter = iter->next)
    {
        wintc_sh_drive_monitor_add_mount(drvmon, G_MOUNT(iter->data));
    }

    // Locate the mount for / because the volume monitor hides it from us so
    // we can suppress these drives from showing up
    //
    // NOTE: This must be the active mount entry and NOT the mount point from
    //       fstab - the latter may refer to the device as UUID=... or
    //       LABEL=..., which will never match a drive's device path
    //
    GUnixMountEntry* mount_root = g_unix_mount_entry_at("/", NULL);

    if (mount_root)
    {
        const gchar* dev_path = g_unix_mount_entry_get_device_path(mount_root);
        const gchar* fs_type  = g_unix_mount_entry_get_fs_type(mount_root);

        if (g_strcmp0(fs_type, "zfs") == 0) // ZFS - must find disks in the pool
        {
            static gchar* s_zpool_argv[] = {
                "",
                "list",
                "-PHv",
                "-o",
                "name",
                "",
                NULL
            };

            gchar* zfs_bin  = g_find_program_in_path("zpool");
            gchar* zfs_pool = wintc_strdup_delimited(dev_path, "/", 0);
            gchar* zfs_stat = NULL;

            s_zpool_argv[0] = zfs_bin;
            s_zpool_argv[5] = zfs_pool;

            if (
                g_spawn_sync(
                    NULL,
                    s_zpool_argv,
                    NULL,
                    G_SPAWN_STDERR_TO_DEV_NULL,
                    NULL,
                    NULL,
                    &zfs_stat,
                    NULL,
                    NULL,
                    NULL
                )
            )
            {
                // Locate devices
                //
                gchar** lines = g_strsplit(zfs_stat, "\n", -1);

                for (gint i = 0; lines[i]; i++)
                {
                    const gchar* line = lines[i];
                    const gchar* zpool_dev;

                    if (line[0] != '\t')
                    {
                        continue;
                    }

                    zpool_dev = strstr(line, "/dev/");

                    // Locate and suppress drive
                    //
                    WinTCShellDrive* sh_drive =
                        wintc_sh_drive_monitor_find_shell_drive_by_device(
                            drvmon,
                            zpool_dev
                        );

                    if (sh_drive)
                    {
                        WINTC_LOG_DEBUG(
                            "shell: drvmon: (zfs) suppressing %s",
                            zpool_dev
                        );

                        sh_drive->suppress = TRUE;

                        wintc_sh_drive_monitor_remove_drive(
                            drvmon,
                            sh_drive->drive
                        );
                    }
                }

                g_strfreev(lines);
            }

            g_free(zfs_bin);
            g_free(zfs_pool);
            g_free(zfs_stat);
        }
        else // Default, assume we can find the device path exactly
        {
            WinTCShellDrive* sh_drive =
                wintc_sh_drive_monitor_find_shell_drive_by_device(
                    drvmon,
                    dev_path
                );

            if (sh_drive)
            {
                WINTC_LOG_DEBUG(
                    "shell: drvmon: suppressing %s",
                    dev_path
                );

                sh_drive->suppress = TRUE;

                wintc_sh_drive_monitor_remove_drive(
                    drvmon,
                    sh_drive->drive
                );
            }
        }

        g_unix_mount_entry_free(mount_root);
    }

    // Connect monitor signals
    //
    g_signal_connect_object(
        s_monitor,
        "drive-changed",
        G_CALLBACK(on_volume_monitor_drive_changed),
        drvmon,
        G_CONNECT_DEFAULT
    );
    g_signal_connect(
        s_monitor,
        "drive-connected",
        G_CALLBACK(on_volume_monitor_drive_connected),
        drvmon
    );
    g_signal_connect(
        s_monitor,
        "drive-disconnected",
        G_CALLBACK(on_volume_monitor_drive_disconnected),
        drvmon
    );
    g_signal_connect(
        s_monitor,
        "mount-added",
        G_CALLBACK(on_volume_monitor_mount_added),
        drvmon
    );
    g_signal_connect(
        s_monitor,
        "mount-removed",
        G_CALLBACK(on_volume_monitor_mount_removed),
        drvmon
    );
    g_signal_connect(
        s_monitor,
        "volume-added",
        G_CALLBACK(on_volume_monitor_volume_added),
        drvmon
    );
    g_signal_connect(
        s_monitor,
        "volume-removed",
        G_CALLBACK(on_volume_monitor_volume_removed),
        drvmon
    );

cleanup:
    g_list_free_full(drives,      (GDestroyNotify) g_object_unref);
    g_list_free_full(mounts,      (GDestroyNotify) g_object_unref);
    g_list_free_full(volumes,     (GDestroyNotify) g_object_unref);
}

static void wintc_sh_drive_monitor_dispose(
    GObject* object
)
{
    WinTCShDriveMonitor* drvmon = WINTC_SH_DRIVE_MONITOR(object);

    g_hash_table_unref(drvmon->map_id_to_icon);

    (G_OBJECT_CLASS(wintc_sh_drive_monitor_parent_class))->dispose(object);
}

static void wintc_sh_drive_monitor_set_property(
    GObject*      object,
    guint         prop_id,
    const GValue* value,
    GParamSpec*   pspec
)
{
    WinTCShDriveMonitor* drvmon = WINTC_SH_DRIVE_MONITOR(object);

    switch (prop_id)
    {
        case PROP_SHEXT_HOST:
            //
            // FIXME: Take out weak ref here
            //
            drvmon->shext_host = g_value_get_object(value);
            break;

        default:
            G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
            break;
    }
}

//
// PUBLIC FUNCTIONS
//
WinTCShDriveMonitor* wintc_sh_drive_monitor_get(
    WinTCShextHost* shext_host
)
{
    // Init global map if necessary
    //
    if (!S_MAP_SHEXT_HOST_TO_DRVMON)
    {
        S_MAP_SHEXT_HOST_TO_DRVMON =
            g_hash_table_new(g_direct_hash, g_direct_equal);
    }

    // Look up existing drive monitor
    //
    WinTCShDriveMonitor* drvmon =
        g_hash_table_lookup(S_MAP_SHEXT_HOST_TO_DRVMON, shext_host);

    if (drvmon)
    {
        return drvmon;
    }

    // Need a new one
    //
    drvmon =
        g_object_new(
            WINTC_TYPE_SH_DRIVE_MONITOR,
            "shext-host", shext_host,
            NULL
        );

    g_hash_table_insert(
        S_MAP_SHEXT_HOST_TO_DRVMON,
        shext_host,
        drvmon
    );

    return drvmon;
}

gchar* wintc_sh_drive_monitor_get_fs_name(
    const gchar* uri
)
{
    // Map the kernel's file system names onto what XP would call them
    //
    static const gchar* s_fs_names[] = {
        "vfat",    "FAT32",
        "msdos",   "FAT",
        "exfat",   "exFAT",
        "ntfs",    "NTFS",
        "ntfs3",   "NTFS",
        "iso9660", "CDFS",
        "udf",     "UDF"
    };

    gchar* path = g_filename_from_uri(uri, NULL, NULL);

    if (!path)
    {
        return NULL;
    }

    GUnixMountEntry* mount_entry = g_unix_mount_entry_at(path, NULL);
    gchar*           fs_name     = NULL;

    g_free(path);

    if (!mount_entry)
    {
        return NULL;
    }

    const gchar* fs_type = g_unix_mount_entry_get_fs_type(mount_entry);

    for (guint i = 0; i < G_N_ELEMENTS(s_fs_names); i += 2)
    {
        if (g_strcmp0(fs_type, s_fs_names[i]) == 0)
        {
            fs_name = g_strdup(s_fs_names[i + 1]);
            break;
        }
    }

    if (!fs_name)
    {
        fs_name = g_strdup(fs_type);
    }

    g_unix_mount_entry_free(mount_entry);

    return fs_name;
}

gboolean wintc_sh_drive_monitor_get_item_details(
    WinTCShDriveMonitor* drvmon,
    guint                item_hash,
    gchar**              uri,
    const gchar**        type_name
)
{
    static const gchar* s_type_network = "Network Drive";

    GHashTableIter      iter;
    const gchar*        obj_path = NULL;
    WinTCShextViewItem* item     = NULL;

    g_hash_table_iter_init(&iter, drvmon->map_id_to_icon);

    while (
        g_hash_table_iter_next(
            &iter,
            (gpointer*) &obj_path,
            (gpointer*) &item
        )
    )
    {
        if (item->hash == item_hash)
        {
            break;
        }

        item = NULL;
    }

    if (!item)
    {
        return FALSE;
    }

    // Work out what the item is - the system root is the only icon whose
    // private data isn't a GIO object (it's the URI)
    //
    GDrive*      drive    = NULL;
    const gchar* type_tmp = NULL;
    gchar*       uri_tmp  = NULL;

    if (g_strcmp0(obj_path, "/") == 0)
    {
        type_tmp = S_TYPE_LOCAL;
        uri_tmp  = g_strdup("file:///");
    }
    else if (G_IS_MOUNT(item->priv))
    {
        GFile* root = g_mount_get_root(G_MOUNT(item->priv));

        drive    = g_mount_get_drive(G_MOUNT(item->priv));
        type_tmp = g_file_is_native(root) ? S_TYPE_LOCAL : s_type_network;
        uri_tmp  = g_file_get_uri(root);

        g_object_unref(root);
    }
    else if (G_IS_VOLUME(item->priv))
    {
        drive = g_volume_get_drive(G_VOLUME(item->priv));
    }
    else if (G_IS_DRIVE(item->priv))
    {
        drive = G_DRIVE(g_object_ref(item->priv));
    }

    if (drive)
    {
        WinTCShellDrive* sh_drive =
            g_hash_table_lookup(
                drvmon->map_drive_to_sh_drive,
                drive
            );

        if (sh_drive)
        {
            type_tmp = wintc_sh_drive_monitor_get_type_name(sh_drive->drive);
        }

        g_object_unref(drive);
    }

    WINTC_SAFE_REF_SET(type_name, type_tmp);

    if (uri)
    {
        *uri = g_steal_pointer(&uri_tmp);
    }

    g_free(uri_tmp);

    return TRUE;
}

gboolean wintc_sh_drive_monitor_get_path_mount_info(
    WinTCShDriveMonitor* drvmon,
    const gchar*         path,
    GIcon**              icon,
    gchar**              display_name
)
{
    GList*          list_mounts    = NULL;
    GVolumeMonitor* monitor        = g_volume_monitor_get();
    gboolean        ret            = FALSE;

    GIcon* icon_tmp = NULL;
    gchar* name_tmp = NULL;

    // Basic check for system root
    //
    if (g_strcmp0(path, "/") == 0)
    {
        wintc_sh_drive_monitor_get_drive_info(
            drvmon,
            NULL,
            &icon_tmp,
            &name_tmp
        );

        ret = TRUE;
        goto cleanup;
    }

    // Check the mounts
    //
    list_mounts = g_volume_monitor_get_mounts(monitor);

    for (GList* iter = list_mounts; iter; iter = iter->next)
    {
        GMount* mount = (GMount*) iter->data;
        GFile*  file  = g_mount_get_root(mount);

        if (g_strcmp0(g_file_peek_path(file), path) == 0)
        {
            icon_tmp = g_mount_get_icon(mount);
            name_tmp = g_mount_get_name(mount);
            ret = TRUE;
        }

        g_object_unref(file);

        if (ret)
        {
            goto cleanup;
        }
    }

cleanup:
    g_list_free_full(list_mounts, (GDestroyNotify) g_object_unref);
    g_object_unref(monitor);

    WINTC_SAFE_REF_SET(icon,         g_steal_pointer(&icon_tmp));
    WINTC_SAFE_REF_SET(display_name, g_steal_pointer(&name_tmp));

    g_clear_object(&icon_tmp);
    g_free(name_tmp);

    return ret;
}

//
// PRIVATE FUNCTIONS
//
static void wintc_sh_drive_monitor_add_drive(
    WinTCShDriveMonitor* drvmon,
    GDrive*              drive
)
{
    WinTCShellDrive* sh_drive = g_rc_box_new(WinTCShellDrive);

    sh_drive->drvmon   = drvmon;
    sh_drive->drive    = drive;
    sh_drive->suppress = FALSE;

    wintc_sh_drive_monitor_register_drive_icon(drvmon, sh_drive);

    // Map drive now
    //
    g_hash_table_insert(
        drvmon->map_drive_to_sh_drive,
        drive,
        sh_drive
    );
}

static void wintc_sh_drive_monitor_add_icon(
    WinTCShDriveMonitor*       drvmon,
    const gchar*               obj_path,
    const gchar*               guid_category,
    gchar*                     display_name,
    gchar*                     icon_name,
    gpointer                   priv,
    WinTCShextActivateItemFunc activate_cb
)
{
    GError* error = NULL;

    if (!obj_path)
    {
        g_critical("shell: drvmon: no obj path for %s", display_name);
        return;
    }

    WinTCShextViewItem* item = g_new(WinTCShextViewItem, 1);

    item->display_name = display_name;
    item->icon_name    = icon_name;
    item->is_leaf      = FALSE;
    item->hash         = g_str_hash(obj_path);
    item->hint         = 0;
    item->priv         = priv;

    if (
        wintc_shext_host_add_toplevel_item(
            drvmon->shext_host,
            guid_category,
            obj_path,
            item,
            activate_cb,
            &error
        )
    )
    {
        g_hash_table_insert(
            drvmon->map_id_to_icon,
            g_strdup(obj_path),
            item
        );
    }
    else
    {

        if (
            g_error_matches(
                error,
                WINTC_SHEXT_ERROR,
                WINTC_SHEXT_ERROR_HOST_TOPLEVEL_EXISTS
            )
        )
        {
            g_clear_error(&error);

            // Sometimes GVFS creates a dummy item then the real item with the
            // exact same path afterwards
            //
            // We should just replace the existing item in that case
            //
            wintc_shext_host_remove_toplevel_item(
                drvmon->shext_host,
                guid_category,
                obj_path
            );

            if (
                wintc_shext_host_add_toplevel_item(
                    drvmon->shext_host,
                    guid_category,
                    obj_path,
                    item,
                    activate_cb,
                    &error
                )
            )
            {
                return; // Success! No need to clean up
            }
        }

        clear_view_item(item);
        wintc_display_error_and_clear(&error, NULL);
    }
}

static void wintc_sh_drive_monitor_add_mount(
    WinTCShDriveMonitor* drvmon,
    GMount*              mount
)
{
    const gchar* guid_category = WINTC_SH_GUID_CATEGORY_OTHER;

    gchar*   mount_name = NULL;
    gchar*   obj_path;
    GVolume* volume     = g_mount_get_volume(mount);

    // Look up owner shell drive
    //
    WinTCShellDrive* sh_drive =
        wintc_sh_drive_monitor_get_shell_drive(drvmon, G_OBJECT(mount));

    if (sh_drive)
    {
        guid_category = sh_drive->guid_category;
    }

    // If this mount has a volume we must deal with it
    //
    if (volume)
    {
        // Map the UUID in case the volume disappears from us
        //
        g_object_set_qdata_full(
            G_OBJECT(mount),
            S_QUARK_DRVMON_VOLUME_UUID,
            g_volume_get_uuid(volume),
            (GDestroyNotify) g_free
        );

        // Remove any volume icon if there is one
        //
        obj_path =
            g_volume_get_identifier(
                volume,
                G_DRIVE_IDENTIFIER_KIND_UNIX_DEVICE
            );

        wintc_sh_drive_monitor_remove_icon(
            drvmon,
            obj_path,
            guid_category
        );

        // Mounted volumes on a known drive are named like the volume itself,
        // rather than after the mount point
        //
        if (sh_drive)
        {
            mount_name =
                wintc_sh_drive_monitor_get_volume_name(volume, sh_drive);
        }

        g_free(obj_path);
        g_object_unref(volume);
    }

    if (!mount_name)
    {
        mount_name = g_mount_get_name(mount);
    }

    // Install mount icon
    //
    GFile* file = g_mount_get_default_location(mount);
    GIcon* icon =
        sh_drive ?
            wintc_sh_drive_monitor_get_type_icon(sh_drive->drive) :
            g_mount_get_icon(mount);

    obj_path =
        g_file_peek_path(file) ?
            g_file_get_path(file) : g_file_get_uri(file);

    wintc_sh_drive_monitor_add_icon(
        drvmon,
        obj_path,
        guid_category,
        g_steal_pointer(&mount_name),
        wintc_icon_get_available_name(icon),
        mount,
        (WinTCShextActivateItemFunc) cb_shext_activate_item_mount
    );

    g_free(obj_path);
    g_object_unref(file);
    g_object_unref(icon);
}

static void wintc_sh_drive_monitor_add_volume(
    WinTCShDriveMonitor* drvmon,
    GVolume*             volume
)
{
    const gchar* guid_category = WINTC_SH_GUID_CATEGORY_OTHER;

    gchar* obj_path = NULL;

    // If the volume is associated with a drive, we must try to remove any
    // parent drive icon and associate it with the same GUID
    //
    WinTCShellDrive* sh_drive =
        wintc_sh_drive_monitor_get_shell_drive(drvmon, G_OBJECT(volume));

    if (sh_drive)
    {
        guid_category = sh_drive->guid_category;

        obj_path =
            g_drive_get_identifier(
                sh_drive->drive,
                G_DRIVE_IDENTIFIER_KIND_UNIX_DEVICE
            );

        wintc_sh_drive_monitor_remove_icon(
            drvmon,
            obj_path,
            guid_category
        );

        g_free(obj_path);
    }

    // Install placeholder volume icon
    //
    GIcon* icon =
        sh_drive ?
            wintc_sh_drive_monitor_get_type_icon(sh_drive->drive) :
            g_volume_get_icon(volume);

    obj_path =
        g_volume_get_identifier(
            volume,
            G_DRIVE_IDENTIFIER_KIND_UNIX_DEVICE
        );

    wintc_sh_drive_monitor_add_icon(
        drvmon,
        obj_path,
        guid_category,
        wintc_sh_drive_monitor_get_volume_name(volume, sh_drive),
        wintc_icon_get_available_name(icon),
        volume,
        (WinTCShextActivateItemFunc) cb_shext_activate_item_volume
    );

    g_free(obj_path);
    g_object_unref(icon);
}

static gchar* wintc_sh_drive_monitor_format_name(
    const gchar* label,
    const gchar* type_name,
    const gchar* dev_path
)
{
    // XP shows '<label or type> (<drive letter>)', the device node stands in
    // for the drive letter here
    //
    const gchar* name = label && *label ? label : type_name;

    if (!dev_path || !*dev_path)
    {
        return g_strdup(name);
    }

    return g_strdup_printf("%s (%s)", name, dev_path);
}

static void wintc_sh_drive_monitor_get_drive_info(
    WINTC_UNUSED(WinTCShDriveMonitor* drvmon),
    GDrive* drive,
    GIcon** icon,
    gchar** display_name
)
{
    GIcon* icon_tmp;
    gchar* name_tmp;

    if (drive)
    {
        gchar* ident =
            g_drive_get_identifier(
                drive,
                G_DRIVE_IDENTIFIER_KIND_UNIX_DEVICE
            );

        icon_tmp = wintc_sh_drive_monitor_get_type_icon(drive);
        name_tmp =
            wintc_sh_drive_monitor_format_name(
                NULL,
                wintc_sh_drive_monitor_get_type_name(drive),
                ident
            );

        g_free(ident);
    }
    else // For /
    {
        // Name / after the device it lives on, like the other disks
        //
        GUnixMountEntry* mount_root = g_unix_mount_entry_at("/", NULL);
        const gchar*     dev_path   = NULL;
        gchar*           label      = NULL;

        if (mount_root)
        {
            dev_path = g_unix_mount_entry_get_device_path(mount_root);
        }

        if (dev_path && g_str_has_prefix(dev_path, "/dev/"))
        {
            label = wintc_sh_drive_monitor_lookup_label(dev_path);
        }
        else
        {
            dev_path = "/"; // eg. ZFS, where the device is a dataset
        }

        icon_tmp = g_themed_icon_new("drive-harddisk");
        name_tmp =
            wintc_sh_drive_monitor_format_name(
                label,
                S_TYPE_LOCAL,
                dev_path
            );

        g_free(label);

        if (mount_root)
        {
            g_unix_mount_entry_free(mount_root);
        }
    }

    WINTC_SAFE_REF_SET(icon,         g_steal_pointer(&icon_tmp));
    WINTC_SAFE_REF_SET(display_name, g_steal_pointer(&name_tmp));

    g_clear_object(&icon_tmp);
    g_free(name_tmp);
}

static GIcon* wintc_sh_drive_monitor_get_type_icon(
    GDrive* drive
)
{
    // XP uses one icon per drive type, whatever bus the disk hangs off and
    // whether it is mounted or not - GIO's icons vary on both
    //
    const gchar* type_name = wintc_sh_drive_monitor_get_type_name(drive);

    if (type_name == S_TYPE_LOCAL)
    {
        return g_themed_icon_new("drive-harddisk");
    }

    if (type_name == S_TYPE_REMOVABLE)
    {
        return g_themed_icon_new("drive-removable-media");
    }

    return g_themed_icon_new("drive-optical");
}

static const gchar* wintc_sh_drive_monitor_get_type_name(
    GDrive* drive
)
{
    if (!drive)
    {
        return S_TYPE_LOCAL;
    }

    if (g_drive_is_media_removable(drive))
    {
        // Optical drives get XP's names, worked out from the model name
        //
        gchar*   ident   = g_drive_get_identifier(
                               drive,
                               G_DRIVE_IDENTIFIER_KIND_UNIX_DEVICE
                           );
        gboolean optical =
            ident &&
            (
                g_str_has_prefix(ident, "/dev/sr")  ||
                g_str_has_prefix(ident, "/dev/scd") ||
                g_str_has_prefix(ident, "/dev/cd")
            );

        g_free(ident);

        if (optical)
        {
            gchar* name   = g_drive_get_name(drive);
            gchar* name_u = g_ascii_strup(name ? name : "", -1);

            gboolean is_dvd = strstr(name_u, "DVD") != NULL;
            gboolean is_rw  = strstr(name_u, "RW")  != NULL;

            g_free(name);
            g_free(name_u);

            if (is_dvd)
            {
                return is_rw ? S_TYPE_DVD_RW : S_TYPE_DVD;
            }

            return is_rw ? S_TYPE_CD_RW : S_TYPE_CD;
        }

        return S_TYPE_REMOVABLE;
    }

    if (g_drive_is_removable(drive))
    {
        return S_TYPE_REMOVABLE;
    }

    return S_TYPE_LOCAL;
}

static gchar* wintc_sh_drive_monitor_get_volume_name(
    GVolume*         volume,
    WinTCShellDrive* sh_drive
)
{
    gchar* dev_path =
        g_volume_get_identifier(
            volume,
            G_VOLUME_IDENTIFIER_KIND_UNIX_DEVICE
        );

    // Without a physical device there's nothing XP-like to show, so stick with
    // whatever GIO calls it
    //
    if (!dev_path || !sh_drive)
    {
        g_free(dev_path);
        return g_volume_get_name(volume);
    }

    gchar* label =
        g_volume_get_identifier(
            volume,
            G_VOLUME_IDENTIFIER_KIND_LABEL
        );
    gchar* name  =
        wintc_sh_drive_monitor_format_name(
            label,
            wintc_sh_drive_monitor_get_type_name(sh_drive->drive),
            dev_path
        );

    g_free(dev_path);
    g_free(label);

    return name;
}

static gchar* wintc_sh_drive_monitor_lookup_label(
    const gchar* dev_path
)
{
    static const gchar* s_dir_by_label = "/dev/disk/by-label";

    GDir*  dir      = g_dir_open(s_dir_by_label, 0, NULL);
    gchar* dev_real = realpath(dev_path, NULL);
    gchar* label    = NULL;

    if (!dir || !dev_real)
    {
        goto cleanup;
    }

    const gchar* entry;

    while (!label && (entry = g_dir_read_name(dir)))
    {
        gchar* link_path = g_build_filename(s_dir_by_label, entry, NULL);
        gchar* link_real = realpath(link_path, NULL);

        if (g_strcmp0(link_real, dev_real) == 0)
        {
            // udev escapes spaces and such as \xNN
            //
            GString* unescaped = g_string_new(NULL);

            for (const gchar* p = entry; *p; p++)
            {
                if (
                    p[0] == '\\' && p[1] == 'x' &&
                    g_ascii_isxdigit(p[2]) && g_ascii_isxdigit(p[3])
                )
                {
                    g_string_append_c(
                        unescaped,
                        (gchar) (
                            (g_ascii_xdigit_value(p[2]) << 4) |
                            g_ascii_xdigit_value(p[3])
                        )
                    );

                    p += 3;
                }
                else
                {
                    g_string_append_c(unescaped, *p);
                }
            }

            label = g_string_free(unescaped, FALSE);
        }

        free(link_real);
        g_free(link_path);
    }

cleanup:
    if (dir)
    {
        g_dir_close(dir);
    }

    free(dev_real);

    return label;
}

static WinTCShellDrive* wintc_sh_drive_monitor_get_shell_drive(
    WinTCShDriveMonitor* drvmon,
    GObject*             volume_or_mount
)
{
    WinTCShellDrive* sh_drive =
        g_object_get_qdata(
            volume_or_mount,
            S_QUARK_DRVMON_SH_DRIVE
        );

    if (!sh_drive)
    {
        GDrive* drive =
            G_IS_VOLUME(volume_or_mount) ?
                g_volume_get_drive(G_VOLUME(volume_or_mount)) :
                g_mount_get_drive(G_MOUNT(volume_or_mount));

        if (drive)
        {
            sh_drive =
                g_hash_table_lookup(
                    drvmon->map_drive_to_sh_drive,
                    drive
                );

            // Store the struct ref directly because it is possible that drives
            // are unref'd first when the user physically removes them from
            // the machine -- we'd have no way of getting the sh_drive back in
            // that case
            //
            g_object_set_qdata_full(
                volume_or_mount,
                S_QUARK_DRVMON_SH_DRIVE,
                g_rc_box_acquire(sh_drive),
                (GDestroyNotify) g_rc_box_release
            );
        }
    }

    return sh_drive;
}

static WinTCShellDrive* wintc_sh_drive_monitor_find_shell_drive_by_device(
    WinTCShDriveMonitor* drvmon,
    const gchar*         dev_path
)
{
    GHashTableIter   iter;
    WinTCShellDrive* ret = NULL;
    WinTCShellDrive* sh_drive;

    g_hash_table_iter_init(&iter, drvmon->map_drive_to_sh_drive);

    while (!ret && g_hash_table_iter_next(&iter, NULL, (void*) &sh_drive))
    {
        gchar* ident =
            g_drive_get_identifier(
                sh_drive->drive,
                G_DRIVE_IDENTIFIER_KIND_UNIX_DEVICE
            );

        if (g_str_has_prefix(dev_path, ident))
        {
            ret = sh_drive;
        }

        g_free(ident);
    }

    return ret;
}

static void wintc_sh_drive_monitor_register_drive_icon(
    WinTCShDriveMonitor* drvmon,
    WinTCShellDrive*     sh_drive
)
{
    if (g_drive_is_media_removable(sh_drive->drive))
    {
        sh_drive->drive_type    = WINTC_SH_DRIVE_TYPE_MEDIA_CONTAINER;
        sh_drive->guid_category = WINTC_SH_GUID_CATEGORY_REMOVABLES;
    }
    else if (g_drive_is_removable(sh_drive->drive))
    {
        sh_drive->drive_type    = WINTC_SH_DRIVE_TYPE_REMOVABLE;
        sh_drive->guid_category = WINTC_SH_GUID_CATEGORY_REMOVABLES;
    }
    else
    {
        sh_drive->drive_type    = WINTC_SH_DRIVE_TYPE_FIXED;
        sh_drive->guid_category = WINTC_SH_GUID_CATEGORY_DRIVES;
    }

    // Keep the drive tracked even when its slot is empty. Volumes inserted
    // later still need this drive's category and icon type.
    if (
        sh_drive->suppress ||
        (
            wintc_sh_drive_monitor_get_type_name(sh_drive->drive) ==
                S_TYPE_REMOVABLE &&
            !g_drive_has_media(sh_drive->drive)
        )
    )
    {
        return;
    }

    gchar* obj_path = g_drive_get_identifier(
                          sh_drive->drive,
                          G_DRIVE_IDENTIFIER_KIND_UNIX_DEVICE
                      );

    // A volume (or a previous drive notification) may already own this ID.
    if (!obj_path || g_hash_table_contains(drvmon->map_id_to_icon, obj_path))
    {
        g_free(obj_path);
        return;
    }

    GIcon* icon = NULL;
    gchar* text = NULL;

    wintc_sh_drive_monitor_get_drive_info(
        drvmon,
        sh_drive->drive,
        &icon,
        &text
    );

    wintc_sh_drive_monitor_add_icon(
        drvmon,
        obj_path,
        sh_drive->guid_category,
        text,
        wintc_icon_get_available_name(icon),
        sh_drive->drive,
       (WinTCShextActivateItemFunc) cb_shext_activate_item_drive
    );

    g_free(obj_path);
    g_object_unref(icon);
}

static void wintc_sh_drive_monitor_remove_drive(
    WinTCShDriveMonitor* drvmon,
    GDrive*              drive
)
{
    WinTCShellDrive* sh_drive =
        g_hash_table_lookup(drvmon->map_drive_to_sh_drive, drive);

    if (!sh_drive)
    {
        // Nothing to do
        return;
    }

    // Find and bin the drive icon if needed
    // 
    gchar* obj_path =
        g_drive_get_identifier(
            sh_drive->drive,
            G_DRIVE_IDENTIFIER_KIND_UNIX_DEVICE
        );

    WinTCShextViewItem* item = obj_path ?
        g_hash_table_lookup(drvmon->map_id_to_icon, obj_path) : NULL;

    if (item && item->priv == drive)
    {
        wintc_sh_drive_monitor_remove_icon(
            drvmon,
            obj_path,
            sh_drive->guid_category
        );
    }

    g_free(obj_path);
}

static void wintc_sh_drive_monitor_remove_icon(
    WinTCShDriveMonitor* drvmon,
    const gchar*         obj_path,
    const gchar*         guid_category
)
{
    if (!obj_path)
    {
        g_critical("%s", "shell: drvmon: remove icon -- missing obj_path");
        return;
    }

    wintc_shext_host_remove_toplevel_item(
        drvmon->shext_host,
        guid_category,
        obj_path
    );

    g_hash_table_remove(
        drvmon->map_id_to_icon,
        obj_path
    );
}

static void wintc_sh_drive_monitor_remove_mount(
    WinTCShDriveMonitor* drvmon,
    GMount*              mount
)
{
    WinTCShellDrive* sh_drive =
        wintc_sh_drive_monitor_get_shell_drive(drvmon, G_OBJECT(mount));

    // Remove the mount icon
    //
    GFile* file     = g_mount_get_default_location(mount);
    gchar* obj_path =
        g_file_peek_path(file) ?
            g_file_get_path(file) : g_file_get_uri(file);

    wintc_sh_drive_monitor_remove_icon(
        drvmon,
        obj_path,
        sh_drive ? sh_drive->guid_category : WINTC_SH_GUID_CATEGORY_OTHER
    );

    g_free(obj_path);
    g_object_unref(file);

    // Add volume icon if there is a volume
    //
    GVolume* volume = g_mount_get_volume(mount);

    if (volume)
    {
        // Okay so GVFS (or more specifically, one of its backends *AHEM* mtp
        // *AHEM*) is rubbish and the volume that 'exists' actually doesn't
        // exist because it was just removed, and yet the mount still holds
        // a stale reference to it
        //
        // We check here - does the volume have a reference to this mount? Only
        // restore the volume icon if so
        //
        GMount* volume_mount = g_volume_get_mount(volume);

        if (volume_mount == mount)
        {
            wintc_sh_drive_monitor_add_volume(drvmon, volume);

            g_object_unref(volume_mount);
        }

        g_object_unref(volume);
    }
    else
    {
        // Either this was a mount with no physical representation (such as
        // a network mount) -- or it was a mount whose information has been
        // lost by GIO
        //
        // Try to claw back the missing information we stored via quarks when
        // this was initially mounted so we can store either the volume or
        // drive icon
        //
        // If neither exist then nothing else needs to be done because it
        // must've been a network mount or something like that
        //
        GVolumeMonitor* monitor     = g_volume_monitor_get();
        const gchar*    volume_uuid = g_object_get_qdata(
                                          G_OBJECT(mount),
                                          S_QUARK_DRVMON_VOLUME_UUID
                                      );

        if (volume_uuid)
        {
            volume =
                g_volume_monitor_get_volume_for_uuid(monitor, volume_uuid);

            if (volume)
            {
                wintc_sh_drive_monitor_add_volume(drvmon, volume);
                g_object_unref(volume);
            }

            goto cleanup;
        }

        if (sh_drive)
        {
            wintc_sh_drive_monitor_register_drive_icon(drvmon, sh_drive);
        }

cleanup:
        g_object_unref(monitor);
    }
}

static void wintc_sh_drive_monitor_remove_volume(
    WinTCShDriveMonitor* drvmon,
    GVolume*             volume
)
{
    gchar*           obj_path;
    WinTCShellDrive* sh_drive =
        wintc_sh_drive_monitor_get_shell_drive(drvmon, G_OBJECT(volume));

    obj_path =
        g_volume_get_identifier(
            volume,
            G_DRIVE_IDENTIFIER_KIND_UNIX_DEVICE
        );

    if (sh_drive)
    {
        wintc_sh_drive_monitor_remove_icon(
            drvmon,
            obj_path,
            sh_drive->guid_category
        );

        // Add drive icon if there are no more volumes
        //
        if (!g_drive_has_volumes(sh_drive->drive))
        {
            wintc_sh_drive_monitor_register_drive_icon(drvmon, sh_drive);
        }
    }
    else
    {
        wintc_sh_drive_monitor_remove_icon(
            drvmon,
            obj_path,
            WINTC_SH_GUID_CATEGORY_OTHER
        );
    }

    g_free(obj_path);
}

static void clear_view_item(
    WinTCShextViewItem* item
)
{
    g_free(item->display_name);
    g_free(item->icon_name);
    g_free(item);
}

//
// CALLBACKS
//
static void cb_async_drive_poll(
    GObject*      source_object,
    GAsyncResult* res,
    WINTC_UNUSED(gpointer user_data)
)
{
    GError* error = NULL;

    if (!g_drive_poll_for_media_finish((GDrive*) source_object, res, &error))
    {
        wintc_display_error_and_clear(&error, NULL);
    }
}

static void cb_async_volume_mount(
    GObject*      source_object,
    GAsyncResult* res,
    gpointer      user_data
)
{
    WinTCShPendingMount* pending = (WinTCShPendingMount*) user_data;

    GError*              error  = NULL;
    WinTCShextActResult* result = g_new0(WinTCShextActResult, 1);

    result->view = pending->view;

    if (g_volume_mount_finish(G_VOLUME(source_object), res, &error))
    {
        WinTCShextPathInfo* path_info = g_new0(WinTCShextPathInfo, 1);

        GMount* mount = g_volume_get_mount(G_VOLUME(source_object));
        GFile*  file  = g_mount_get_root(mount);

        path_info->base_path =
            g_strdup_printf("file://%s", g_file_peek_path(file));

        result->result = WINTC_SHEXT_ACT_RESULT_NAVIGATE;
        result->data   = path_info;

        g_object_unref(file);
        g_object_unref(mount);
    }
    else
    {
        result->result = WINTC_SHEXT_ACT_RESULT_FAILED;
        result->data   = error;
    }

    if (pending->callback)
    {
        pending->callback(result, pending->user_data);
    }

    wintc_shext_act_result_free(result);
    g_object_unref(pending->mount_op);
    g_free(pending);
}

static void cb_shext_activate_item_default(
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

static void cb_shext_activate_item_drive(
    WINTC_UNUSED(WinTCShextHost* shext_host),
    WinTCIShextView*      view,
    WinTCShextViewItem*   item,
    WinTCShextActCallback callback,
    gpointer              user_data
)
{
    GDrive* drive = (GDrive*) item->priv;

    WinTCShextActResult* result = g_new0(WinTCShextActResult, 1);

    result->view = view;

    if (g_drive_is_media_removable(drive))
    {
        if (g_drive_is_media_check_automatic(drive))
        {
            // Nothing inserted, user should insert something now!
            //
            // FIXME: Localise string
            // FIXME: Uses a custom dialog in Windows XP, not the msgbox
            //
            gchar* drive_name = g_drive_get_identifier(
                                    drive,
                                    G_DRIVE_IDENTIFIER_KIND_UNIX_DEVICE
                                );
            gchar* msg        = g_strdup_printf(
                                    "Please insert a disk into drive %s.",
                                    drive_name
                                );

            wintc_messagebox_show(
                NULL,
                msg,
                "Insert disk",
                WINTC_BUTTONS_OK,
                WINTC_MESSAGE_NONE
            );

            g_free(msg);
            g_free(drive_name);
        }
        else
        {
            // Probably a floppy drive or something, we should poll now
            //
            g_drive_poll_for_media(
                drive,
                NULL,
                (GAsyncReadyCallback) cb_async_drive_poll,
                NULL
            );
        }

        result->result = WINTC_SHEXT_ACT_RESULT_NONE;
    }
    else // Assume a blank unformatted drive
    {
        // FIXME: Implement this
        //
        GError* error = NULL;

        g_set_error(
            &error,
            WINTC_GENERAL_ERROR,
            WINTC_GENERAL_ERROR_NOTIMPL,
            "%s",
            "Sorry, formatting disks is not yet implemented."
        );

        result->result = WINTC_SHEXT_ACT_RESULT_FAILED;
        result->data   = error;
    }

    if (callback)
    {
        callback(result, user_data);
    }

    wintc_shext_act_result_free(result);
}

static void cb_shext_activate_item_mount(
    WINTC_UNUSED(WinTCShextHost* shext_host),
    WinTCIShextView*      view,
    WinTCShextViewItem*   item,
    WinTCShextActCallback callback,
    gpointer              user_data
)
{
    GMount* mount = (GMount*) item->priv;
    GFile*  file  = g_mount_get_root(mount);

    WinTCShextPathInfo*  path_info = g_new0(WinTCShextPathInfo, 1);
    WinTCShextActResult* result    = g_new0(WinTCShextActResult, 1);

    path_info->base_path = g_file_get_uri(file);

    result->view   = view;
    result->result = WINTC_SHEXT_ACT_RESULT_NAVIGATE;
    result->data   = path_info;

    if (callback)
    {
        callback(result, user_data);
    }

    wintc_shext_act_result_free(result);

    g_object_unref(file);
}

static void cb_shext_activate_item_volume(
    WINTC_UNUSED(WinTCShextHost* shext_host),
    WinTCIShextView*      view,
    WinTCShextViewItem*   item,
    WinTCShextActCallback callback,
    gpointer              user_data
)
{
    GVolume*         volume   = (GVolume*) item->priv;
    GMountOperation* mount_op = gtk_mount_operation_new(NULL);

    WinTCShPendingMount* pending = g_new(WinTCShPendingMount, 1);

    pending->drvmon    = NULL;
    pending->view      = view;
    pending->callback  = callback;
    pending->user_data = user_data;
    pending->mount_op  = mount_op;

    g_volume_mount(
        volume,
        G_MOUNT_MOUNT_NONE,
        mount_op,
        NULL,
        (GAsyncReadyCallback) cb_async_volume_mount,
        pending
    );

    // Notify PENDING result whilst the mount happens
    //
    WinTCShextActResult* result = g_new0(WinTCShextActResult, 1);

    result->view   = view;
    result->result = WINTC_SHEXT_ACT_RESULT_PENDING;

    if (callback)
    {
        callback(result, user_data);
    }

    wintc_shext_act_result_free(result);
}

static void on_volume_monitor_drive_changed(
    WINTC_UNUSED(GVolumeMonitor* self),
    GDrive* drive,
    gpointer user_data
)
{
    WinTCShDriveMonitor* drvmon = WINTC_SH_DRIVE_MONITOR(user_data);
    WinTCShellDrive*      sh_drive =
        g_hash_table_lookup(drvmon->map_drive_to_sh_drive, drive);

    if (!sh_drive || wintc_sh_drive_monitor_get_type_name(drive) !=
        S_TYPE_REMOVABLE)
    {
        return;
    }

    if (!g_drive_has_media(drive))
    {
        wintc_sh_drive_monitor_remove_drive(drvmon, drive);
    }
    else if (!g_drive_has_volumes(drive))
    {
        wintc_sh_drive_monitor_register_drive_icon(drvmon, sh_drive);
    }
}

static void on_volume_monitor_drive_connected(
    WINTC_UNUSED(GVolumeMonitor* self),
    GDrive*  drive,
    gpointer user_data
)
{
    wintc_sh_drive_monitor_add_drive(
        WINTC_SH_DRIVE_MONITOR(user_data),
        drive
    );
}

static void on_volume_monitor_drive_disconnected(
    WINTC_UNUSED(GVolumeMonitor* self),
    GDrive*  drive,
    gpointer user_data
)
{
    WinTCShDriveMonitor* drvmon = WINTC_SH_DRIVE_MONITOR(user_data);

    wintc_sh_drive_monitor_remove_drive(
        drvmon,
        drive
    );

    // Manually destroy the drive tracking since remove_drive only removes
    // the icon representation
    //
    g_hash_table_remove(
        drvmon->map_drive_to_sh_drive,
        drive
    );
}

static void on_volume_monitor_mount_added(
    WINTC_UNUSED(GVolumeMonitor* self),
    GMount*  mount,
    gpointer user_data
)
{
    wintc_sh_drive_monitor_add_mount(
        WINTC_SH_DRIVE_MONITOR(user_data),
        mount
    );
}

static void on_volume_monitor_mount_removed(
    WINTC_UNUSED(GVolumeMonitor* self),
    GMount*  mount,
    gpointer user_data
)
{
    wintc_sh_drive_monitor_remove_mount(
        WINTC_SH_DRIVE_MONITOR(user_data),
        mount
    );
}

static void on_volume_monitor_volume_added(
    WINTC_UNUSED(GVolumeMonitor* self),
    GVolume* volume,
    gpointer user_data
)
{
    wintc_sh_drive_monitor_add_volume(
        WINTC_SH_DRIVE_MONITOR(user_data),
        volume
    );
}

static void on_volume_monitor_volume_removed(
    WINTC_UNUSED(GVolumeMonitor* self),
    GVolume* volume,
    gpointer user_data
)
{
    wintc_sh_drive_monitor_remove_volume(
        WINTC_SH_DRIVE_MONITOR(user_data),
        volume
    );
}
