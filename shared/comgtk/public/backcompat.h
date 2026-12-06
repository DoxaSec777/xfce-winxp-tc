#ifndef __COMGTK_BACKCOMPAT_H__
#define __COMGTK_BACKCOMPAT_H__

//
// This file is for backporting newer GLib/GTK bits and bobs if necessary for
// building the project on older distros
//

//
// Backport G_CONNECT_DEFAULT
//
#ifndef GLIB_VERSION_2_74
#define G_CONNECT_DEFAULT ((GConnectFlags) 0)
#endif

//
// Backport GUnixMountEntry API names (renamed from g_unix_mount_* in 2.84)
//
#ifndef GLIB_VERSION_2_84
#define g_unix_mount_entry_at              g_unix_mount_at
#define g_unix_mount_entry_free            g_unix_mount_free
#define g_unix_mount_entry_get_device_path g_unix_mount_get_device_path
#define g_unix_mount_entry_get_fs_type     g_unix_mount_get_fs_type
#endif

#endif
