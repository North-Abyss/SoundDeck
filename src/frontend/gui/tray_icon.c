/**
 * @file tray_icon.c
 * @brief Pure GDBus StatusNotifierItem + DBusMenu implementation for SoundDeck.
 *
 * [WHY]
 * Exposes `/StatusNotifierItem` and `/MenuBar` asynchronously on Session D-Bus
 * so `sounddeck-ui --background` / `--quick` renders natively in GNOME Top Bar
 * (`ubuntu-appindicators`), KDE, XFCE, and Wayland status bars.
 */
#include "tray_icon.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define SD_SNI_OBJECT_PATH "/StatusNotifierItem"
#define SD_MENU_OBJECT_PATH "/MenuBar"

struct SdTrayIcon {
  SdTrayActionCallback callback;
  gpointer user_data;
  GDBusConnection *conn;
  GDBusNodeInfo *sni_info;
  GDBusNodeInfo *menu_info;
  guint bus_name_id;
  guint watcher_watch_id;
  guint sni_reg_id;
  guint menu_reg_id;
  char bus_name[128];
};

static const char SNI_INTROSPECTION_XML[] =
    "<node>"
    "  <interface name='org.kde.StatusNotifierItem'>"
    "    <property name='Category' type='s' access='read'/>"
    "    <property name='Id' type='s' access='read'/>"
    "    <property name='Title' type='s' access='read'/>"
    "    <property name='Status' type='s' access='read'/>"
    "    <property name='IconName' type='s' access='read'/>"
    "    <property name='IconThemePath' type='s' access='read'/>"
    "    <property name='Menu' type='o' access='read'/>"
    "    <property name='ItemIsMenu' type='b' access='read'/>"
    "    <method name='Activate'>"
    "      <arg name='x' type='i' direction='in'/>"
    "      <arg name='y' type='i' direction='in'/>"
    "    </method>"
    "    <method name='SecondaryActivate'>"
    "      <arg name='x' type='i' direction='in'/>"
    "      <arg name='y' type='i' direction='in'/>"
    "    </method>"
    "    <method name='ContextMenu'>"
    "      <arg name='x' type='i' direction='in'/>"
    "      <arg name='y' type='i' direction='in'/>"
    "    </method>"
    "    <signal name='NewIcon'/>"
    "    <signal name='NewTitle'/>"
    "    <signal name='NewStatus'><arg name='status' type='s'/></signal>"
    "  </interface>"
    "</node>";

static const char MENU_INTROSPECTION_XML[] =
    "<node>"
    "  <interface name='com.canonical.dbusmenu'>"
    "    <property name='Version' type='u' access='read'/>"
    "    <property name='Status' type='s' access='read'/>"
    "    <method name='GetLayout'>"
    "      <arg name='parentId' type='i' direction='in'/>"
    "      <arg name='recursionDepth' type='i' direction='in'/>"
    "      <arg name='propertyNames' type='as' direction='in'/>"
    "      <arg name='revision' type='u' direction='out'/>"
    "      <arg name='layout' type='(ia{sv}av)' direction='out'/>"
    "    </method>"
    "    <method name='GetGroupProperties'>"
    "      <arg name='ids' type='ai' direction='in'/>"
    "      <arg name='propertyNames' type='as' direction='in'/>"
    "      <arg name='properties' type='a(ia{sv})' direction='out'/>"
    "    </method>"
    "    <method name='GetProperty'>"
    "      <arg name='id' type='i' direction='in'/>"
    "      <arg name='name' type='s' direction='in'/>"
    "      <arg name='value' type='v' direction='out'/>"
    "    </method>"
    "    <method name='Event'>"
    "      <arg name='id' type='i' direction='in'/>"
    "      <arg name='eventId' type='s' direction='in'/>"
    "      <arg name='data' type='v' direction='in'/>"
    "      <arg name='timestamp' type='u' direction='in'/>"
    "    </method>"
    "    <method name='AboutToShow'>"
    "      <arg name='id' type='i' direction='in'/>"
    "      <arg name='needUpdate' type='b' direction='out'/>"
    "    </method>"
    "    <signal name='LayoutUpdated'>"
    "      <arg name='revision' type='u'/>"
    "      <arg name='parent' type='i'/>"
    "    </signal>"
    "  </interface>"
    "</node>";

static GVariant *build_menu_props(gint32 id) {
  GVariantBuilder b;
  g_variant_builder_init(&b, G_VARIANT_TYPE("a{sv}"));
  switch (id) {
  case 0:
    g_variant_builder_add(&b, "{sv}", "children-display",
                          g_variant_new_string("submenu"));
    break;
  case SD_TRAY_ACTION_QUICK_SWITCH:
    g_variant_builder_add(&b, "{sv}", "label",
                          g_variant_new_string("Quick Switch (Mini Player)"));
    g_variant_builder_add(&b, "{sv}", "icon-name",
                          g_variant_new_string("audio-headphones-symbolic"));
    g_variant_builder_add(&b, "{sv}", "enabled", g_variant_new_boolean(TRUE));
    g_variant_builder_add(&b, "{sv}", "visible", g_variant_new_boolean(TRUE));
    break;
  case SD_TRAY_ACTION_SHOW_FULL:
    g_variant_builder_add(&b, "{sv}", "label",
                          g_variant_new_string("Open SoundDeck Mixer"));
    g_variant_builder_add(&b, "{sv}", "icon-name",
                          g_variant_new_string("multimedia-volume-control"));
    g_variant_builder_add(&b, "{sv}", "enabled", g_variant_new_boolean(TRUE));
    g_variant_builder_add(&b, "{sv}", "visible", g_variant_new_boolean(TRUE));
    break;
  case 3:
    g_variant_builder_add(&b, "{sv}", "type",
                          g_variant_new_string("separator"));
    g_variant_builder_add(&b, "{sv}", "visible", g_variant_new_boolean(TRUE));
    break;
  case SD_TRAY_ACTION_HIDE:
    g_variant_builder_add(&b, "{sv}", "label",
                          g_variant_new_string("Hide to Background"));
    g_variant_builder_add(&b, "{sv}", "enabled", g_variant_new_boolean(TRUE));
    g_variant_builder_add(&b, "{sv}", "visible", g_variant_new_boolean(TRUE));
    break;
  case SD_TRAY_ACTION_QUIT:
    g_variant_builder_add(&b, "{sv}", "label",
                          g_variant_new_string("Quit SoundDeck"));
    g_variant_builder_add(&b, "{sv}", "enabled", g_variant_new_boolean(TRUE));
    g_variant_builder_add(&b, "{sv}", "visible", g_variant_new_boolean(TRUE));
    break;
  default:
    break;
  }
  return g_variant_builder_end(&b);
}

static GVariant *build_menu_item(gint32 id, gint32 depth) {
  GVariantBuilder children;
  g_variant_builder_init(&children, G_VARIANT_TYPE("av"));
  if (id == 0 && depth != 0) {
    static const gint32 item_ids[] = {SD_TRAY_ACTION_QUICK_SWITCH,
                                      SD_TRAY_ACTION_SHOW_FULL, 3,
                                      SD_TRAY_ACTION_HIDE, SD_TRAY_ACTION_QUIT};
    gint32 next_depth = (depth < 0) ? -1 : (depth - 1);
    for (size_t i = 0; i < sizeof(item_ids) / sizeof(item_ids[0]); i++) {
      g_variant_builder_add(&children, "v",
                            build_menu_item(item_ids[i], next_depth));
    }
  }
  return g_variant_new("(i@a{sv}@av)", id, build_menu_props(id),
                       g_variant_builder_end(&children));
}

static GVariant *sni_get_property(GDBusConnection *conn, const gchar *sender,
                                  const gchar *obj_path, const gchar *iface,
                                  const gchar *prop, GError **error,
                                  gpointer user_data) {
  (void)conn;
  (void)sender;
  (void)obj_path;
  (void)iface;
  (void)error;
  (void)user_data;

  if (g_strcmp0(prop, "Category") == 0)
    return g_variant_new_string("ApplicationStatus");
  if (g_strcmp0(prop, "Id") == 0)
    return g_variant_new_string("sounddeck");
  if (g_strcmp0(prop, "Title") == 0)
    return g_variant_new_string("SoundDeck Quick Switch");
  if (g_strcmp0(prop, "Status") == 0)
    return g_variant_new_string("Active");
  if (g_strcmp0(prop, "IconName") == 0)
    return g_variant_new_string("multimedia-volume-control");
  if (g_strcmp0(prop, "IconThemePath") == 0)
    return g_variant_new_string("");
  if (g_strcmp0(prop, "Menu") == 0)
    return g_variant_new_object_path(SD_MENU_OBJECT_PATH);
  if (g_strcmp0(prop, "ItemIsMenu") == 0)
    return g_variant_new_boolean(FALSE);
  return NULL;
}

static void sni_method_call(GDBusConnection *conn, const gchar *sender,
                            const gchar *obj_path, const gchar *iface,
                            const gchar *method, GVariant *params,
                            GDBusMethodInvocation *invocation,
                            gpointer user_data) {
  (void)conn;
  (void)sender;
  (void)obj_path;
  (void)iface;
  (void)params;
  SdTrayIcon *tray = (SdTrayIcon *)user_data;

  if ((g_strcmp0(method, "Activate") == 0 ||
       g_strcmp0(method, "SecondaryActivate") == 0) &&
      tray->callback) {
    tray->callback(SD_TRAY_ACTION_QUICK_SWITCH, tray->user_data);
  }
  g_dbus_method_invocation_return_value(invocation, NULL);
}

static GVariant *menu_get_property(GDBusConnection *conn, const gchar *sender,
                                   const gchar *obj_path, const gchar *iface,
                                   const gchar *prop, GError **error,
                                   gpointer user_data) {
  (void)conn;
  (void)sender;
  (void)obj_path;
  (void)iface;
  (void)error;
  (void)user_data;

  if (g_strcmp0(prop, "Version") == 0)
    return g_variant_new_uint32(3);
  if (g_strcmp0(prop, "Status") == 0)
    return g_variant_new_string("normal");
  return NULL;
}

static void menu_method_call(GDBusConnection *conn, const gchar *sender,
                             const gchar *obj_path, const gchar *iface,
                             const gchar *method, GVariant *params,
                             GDBusMethodInvocation *invocation,
                             gpointer user_data) {
  (void)conn;
  (void)sender;
  (void)obj_path;
  (void)iface;
  SdTrayIcon *tray = (SdTrayIcon *)user_data;

  if (g_strcmp0(method, "GetLayout") == 0) {
    gint32 parent_id = 0;
    gint32 depth = -1;
    g_variant_get(params, "(ii^a&s)", &parent_id, &depth, NULL);
    GVariant *layout = build_menu_item(parent_id, depth);
    g_dbus_method_invocation_return_value(invocation,
                                          g_variant_new("(u@*)", 1u, layout));
    return;
  }

  if (g_strcmp0(method, "GetGroupProperties") == 0) {
    GVariantIter *id_iter = NULL;
    g_variant_get(params, "(ai^a&s)", &id_iter, NULL);
    GVariantBuilder arr;
    g_variant_builder_init(&arr, G_VARIANT_TYPE("a(ia{sv})"));
    gint32 id = 0;
    while (g_variant_iter_loop(id_iter, "i", &id)) {
      g_variant_builder_add(&arr, "(i@a{sv})", id, build_menu_props(id));
    }
    g_variant_iter_free(id_iter);
    g_dbus_method_invocation_return_value(
        invocation, g_variant_new("(@a(ia{sv}))", g_variant_builder_end(&arr)));
    return;
  }

  if (g_strcmp0(method, "GetProperty") == 0) {
    gint32 id = 0;
    const gchar *name = NULL;
    g_variant_get(params, "(i&s)", &id, &name);
    GVariant *props = build_menu_props(id);
    GVariant *val = g_variant_lookup_value(props, name, NULL);
    if (!val)
      val = g_variant_new_string("");
    g_variant_unref(props);
    g_dbus_method_invocation_return_value(invocation,
                                          g_variant_new("(v)", val));
    return;
  }

  if (g_strcmp0(method, "Event") == 0) {
    gint32 id = 0;
    const gchar *event_id = NULL;
    g_variant_get(params, "(i&svu)", &id, &event_id, NULL, NULL);
    if (g_strcmp0(event_id, "clicked") == 0 && tray->callback) {
      if (id == SD_TRAY_ACTION_QUICK_SWITCH || id == SD_TRAY_ACTION_SHOW_FULL ||
          id == SD_TRAY_ACTION_HIDE || id == SD_TRAY_ACTION_QUIT) {
        tray->callback((SdTrayAction)id, tray->user_data);
      }
    }
    g_dbus_method_invocation_return_value(invocation, NULL);
    return;
  }

  if (g_strcmp0(method, "AboutToShow") == 0) {
    g_dbus_method_invocation_return_value(invocation,
                                          g_variant_new("(b)", FALSE));
    return;
  }

  g_dbus_method_invocation_return_value(invocation, NULL);
}

static void register_with_watcher(SdTrayIcon *tray) {
  if (!tray || !tray->conn || tray->sni_reg_id == 0)
    return;
  g_dbus_connection_call(
      tray->conn, "org.kde.StatusNotifierWatcher", "/StatusNotifierWatcher",
      "org.kde.StatusNotifierWatcher", "RegisterStatusNotifierItem",
      g_variant_new("(s)", tray->bus_name), NULL, G_DBUS_CALL_FLAGS_NONE, -1,
      NULL, NULL, NULL);
}

static void on_bus_acquired(GDBusConnection *conn, const gchar *name,
                            gpointer user_data) {
  (void)name;
  SdTrayIcon *tray = (SdTrayIcon *)user_data;
  tray->conn = g_object_ref(conn);

  static const GDBusInterfaceVTable sni_vt = {
      sni_method_call, sni_get_property, NULL, {0}};
  static const GDBusInterfaceVTable menu_vt = {
      menu_method_call, menu_get_property, NULL, {0}};

  tray->sni_reg_id = g_dbus_connection_register_object(
      conn, SD_SNI_OBJECT_PATH, tray->sni_info->interfaces[0], &sni_vt, tray,
      NULL, NULL);
  tray->menu_reg_id = g_dbus_connection_register_object(
      conn, SD_MENU_OBJECT_PATH, tray->menu_info->interfaces[0], &menu_vt, tray,
      NULL, NULL);
  register_with_watcher(tray);
}

static void on_watcher_appeared(GDBusConnection *conn, const gchar *name,
                                const gchar *owner, gpointer user_data) {
  (void)conn;
  (void)name;
  (void)owner;
  register_with_watcher((SdTrayIcon *)user_data);
}

SdTrayIcon *sd_tray_icon_new(SdTrayActionCallback cb, gpointer user_data) {
  SdTrayIcon *tray = (SdTrayIcon *)calloc(1, sizeof(*tray));
  if (!tray)
    return NULL;
  tray->callback = cb;
  tray->user_data = user_data;
  snprintf(tray->bus_name, sizeof(tray->bus_name),
           "org.kde.StatusNotifierItem-%ld-1", (long)getpid());

  tray->sni_info = g_dbus_node_info_new_for_xml(SNI_INTROSPECTION_XML, NULL);
  tray->menu_info = g_dbus_node_info_new_for_xml(MENU_INTROSPECTION_XML, NULL);
  if (!tray->sni_info || !tray->menu_info) {
    sd_tray_icon_free(tray);
    return NULL;
  }

  tray->bus_name_id = g_bus_own_name(G_BUS_TYPE_SESSION, tray->bus_name,
                                     G_BUS_NAME_OWNER_FLAGS_NONE,
                                     on_bus_acquired, NULL, NULL, tray, NULL);
  tray->watcher_watch_id = g_bus_watch_name(
      G_BUS_TYPE_SESSION, "org.kde.StatusNotifierWatcher",
      G_BUS_NAME_WATCHER_FLAGS_NONE, on_watcher_appeared, NULL, tray, NULL);
  return tray;
}

void sd_tray_icon_free(SdTrayIcon *tray) {
  if (!tray)
    return;
  if (tray->watcher_watch_id)
    g_bus_unwatch_name(tray->watcher_watch_id);
  if (tray->bus_name_id)
    g_bus_unown_name(tray->bus_name_id);
  if (tray->conn) {
    if (tray->sni_reg_id)
      g_dbus_connection_unregister_object(tray->conn, tray->sni_reg_id);
    if (tray->menu_reg_id)
      g_dbus_connection_unregister_object(tray->conn, tray->menu_reg_id);
    g_object_unref(tray->conn);
  }
  if (tray->sni_info)
    g_dbus_node_info_unref(tray->sni_info);
  if (tray->menu_info)
    g_dbus_node_info_unref(tray->menu_info);
  free(tray);
}
