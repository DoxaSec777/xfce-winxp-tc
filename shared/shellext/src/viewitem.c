#include <glib.h>
#include <string.h>

#include "../public/viewitem.h"

//
// FORWARD DECLARATIONS
//
static gint compare_names_logical(
    const gchar* name1,
    const gchar* name2
);

//
// PUBLIC FUNCTIONS
//
gint wintc_shext_view_item_compare_by_name(
    const WinTCShextViewItem* item1,
    const WinTCShextViewItem* item2
)
{
    gint result =
        compare_names_logical(item1->display_name, item2->display_name);

    // Names only differing in case still need a stable order
    //
    return result ? result :
                    g_strcmp0(item1->display_name, item2->display_name);
}

gint wintc_shext_view_item_compare_by_fs_order(
    const WinTCShextViewItem* item1,
    const WinTCShextViewItem* item2
)
{
    if (item1->is_leaf == item2->is_leaf)
    {
        return wintc_shext_view_item_compare_by_name(item1, item2);
    }

    return item1->is_leaf ? 1 : -1;
}

//
// PRIVATE FUNCTIONS
//
static gint compare_names_logical(
    const gchar* name1,
    const gchar* name2
)
{
    // Same idea as XP's StrCmpLogicalW - case doesn't matter and runs of
    // digits compare by their value, so 'file2' comes before 'file10'
    //
    if (!name1 || !name2)
    {
        return g_strcmp0(name1, name2);
    }

    const gchar* p1 = name1;
    const gchar* p2 = name2;

    while (*p1 && *p2)
    {
        if (g_ascii_isdigit(*p1) && g_ascii_isdigit(*p2))
        {
            const gchar* start1;
            const gchar* start2;
            gsize        len1;
            gsize        len2;

            while (*p1 == '0') { p1++; }
            while (*p2 == '0') { p2++; }

            start1 = p1;
            start2 = p2;

            while (g_ascii_isdigit(*p1)) { p1++; }
            while (g_ascii_isdigit(*p2)) { p2++; }

            len1 = p1 - start1;
            len2 = p2 - start2;

            if (len1 != len2)
            {
                return len1 < len2 ? -1 : 1;
            }

            gint digits = strncmp(start1, start2, len1);

            if (digits)
            {
                return digits;
            }

            continue;
        }

        gunichar c1 = g_utf8_get_char_validated(p1, -1);
        gunichar c2 = g_utf8_get_char_validated(p2, -1);

        // File names needn't be valid UTF-8, go byte by byte for those
        //
        if ((gint32) c1 < 0 || (gint32) c2 < 0)
        {
            if (*p1 != *p2)
            {
                return (guchar) *p1 < (guchar) *p2 ? -1 : 1;
            }

            p1++;
            p2++;

            continue;
        }

        // Accented letters go with their base letter (eg. 'Ö' with 'O')
        //
        gunichar decomp[G_UNICHAR_MAX_DECOMPOSITION_LENGTH];

        if (g_unichar_fully_decompose(c1, FALSE, decomp, G_N_ELEMENTS(decomp)))
        {
            c1 = decomp[0];
        }

        if (g_unichar_fully_decompose(c2, FALSE, decomp, G_N_ELEMENTS(decomp)))
        {
            c2 = decomp[0];
        }

        c1 = g_unichar_tolower(c1);
        c2 = g_unichar_tolower(c2);

        if (c1 != c2)
        {
            return c1 < c2 ? -1 : 1;
        }

        p1 = g_utf8_next_char(p1);
        p2 = g_utf8_next_char(p2);
    }

    if (*p1 == *p2)
    {
        return 0;
    }

    return *p1 ? 1 : -1;
}
