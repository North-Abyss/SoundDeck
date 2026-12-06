/**
 * @file ui_window.c
 * @brief Non-blocking 3-tab GNOME GTK3 UI with List/Grid layout & color coding.
 *
 * [WHY]
 * Runs all daemon Unix socket IPC on GTask background threads to keep the UI
 * fluid (zero "Wait or Close Program" dialogs), avoids mid-signal widget
 * destruction, and provides Ctrl+5% precision sliders plus Calendar-style cues.
 */
#define _POSIX_C_SOURCE 200809L
#include "ui_window.h"
#include "constants.h"
#include "models.h"
#include "ipc_client.h"
#include "sd_autostart.h"
#include "sd_json.h"
#include "sd_log.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    GtkApplication *app;
    GtkWidget *window;
    GtkWidget *stack;
    GtkWidget *header_switcher;
    GtkWidget *status_label;
    GtkWidget *layout_btn;
    GtkWidget *quick_btn;
    GtkWidget *bg_btn;
    GtkWidget *menu_popover;
    GtkWidget *apps_box;
    GtkWidget *multi_box;
    GtkWidget *profiles_box;
    GtkWidget *multi_switch;
    GtkWidget *multi_banner;
    GtkWidget *profile_entry;
    GtkWidget *bt_auto_combo;
    char socket_path[1024];
    SdJsonValue *last_state;
    guint vol_timer_id;
    int pending_vol_node;
    double pending_vol_val;
    guint delay_timer_id;
    char pending_delay_sink[SD_MAX_NAME_LEN];
    int pending_delay_ms;
    guint refresh_idle_id;
    guint poll_timer_id;
    uint64_t last_seq;
    bool refresh_in_flight;
    bool seq_in_flight;
    bool user_interacting;
    bool suppressing_signals;
    bool grid_layout;
    bool tinted_cards;
    bool prevent_ducking;
    bool outputs_expanded;
    bool inputs_expanded;
    bool quick_mode;
    bool background_mode;
    bool app_held;
    bool destroyed;
    gint ref_count;
} SdUiApp;

typedef struct {
    SdUiApp *ui;
    int node_id;
    char name[SD_MAX_NAME_LEN];
    bool is_stream;
    int route_id;
    GtkWidget *combo;
    GtkWidget *label;
    int index;
} RowCtx;

typedef struct {
    SdUiApp *ui;
    char *payload;
    bool refresh_after;
} AsyncIpcReq;

static void schedule_refresh(SdUiApp *ui);

static SdUiApp *ui_ref(SdUiApp *ui) {
    if (ui) g_atomic_int_inc(&ui->ref_count);
    return ui;
}

static void ui_unref(SdUiApp *ui) {
    if (ui && g_atomic_int_dec_and_test(&ui->ref_count)) {
        if (ui->last_state) sd_json_free(ui->last_state);
        g_free(ui);
    }
}

static void set_status(SdUiApp *ui, const char *msg) {
    if (ui && !ui->destroyed && ui->status_label && msg) {
        gtk_label_set_text(GTK_LABEL(ui->status_label), msg);
    }
}

static void add_class(GtkWidget *w, const char *cls) {
    gtk_style_context_add_class(gtk_widget_get_style_context(w), cls);
}

static void set_a11y(GtkWidget *w, const char *widget_name, const char *a11y_name) {
    gtk_widget_set_name(w, widget_name);
    AtkObject *atk = gtk_widget_get_accessible(w);
    if (atk && a11y_name) atk_object_set_name(atk, a11y_name);
}

static void clear_container(GtkWidget *box) {
    GList *children = gtk_container_get_children(GTK_CONTAINER(box));
    for (GList *it = children; it; it = it->next) {
        gtk_widget_destroy(GTK_WIDGET(it->data));
    }
    g_list_free(children);
}

static void on_row_ctx_destroy(gpointer data, GClosure *closure) {
    (void)closure;
    g_free(data);
}

/* ---------------- Non-blocking Background IPC via GTask ---------------- */

static void ipc_worker_thread(GTask *task, gpointer source_obj, gpointer task_data, GCancellable *canc) {
    (void)source_obj; (void)canc;
    AsyncIpcReq *req = (AsyncIpcReq *)task_data;
    const char *sock = req->ui->socket_path[0] ? req->ui->socket_path : NULL;
    bool allow_spawn = (req->ui->socket_path[0] == '\0');
    char *resp = sd_ipc_request(sock, req->payload, allow_spawn);
    g_task_return_pointer(task, resp, free);
}

static void async_req_free(gpointer data) {
    AsyncIpcReq *req = (AsyncIpcReq *)data;
    ui_unref(req->ui);
    free(req->payload);
    g_free(req);
}

static void on_simple_ipc_done(GObject *src, GAsyncResult *res, gpointer data) {
    (void)src;
    AsyncIpcReq *req = (AsyncIpcReq *)data;
    SdUiApp *ui = req->ui;
    char *resp = (char *)g_task_propagate_pointer(G_TASK(res), NULL);
    if (!ui->destroyed) {
        if (!resp) {
            set_status(ui, "Daemon unreachable — check sounddeckd");
        } else {
            SdJsonValue *r = sd_json_parse(resp);
            if (r) {
                const char *msg = sd_json_get_str(r, "message", "");
                if (msg[0]) set_status(ui, msg);
                sd_json_free(r);
            }
            if (req->refresh_after) schedule_refresh(ui);
        }
    }
    free(resp);
}

static void send_async_cmd(SdUiApp *ui, const char *json_line, bool refresh_after) {
    if (!ui || ui->destroyed || !json_line) return;
    AsyncIpcReq *req = g_new0(AsyncIpcReq, 1);
    req->ui = ui_ref(ui);
    req->payload = strdup(json_line);
    req->refresh_after = refresh_after;

    GTask *task = g_task_new(NULL, NULL, on_simple_ipc_done, req);
    g_task_set_task_data(task, req, async_req_free);
    g_task_run_in_thread(task, ipc_worker_thread);
    g_object_unref(task);
}

/* ---------------- Slider Precision (+5 Ctrl Snap & 100/150 Lock) ---------------- */

static gboolean on_widget_press(GtkWidget *w, GdkEventButton *ev, gpointer data) {
    (void)w; (void)ev;
    ((SdUiApp *)data)->user_interacting = true;
    return FALSE;
}

static gboolean on_widget_release(GtkWidget *w, GdkEventButton *ev, gpointer data) {
    (void)w; (void)ev;
    ((SdUiApp *)data)->user_interacting = false;
    return FALSE;
}

static void on_combo_popup_notify(GObject *obj, GParamSpec *pspec, gpointer data) {
    (void)pspec;
    gboolean shown = FALSE;
    g_object_get(obj, "popup-shown", &shown, NULL);
    ((SdUiApp *)data)->user_interacting = (shown != FALSE);
}

static bool is_ctrl_held(void) {
    GdkModifierType mods = 0;
    if (gtk_get_current_event_state(&mods)) {
        return (mods & GDK_CONTROL_MASK) != 0;
    }
    return false;
}

static double snap_volume_value(double raw, bool ctrl_held) {
    double pct = raw * 100.0;
    if (ctrl_held) {
        pct = round(pct / 5.0) * 5.0;
    } else {
        if (fabs(pct - 100.0) <= 2.0) pct = 100.0;
        else if (fabs(pct - 150.0) <= 2.0) pct = 150.0;
        else pct = round(pct);
    }
    return sd_clamp_volume(pct / 100.0);
}

static void forward_scroll_to_page(GtkWidget *w, GdkEventScroll *ev) {
    GtkWidget *sw = gtk_widget_get_ancestor(w, GTK_TYPE_SCROLLED_WINDOW);
    if (!sw) return;
    GtkAdjustment *vadj = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(sw));
    if (!vadj) return;
    double step = gtk_adjustment_get_step_increment(vadj);
    if (step < 24.0) step = 42.0;
    double cur = gtk_adjustment_get_value(vadj);
    double dy = 0.0;
    if (ev->direction == GDK_SCROLL_UP) dy = -step;
    else if (ev->direction == GDK_SCROLL_DOWN) dy = step;
    else if (ev->direction == GDK_SCROLL_SMOOTH) dy = ev->delta_y * step;
    double lo = gtk_adjustment_get_lower(vadj);
    double hi = gtk_adjustment_get_upper(vadj) - gtk_adjustment_get_page_size(vadj);
    double next = cur + dy;
    if (next < lo) next = lo;
    if (next > hi) next = hi;
    gtk_adjustment_set_value(vadj, next);
}

static gboolean on_volume_scroll(GtkWidget *w, GdkEventScroll *ev, gpointer data) {
    (void)data;
    if (!(ev->state & GDK_CONTROL_MASK)) {
        forward_scroll_to_page(w, ev);
        return TRUE; /* Never hijack plain page scrolling to change volume */
    }
    double cur = gtk_range_get_value(GTK_RANGE(w));
    double dir = 0.0;
    if (ev->direction == GDK_SCROLL_UP || ev->direction == GDK_SCROLL_RIGHT) dir = 1.0;
    else if (ev->direction == GDK_SCROLL_DOWN || ev->direction == GDK_SCROLL_LEFT) dir = -1.0;
    else if (ev->direction == GDK_SCROLL_SMOOTH) dir = -ev->delta_y;
    double next = snap_volume_value(cur + dir * 0.05, true);
    gtk_range_set_value(GTK_RANGE(w), next);
    return TRUE;
}

static gboolean on_delay_scroll(GtkWidget *w, GdkEventScroll *ev, gpointer data) {
    (void)data;
    if (!(ev->state & GDK_CONTROL_MASK)) {
        forward_scroll_to_page(w, ev);
        return TRUE;
    }
    double cur = gtk_range_get_value(GTK_RANGE(w));
    double dir = 0.0;
    if (ev->direction == GDK_SCROLL_UP || ev->direction == GDK_SCROLL_RIGHT) dir = 1.0;
    else if (ev->direction == GDK_SCROLL_DOWN || ev->direction == GDK_SCROLL_LEFT) dir = -1.0;
    else if (ev->direction == GDK_SCROLL_SMOOTH) dir = -ev->delta_y;
    double next = sd_clamp_delay_ms((int)(round((cur + dir * 25.0) / 25.0) * 25.0));
    gtk_range_set_value(GTK_RANGE(w), next);
    return TRUE;
}

static gboolean on_vol_debounce_fire(gpointer data) {
    SdUiApp *ui = (SdUiApp *)data;
    ui->vol_timer_id = 0;
    if (ui->destroyed || ui->pending_vol_node <= 0) return G_SOURCE_REMOVE;
    SdStrBuf sb;
    sd_sb_init(&sb);
    sd_sb_appendf(&sb, "{\"cmd\":\"set_volume\",\"node_id\":%d,\"volume\":%.2f}\n",
                  ui->pending_vol_node, ui->pending_vol_val);
    send_async_cmd(ui, sb.data, false);
    sd_sb_free(&sb);
    return G_SOURCE_REMOVE;
}

static void on_volume_changed(GtkRange *range, gpointer data) {
    RowCtx *rc = (RowCtx *)data;
    if (rc->ui->suppressing_signals) return;
    double raw = gtk_range_get_value(range);
    double val = snap_volume_value(raw, is_ctrl_held());
    if (fabs(val - raw) > 0.004) {
        rc->ui->suppressing_signals = true;
        gtk_range_set_value(range, val);
        rc->ui->suppressing_signals = false;
    }
    if (rc->label) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%.0f%%", val * 100.0);
        gtk_label_set_text(GTK_LABEL(rc->label), buf);
    }
    if (rc->ui->vol_timer_id > 0) g_source_remove(rc->ui->vol_timer_id);
    rc->ui->pending_vol_node = rc->node_id;
    rc->ui->pending_vol_val = val;
    rc->ui->vol_timer_id = g_timeout_add(65, on_vol_debounce_fire, rc->ui);
}

/* ---------------- Action Callbacks (All Async) ---------------- */

static void on_mute_toggled(GtkToggleButton *btn, gpointer data) {
    RowCtx *rc = (RowCtx *)data;
    if (rc->ui->suppressing_signals) return;
    bool muted = gtk_toggle_button_get_active(btn);
    SdStrBuf sb;
    sd_sb_init(&sb);
    sd_sb_appendf(&sb, "{\"cmd\":\"set_mute\",\"node_id\":%d,\"muted\":%s}\n",
                  rc->node_id, muted ? "true" : "false");
    send_async_cmd(rc->ui, sb.data, true);
    sd_sb_free(&sb);
}

static void on_set_default_clicked(GtkButton *btn, gpointer data) {
    (void)btn;
    RowCtx *rc = (RowCtx *)data;
    SdStrBuf sb;
    sd_sb_init(&sb);
    sd_sb_append(&sb, "{\"cmd\":\"set_default\",\"sink_name\":");
    sd_sb_append_json_str(&sb, rc->name);
    sd_sb_append(&sb, "}\n");
    send_async_cmd(rc->ui, sb.data, true);
    sd_sb_free(&sb);
}

static void on_stream_target_changed(GtkComboBox *combo, gpointer data) {
    RowCtx *rc = (RowCtx *)data;
    if (rc->ui->suppressing_signals) return;
    const char *sink_id = gtk_combo_box_get_active_id(combo);
    if (!sink_id || !sink_id[0]) return;
    SdStrBuf sb;
    sd_sb_init(&sb);
    sd_sb_appendf(&sb, "{\"cmd\":\"move_stream\",\"node_id\":%d,\"target_sink\":", rc->node_id);
    sd_sb_append_json_str(&sb, sink_id);
    sd_sb_append(&sb, "}\n");
    send_async_cmd(rc->ui, sb.data, true);
    sd_sb_free(&sb);
}

static void on_loopback_add_clicked(GtkButton *btn, gpointer data) {
    (void)btn;
    RowCtx *rc = (RowCtx *)data;
    const char *target = rc->combo ? gtk_combo_box_get_active_id(GTK_COMBO_BOX(rc->combo)) : NULL;
    if (!target || !target[0]) return;
    SdStrBuf sb;
    sd_sb_init(&sb);
    sd_sb_appendf(&sb, "{\"cmd\":\"loopback_add\",\"is_stream\":%s,\"node_id\":%d,\"source_name\":",
                  rc->is_stream ? "true" : "false", rc->node_id);
    sd_sb_append_json_str(&sb, rc->name);
    sd_sb_append(&sb, ",\"target_sink\":");
    sd_sb_append_json_str(&sb, target);
    sd_sb_append(&sb, "}\n");
    send_async_cmd(rc->ui, sb.data, true);
    sd_sb_free(&sb);
}

static void on_loopback_remove_clicked(GtkButton *btn, gpointer data) {
    (void)btn;
    RowCtx *rc = (RowCtx *)data;
    SdStrBuf sb;
    sd_sb_init(&sb);
    sd_sb_appendf(&sb, "{\"cmd\":\"loopback_remove\",\"route_id\":%d}\n", rc->route_id);
    send_async_cmd(rc->ui, sb.data, true);
    sd_sb_free(&sb);
}

static void on_outputs_expander_notify(GObject *obj, GParamSpec *pspec, gpointer data) {
    (void)pspec;
    SdUiApp *ui = (SdUiApp *)data;
    if (!ui->suppressing_signals) {
        ui->outputs_expanded = gtk_expander_get_expanded(GTK_EXPANDER(obj));
    }
}

static void on_inputs_expander_notify(GObject *obj, GParamSpec *pspec, gpointer data) {
    (void)pspec;
    SdUiApp *ui = (SdUiApp *)data;
    if (!ui->suppressing_signals) {
        ui->inputs_expanded = gtk_expander_get_expanded(GTK_EXPANDER(obj));
    }
}

/* ---------------- Calendar-Style Color Helpers ---------------- */

static const char *resolve_color_name(
    const SdJsonValue *cfg,
    const SdJsonValue *devs,
    const char *sink_name,
    bool is_bt,
    bool is_virt,
    int kind
) {
    if (sink_name && sink_name[0] && cfg) {
        const SdJsonValue *dcols = sd_json_get(cfg, "device_colors");
        for (const SdJsonValue *dc = dcols ? dcols->child : NULL; dc; dc = dc->next) {
            if (strcmp(sd_json_get_str(dc, "device_name", ""), sink_name) == 0) {
                const char *cl = sd_json_get_str(dc, "color", "auto");
                if (cl[0] && strcmp(cl, "auto") != 0) return cl;
            }
        }
    }
    if (kind == 1) return "amber";
    if (is_virt || (sink_name && strcmp(sink_name, SD_COMBINE_SINK_NAME) == 0)) return "green";
    if (is_bt || (sink_name && strncmp(sink_name, SD_BLUEZ_OUTPUT_PREFIX, strlen(SD_BLUEZ_OUTPUT_PREFIX)) == 0)) {
        return "purple";
    }
    for (const SdJsonValue *d = devs ? devs->child : NULL; d; d = d->next) {
        if (sink_name && strcmp(sd_json_get_str(d, "name", ""), sink_name) == 0) {
            if (sd_json_get_bool(d, "is_virtual", false)) return "green";
            if (sd_json_get_bool(d, "is_bluetooth", false)) return "purple";
        }
    }
    return "blue";
}

static void apply_card_color(SdUiApp *ui, GtkWidget *card, const char *color_name) {
    char cls[48];
    snprintf(cls, sizeof(cls), "%s-%s", ui->tinted_cards ? "sd-tint" : "sd-accent", color_name);
    add_class(card, cls);
}

static GtkWidget *make_color_pill(const char *text, const char *color_name) {
    char cls[48];
    snprintf(cls, sizeof(cls), "sd-pill-%s", color_name ? color_name : "blue");
    GtkWidget *lbl = gtk_label_new(text);
    add_class(lbl, cls);
    return lbl;
}

static GtkWidget *make_pill(const char *text, const char *cls) {
    GtkWidget *lbl = gtk_label_new(text);
    add_class(lbl, cls ? cls : "sounddeck-pill-subtle");
    return lbl;
}

static void populate_sink_combo(
    GtkComboBoxText *combo,
    const SdJsonValue *devs,
    const char *selected,
    bool include_virtual
) {
    for (const SdJsonValue *d = devs ? devs->child : NULL; d; d = d->next) {
        if (sd_json_get_int(d, "kind", 0) != 0) continue;
        bool virt = sd_json_get_bool(d, "is_virtual", false);
        if (virt && !include_virtual) continue;
        const char *name = sd_json_get_str(d, "name", "");
        const char *desc = virt ? "SoundDeck Multi-Output" : sd_json_get_str(d, "description", name);
        gtk_combo_box_text_append(combo, name, desc);
    }
    if (selected && selected[0]) {
        gtk_combo_box_set_active_id(GTK_COMBO_BOX(combo), selected);
    } else {
        gtk_combo_box_set_active(GTK_COMBO_BOX(combo), 0);
    }
}

static GtkWidget *build_volume_row(SdUiApp *ui, int node_id, double vol, bool muted) {
    GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);

    GtkWidget *mute_btn = gtk_toggle_button_new();
    gtk_button_set_image(GTK_BUTTON(mute_btn),
                         gtk_image_new_from_icon_name(
                             muted ? "audio-volume-muted-symbolic" : "audio-volume-high-symbolic",
                             GTK_ICON_SIZE_BUTTON));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(mute_btn), muted);
    gtk_widget_set_tooltip_text(mute_btn, muted ? "Unmute" : "Mute");

    GtkWidget *scale = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0.0, 1.5, 0.01);
    gtk_scale_set_draw_value(GTK_SCALE(scale), FALSE);
    gtk_scale_add_mark(GTK_SCALE(scale), 0.50, GTK_POS_BOTTOM, NULL);
    gtk_scale_add_mark(GTK_SCALE(scale), 1.00, GTK_POS_BOTTOM, "100%");
    gtk_scale_add_mark(GTK_SCALE(scale), 1.50, GTK_POS_BOTTOM, "150%");
    gtk_range_set_value(GTK_RANGE(scale), vol);
    gtk_widget_set_hexpand(scale, TRUE);
    gtk_widget_set_tooltip_text(scale, "Drag or scroll (hold Ctrl for +5% steps; snaps at 100% & 150%)");

    char pct_buf[24];
    snprintf(pct_buf, sizeof(pct_buf), "%.0f%%", vol * 100.0);
    GtkWidget *pct_lbl = gtk_label_new(pct_buf);
    gtk_widget_set_size_request(pct_lbl, 44, -1);
    gtk_label_set_xalign(GTK_LABEL(pct_lbl), 1.0);

    RowCtx *rc_m = g_new0(RowCtx, 1);
    rc_m->ui = ui; rc_m->node_id = node_id;
    g_signal_connect_data(mute_btn, "toggled", G_CALLBACK(on_mute_toggled), rc_m, on_row_ctx_destroy, 0);

    RowCtx *rc_v = g_new0(RowCtx, 1);
    rc_v->ui = ui; rc_v->node_id = node_id; rc_v->label = pct_lbl;
    g_signal_connect_data(scale, "value-changed", G_CALLBACK(on_volume_changed), rc_v, on_row_ctx_destroy, 0);
    g_signal_connect(scale, "scroll-event", G_CALLBACK(on_volume_scroll), ui);
    g_signal_connect(scale, "button-press-event", G_CALLBACK(on_widget_press), ui);
    g_signal_connect(scale, "button-release-event", G_CALLBACK(on_widget_release), ui);

    gtk_box_pack_start(GTK_BOX(hbox), mute_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox), scale, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(hbox), pct_lbl, FALSE, FALSE, 0);
    return hbox;
}

static GtkWidget *make_layout_container(SdUiApp *ui) {
    if (!ui->grid_layout) {
        return gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    }
    GtkWidget *fb = gtk_flow_box_new();
    gtk_flow_box_set_selection_mode(GTK_FLOW_BOX(fb), GTK_SELECTION_NONE);
    gtk_flow_box_set_homogeneous(GTK_FLOW_BOX(fb), TRUE);
    gtk_flow_box_set_min_children_per_line(GTK_FLOW_BOX(fb), 2);
    gtk_flow_box_set_max_children_per_line(GTK_FLOW_BOX(fb), 3);
    gtk_flow_box_set_row_spacing(GTK_FLOW_BOX(fb), 10);
    gtk_flow_box_set_column_spacing(GTK_FLOW_BOX(fb), 10);
    return fb;
}

static void add_card_to_container(SdUiApp *ui, GtkWidget *container, GtkWidget *card) {
    if (ui->grid_layout) {
        gtk_flow_box_insert(GTK_FLOW_BOX(container), card, -1);
    } else {
        gtk_box_pack_start(GTK_BOX(container), card, FALSE, FALSE, 0);
    }
}

static void build_apps_tab(SdUiApp *ui, const SdJsonValue *snap, const SdJsonValue *cfg) {
    clear_container(ui->apps_box);
    const SdJsonValue *devs = sd_json_get(snap, "devices");
    const SdJsonValue *strs = sd_json_get(snap, "streams");
    const SdJsonValue *loops = sd_json_get(snap, "loopbacks");

    if (ui->quick_mode) {
        GtkWidget *qh = gtk_label_new("Quick Output Switch");
        gtk_label_set_xalign(GTK_LABEL(qh), 0.0);
        add_class(qh, "sounddeck-section-title");
        gtk_box_pack_start(GTK_BOX(ui->apps_box), qh, FALSE, FALSE, 0);

        GtkWidget *qflow = gtk_flow_box_new();
        gtk_flow_box_set_selection_mode(GTK_FLOW_BOX(qflow), GTK_SELECTION_NONE);
        gtk_flow_box_set_row_spacing(GTK_FLOW_BOX(qflow), 6);
        gtk_flow_box_set_column_spacing(GTK_FLOW_BOX(qflow), 6);
        for (const SdJsonValue *d = devs ? devs->child : NULL; d; d = d->next) {
            if (sd_json_get_int(d, "kind", 0) != 0 || sd_json_get_bool(d, "is_virtual", false)) continue;
            const char *name = sd_json_get_str(d, "name", "");
            const char *desc = sd_json_get_str(d, "description", name);
            bool is_def = sd_json_get_bool(d, "is_default", false);
            GtkWidget *btn = gtk_button_new_with_label(desc);
            if (is_def) add_class(btn, "suggested-action");
            RowCtx *rc_q = g_new0(RowCtx, 1);
            rc_q->ui = ui;
            snprintf(rc_q->name, sizeof(rc_q->name), "%s", name);
            g_signal_connect_data(btn, "clicked", G_CALLBACK(on_set_default_clicked), rc_q, on_row_ctx_destroy, 0);
            gtk_flow_box_insert(GTK_FLOW_BOX(qflow), btn, -1);
        }
        gtk_box_pack_start(GTK_BOX(ui->apps_box), qflow, FALSE, FALSE, 0);
    }

    /* 1. Active Streams */
    GtkWidget *s_hdr = gtk_label_new("Active Audio Streams");
    gtk_label_set_xalign(GTK_LABEL(s_hdr), 0.0);
    add_class(s_hdr, "sounddeck-section-title");
    gtk_box_pack_start(GTK_BOX(ui->apps_box), s_hdr, FALSE, FALSE, 0);

    if (!strs || !strs->child) {
        GtkWidget *empty = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
        add_class(empty, "sounddeck-card");
        GtkWidget *elbl = gtk_label_new("No apps are currently playing or recording audio.");
        add_class(elbl, "sounddeck-dim");
        gtk_box_pack_start(GTK_BOX(empty), elbl, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(ui->apps_box), empty, FALSE, FALSE, 0);
    } else {
        GtkWidget *s_cont = make_layout_container(ui);
        for (const SdJsonValue *s = strs->child; s; s = s->next) {
            int nid = sd_json_get_int(s, "node_id", 0);
            int kind = sd_json_get_int(s, "kind", 0);
            const char *app = sd_json_get_str(s, "app_name", "App");
            const char *media = sd_json_get_str(s, "media_name", "");
            const char *sname = sd_json_get_str(s, "name", "");
            const char *target = sd_json_get_str(s, "target_sink_name", "");
            double vol = sd_json_get_num(s, "volume", 1.0);
            bool muted = sd_json_get_bool(s, "muted", false);

            GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
            add_class(card, ui->grid_layout ? "sounddeck-grid-card" : "sounddeck-card");
            apply_card_color(ui, card, resolve_color_name(cfg, devs, target, false, false, kind));

            GtkWidget *top = gtk_box_new(ui->grid_layout ? GTK_ORIENTATION_VERTICAL : GTK_ORIENTATION_HORIZONTAL, 8);
            GtkWidget *title_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
            GtkWidget *tl = gtk_label_new(app);
            gtk_label_set_xalign(GTK_LABEL(tl), 0.0);
            gtk_label_set_ellipsize(GTK_LABEL(tl), PANGO_ELLIPSIZE_END);
            add_class(tl, "sounddeck-title");
            gtk_box_pack_start(GTK_BOX(title_box), tl, FALSE, FALSE, 0);
            if (media[0]) {
                GtkWidget *ml = gtk_label_new(media);
                gtk_label_set_xalign(GTK_LABEL(ml), 0.0);
                gtk_label_set_ellipsize(GTK_LABEL(ml), PANGO_ELLIPSIZE_END);
                add_class(ml, "sounddeck-dim");
                gtk_box_pack_start(GTK_BOX(title_box), ml, FALSE, FALSE, 0);
            }
            gtk_box_pack_start(GTK_BOX(top), title_box, TRUE, TRUE, 0);

            if (kind == 0) {
                GtkWidget *combo = gtk_combo_box_text_new();
                populate_sink_combo(GTK_COMBO_BOX_TEXT(combo), devs, target, true);
                RowCtx *rc_t = g_new0(RowCtx, 1);
                rc_t->ui = ui; rc_t->node_id = nid;
                g_signal_connect_data(combo, "changed", G_CALLBACK(on_stream_target_changed), rc_t, on_row_ctx_destroy, 0);
                g_signal_connect(combo, "notify::popup-shown", G_CALLBACK(on_combo_popup_notify), ui);
                gtk_box_pack_start(GTK_BOX(top), combo, FALSE, FALSE, 0);
            }
            gtk_box_pack_start(GTK_BOX(card), top, FALSE, FALSE, 0);
            gtk_box_pack_start(GTK_BOX(card), build_volume_row(ui, nid, vol, muted), FALSE, FALSE, 0);

            if (kind == 0 && !ui->quick_mode) {
                GtkWidget *exp = gtk_expander_new("Loopback / Feedback");
                GtkWidget *fbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
                GtkWidget *fcombo = gtk_combo_box_text_new();
                populate_sink_combo(GTK_COMBO_BOX_TEXT(fcombo), devs, NULL, false);
                GtkWidget *fbtn = gtk_button_new_with_label("Add");
                RowCtx *rc_f = g_new0(RowCtx, 1);
                rc_f->ui = ui; rc_f->node_id = nid; rc_f->is_stream = true; rc_f->combo = fcombo;
                snprintf(rc_f->name, sizeof(rc_f->name), "%s", sname);
                g_signal_connect_data(fbtn, "clicked", G_CALLBACK(on_loopback_add_clicked), rc_f, on_row_ctx_destroy, 0);
                gtk_box_pack_start(GTK_BOX(fbox), fcombo, TRUE, TRUE, 0);
                gtk_box_pack_start(GTK_BOX(fbox), fbtn, FALSE, FALSE, 0);
                gtk_container_add(GTK_CONTAINER(exp), fbox);
                gtk_box_pack_start(GTK_BOX(card), exp, FALSE, FALSE, 0);
            }
            add_card_to_container(ui, s_cont, card);
        }
        gtk_box_pack_start(GTK_BOX(ui->apps_box), s_cont, FALSE, FALSE, 0);
    }

    if (ui->quick_mode) {
        return;
    }

    /* Count outputs & inputs for collapsible dropdown sections */
    int n_out = 0, n_in = 0;
    for (const SdJsonValue *d = devs ? devs->child : NULL; d; d = d->next) {
        if (sd_json_get_int(d, "kind", 0) == 0) n_out++;
        else n_in++;
    }

    char out_title[64], in_title[64];
    snprintf(out_title, sizeof(out_title), "Outputs (%d)", n_out);
    snprintf(in_title, sizeof(in_title), "Microphones & Inputs (%d)", n_in);

    GtkWidget *out_exp = gtk_expander_new(out_title);
    add_class(out_exp, "sounddeck-expander");
    set_a11y(out_exp, "expander-outputs", "Outputs Section");
    gtk_expander_set_expanded(GTK_EXPANDER(out_exp), ui->outputs_expanded);
    g_signal_connect(out_exp, "notify::expanded", G_CALLBACK(on_outputs_expander_notify), ui);
    GtkWidget *out_cont = make_layout_container(ui);

    GtkWidget *in_exp = gtk_expander_new(in_title);
    add_class(in_exp, "sounddeck-expander");
    set_a11y(in_exp, "expander-inputs", "Inputs Section");
    gtk_expander_set_expanded(GTK_EXPANDER(in_exp), ui->inputs_expanded);
    g_signal_connect(in_exp, "notify::expanded", G_CALLBACK(on_inputs_expander_notify), ui);
    GtkWidget *in_cont = make_layout_container(ui);

    for (const SdJsonValue *d = devs ? devs->child : NULL; d; d = d->next) {
        int nid = sd_json_get_int(d, "node_id", 0);
        int kind = sd_json_get_int(d, "kind", 0);
        const char *name = sd_json_get_str(d, "name", "");
        const char *desc = sd_json_get_str(d, "description", name);
        bool bt = sd_json_get_bool(d, "is_bluetooth", false);
        bool virt = sd_json_get_bool(d, "is_virtual", false);
        bool is_def = sd_json_get_bool(d, "is_default", false);
        double vol = sd_json_get_num(d, "volume", 1.0);
        bool muted = sd_json_get_bool(d, "muted", false);

        GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
        add_class(card, ui->grid_layout ? "sounddeck-grid-card" : "sounddeck-card");
        const char *dcolor = resolve_color_name(cfg, devs, name, bt, virt, kind);
        apply_card_color(ui, card, dcolor);

        GtkWidget *top = gtk_box_new(ui->grid_layout ? GTK_ORIENTATION_VERTICAL : GTK_ORIENTATION_HORIZONTAL, 8);
        GtkWidget *title_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
        GtkWidget *tl = gtk_label_new(virt ? "SoundDeck Multi-Output" : desc);
        gtk_label_set_xalign(GTK_LABEL(tl), 0.0);
        gtk_label_set_ellipsize(GTK_LABEL(tl), PANGO_ELLIPSIZE_END);
        add_class(tl, "sounddeck-title");
        GtkWidget *sl = gtk_label_new(name);
        gtk_label_set_xalign(GTK_LABEL(sl), 0.0);
        gtk_label_set_ellipsize(GTK_LABEL(sl), PANGO_ELLIPSIZE_END);
        add_class(sl, "sounddeck-dim");
        gtk_box_pack_start(GTK_BOX(title_box), tl, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(title_box), sl, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(top), title_box, TRUE, TRUE, 0);

        GtkWidget *badges = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        if (virt) gtk_box_pack_start(GTK_BOX(badges), make_color_pill("Multi-Out", dcolor), FALSE, FALSE, 0);
        else if (bt) gtk_box_pack_start(GTK_BOX(badges), make_color_pill("Bluetooth", dcolor), FALSE, FALSE, 0);
        else if (kind == 1) gtk_box_pack_start(GTK_BOX(badges), make_color_pill("Mic", dcolor), FALSE, FALSE, 0);
        else gtk_box_pack_start(GTK_BOX(badges), make_color_pill("Speaker", dcolor), FALSE, FALSE, 0);

        if (is_def) {
            gtk_box_pack_start(GTK_BOX(badges), make_pill("Default", "sounddeck-pill-subtle"), FALSE, FALSE, 0);
        } else if (kind == 0 && !virt) {
            GtkWidget *def_btn = gtk_button_new_with_label("Set Default");
            RowCtx *rc_d = g_new0(RowCtx, 1);
            rc_d->ui = ui;
            snprintf(rc_d->name, sizeof(rc_d->name), "%s", name);
            g_signal_connect_data(def_btn, "clicked", G_CALLBACK(on_set_default_clicked), rc_d, on_row_ctx_destroy, 0);
            gtk_box_pack_start(GTK_BOX(badges), def_btn, FALSE, FALSE, 0);
        }
        gtk_box_pack_start(GTK_BOX(top), badges, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(card), top, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(card), build_volume_row(ui, nid, vol, muted), FALSE, FALSE, 0);

        if (kind == 1) {
            GtkWidget *exp = gtk_expander_new("Mic Monitor / Feedback");
            GtkWidget *fbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
            GtkWidget *fcombo = gtk_combo_box_text_new();
            populate_sink_combo(GTK_COMBO_BOX_TEXT(fcombo), devs, NULL, false);
            GtkWidget *fbtn = gtk_button_new_with_label("Enable");
            RowCtx *rc_f = g_new0(RowCtx, 1);
            rc_f->ui = ui; rc_f->node_id = nid; rc_f->is_stream = false; rc_f->combo = fcombo;
            snprintf(rc_f->name, sizeof(rc_f->name), "%s", name);
            g_signal_connect_data(fbtn, "clicked", G_CALLBACK(on_loopback_add_clicked), rc_f, on_row_ctx_destroy, 0);
            gtk_box_pack_start(GTK_BOX(fbox), fcombo, TRUE, TRUE, 0);
            gtk_box_pack_start(GTK_BOX(fbox), fbtn, FALSE, FALSE, 0);
            gtk_container_add(GTK_CONTAINER(exp), fbox);
            gtk_box_pack_start(GTK_BOX(card), exp, FALSE, FALSE, 0);
        }

        add_card_to_container(ui, kind == 0 ? out_cont : in_cont, card);
    }

    gtk_container_add(GTK_CONTAINER(out_exp), out_cont);
    gtk_container_add(GTK_CONTAINER(in_exp), in_cont);
    gtk_box_pack_start(GTK_BOX(ui->apps_box), out_exp, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(ui->apps_box), in_exp, FALSE, FALSE, 0);

    if (loops && loops->child) {
        GtkWidget *l_hdr = gtk_label_new("Active Loopback / Feedback Routes");
        gtk_label_set_xalign(GTK_LABEL(l_hdr), 0.0);
        add_class(l_hdr, "sounddeck-section-title");
        gtk_box_pack_start(GTK_BOX(ui->apps_box), l_hdr, FALSE, FALSE, 0);
        for (const SdJsonValue *lr = loops->child; lr; lr = lr->next) {
            int rid = sd_json_get_int(lr, "route_id", 0);
            const char *src = sd_json_get_str(lr, "source_name", "");
            const char *dst = sd_json_get_str(lr, "target_sink_name", "");
            char desc[512];
            snprintf(desc, sizeof(desc), "%s  ->  %s", src, dst);
            GtkWidget *card = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
            add_class(card, "sounddeck-card");
            apply_card_color(ui, card, "green");
            GtkWidget *lbl = gtk_label_new(desc);
            gtk_label_set_xalign(GTK_LABEL(lbl), 0.0);
            GtkWidget *rm = gtk_button_new_with_label("Stop");
            RowCtx *rc_r = g_new0(RowCtx, 1);
            rc_r->ui = ui; rc_r->route_id = rid;
            g_signal_connect_data(rm, "clicked", G_CALLBACK(on_loopback_remove_clicked), rc_r, on_row_ctx_destroy, 0);
            gtk_box_pack_start(GTK_BOX(card), lbl, TRUE, TRUE, 0);
            gtk_box_pack_start(GTK_BOX(card), rm, FALSE, FALSE, 0);
            gtk_box_pack_start(GTK_BOX(ui->apps_box), card, FALSE, FALSE, 0);
        }
    }
}

/* ---------------- Tab 2: Multi-Output Share ---------------- */

static gboolean on_delay_debounce_fire(gpointer data) {
    SdUiApp *ui = (SdUiApp *)data;
    ui->delay_timer_id = 0;
    if (ui->destroyed || !ui->pending_delay_sink[0]) return G_SOURCE_REMOVE;
    SdStrBuf sb;
    sd_sb_init(&sb);
    sd_sb_append(&sb, "{\"cmd\":\"multi_update_delay\",\"sink_name\":");
    sd_sb_append_json_str(&sb, ui->pending_delay_sink);
    sd_sb_appendf(&sb, ",\"delay_ms\":%d}\n", ui->pending_delay_ms);
    send_async_cmd(ui, sb.data, false);
    sd_sb_free(&sb);
    return G_SOURCE_REMOVE;
}

static void on_multi_delay_changed(GtkRange *range, gpointer data) {
    RowCtx *rc = (RowCtx *)data;
    double raw = gtk_range_get_value(range);
    int ms = is_ctrl_held() ? (int)(round(raw / 25.0) * 25.0) : (int)round(raw);
    ms = sd_clamp_delay_ms(ms);
    if (fabs((double)ms - raw) > 0.5) {
        rc->ui->suppressing_signals = true;
        gtk_range_set_value(range, ms);
        rc->ui->suppressing_signals = false;
    }
    if (rc->label) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%d ms", ms);
        gtk_label_set_text(GTK_LABEL(rc->label), buf);
    }
    if (rc->ui->suppressing_signals) return;
    const SdJsonValue *snap = sd_json_get(rc->ui->last_state, "snapshot");
    const SdJsonValue *comb = sd_json_get(snap, "combine");
    if (!sd_json_get_bool(comb, "active", false)) return;

    if (rc->ui->delay_timer_id > 0) g_source_remove(rc->ui->delay_timer_id);
    snprintf(rc->ui->pending_delay_sink, sizeof(rc->ui->pending_delay_sink), "%s", rc->name);
    rc->ui->pending_delay_ms = ms;
    rc->ui->delay_timer_id = g_timeout_add(140, on_delay_debounce_fire, rc->ui);
}

static void apply_multi_from_ui(SdUiApp *ui, bool enable) {
    if (!enable) {
        send_async_cmd(ui, "{\"cmd\":\"multi_disable\"}\n", true);
        return;
    }

    SdStrBuf sb;
    sd_sb_init(&sb);
    sd_sb_append(&sb, "{\"cmd\":\"multi_enable\",\"members\":[");
    int count = 0;
    GList *rows = gtk_container_get_children(GTK_CONTAINER(ui->multi_box));
    for (GList *it = rows; it; it = it->next) {
        GtkWidget *w = GTK_WIDGET(it->data);
        GtkWidget *chk = g_object_get_data(G_OBJECT(w), "sd-check");
        GtkWidget *scl = g_object_get_data(G_OBJECT(w), "sd-scale");
        const char *sname = g_object_get_data(G_OBJECT(w), "sd-sink");
        if (chk && scl && sname && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(chk))) {
            int ms = (int)gtk_range_get_value(GTK_RANGE(scl));
            if (count > 0) sd_sb_append(&sb, ",");
            sd_sb_append(&sb, "{\"sink_name\":");
            sd_sb_append_json_str(&sb, sname);
            sd_sb_appendf(&sb, ",\"delay_ms\":%d}", ms);
            count++;
        }
    }
    g_list_free(rows);
    sd_sb_append(&sb, "]}\n");

    if (count < SD_MIN_COMBINE_TARGETS) {
        set_status(ui, "Select at least 2 output speakers first");
        ui->suppressing_signals = true;
        gtk_switch_set_active(GTK_SWITCH(ui->multi_switch), FALSE);
        ui->suppressing_signals = false;
        if (gtk_switch_get_state(GTK_SWITCH(ui->multi_switch))) {
            send_async_cmd(ui, "{\"cmd\":\"multi_disable\"}\n", true);
        }
        sd_sb_free(&sb);
        return;
    }
    send_async_cmd(ui, sb.data, true);
    sd_sb_free(&sb);
}

static void on_multi_switch_toggled(GtkSwitch *sw, GParamSpec *pspec, gpointer data) {
    (void)pspec;
    SdUiApp *ui = (SdUiApp *)data;
    if (ui->suppressing_signals) return;
    apply_multi_from_ui(ui, gtk_switch_get_active(sw));
}

static void on_multi_member_toggled(GtkToggleButton *btn, gpointer data) {
    (void)btn;
    SdUiApp *ui = (SdUiApp *)data;
    if (ui->suppressing_signals) return;
    if (!gtk_switch_get_active(GTK_SWITCH(ui->multi_switch))) return;
    apply_multi_from_ui(ui, true);
}

static void build_multi_tab(SdUiApp *ui, const SdJsonValue *snap, const SdJsonValue *cfg) {
    clear_container(ui->multi_box);
    const SdJsonValue *devs = sd_json_get(snap, "devices");
    const SdJsonValue *comb = sd_json_get(snap, "combine");
    bool active = sd_json_get_bool(comb, "active", false);
    const SdJsonValue *mems = sd_json_get(comb, "members");

    ui->suppressing_signals = true;
    gtk_switch_set_active(GTK_SWITCH(ui->multi_switch), active);
    gtk_label_set_text(GTK_LABEL(ui->multi_banner),
                       active ? "Multi-Output Share ACTIVE (pw-loopback delay sync running)"
                              : "Check 2+ speakers and tune millisecond delay to eliminate Bluetooth echo.");

    for (const SdJsonValue *d = devs ? devs->child : NULL; d; d = d->next) {
        if (sd_json_get_int(d, "kind", 0) != 0) continue;
        if (sd_json_get_bool(d, "is_virtual", false)) continue;
        const char *name = sd_json_get_str(d, "name", "");
        const char *desc = sd_json_get_str(d, "description", name);
        bool bt = sd_json_get_bool(d, "is_bluetooth", false);

        bool checked = false;
        int delay_ms = bt ? 0 : 200;
        for (const SdJsonValue *m = mems ? mems->child : NULL; m; m = m->next) {
            if (strcmp(sd_json_get_str(m, "sink_name", ""), name) == 0) {
                checked = true;
                delay_ms = sd_json_get_int(m, "delay_ms", 0);
                break;
            }
        }

        GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
        add_class(card, "sounddeck-card");
        const char *mcolor = resolve_color_name(cfg, devs, name, bt, false, 0);
        apply_card_color(ui, card, mcolor);

        GtkWidget *top = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
        GtkWidget *chk = gtk_check_button_new_with_label(desc);
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(chk), checked);
        g_signal_connect(chk, "toggled", G_CALLBACK(on_multi_member_toggled), ui);
        gtk_box_pack_start(GTK_BOX(top), chk, TRUE, TRUE, 0);
        gtk_box_pack_start(GTK_BOX(top), make_color_pill(bt ? "Bluetooth" : "Wired", mcolor), FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(card), top, FALSE, FALSE, 0);

        GtkWidget *dbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
        GtkWidget *dlbl = gtk_label_new("Delay:");
        add_class(dlbl, "sounddeck-dim");
        GtkWidget *scale = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, SD_MAX_DELAY_OFFSET_MS, 5);
        gtk_scale_set_draw_value(GTK_SCALE(scale), FALSE);
        gtk_scale_add_mark(GTK_SCALE(scale), 0, GTK_POS_BOTTOM, "0ms");
        gtk_scale_add_mark(GTK_SCALE(scale), 200, GTK_POS_BOTTOM, "200ms");
        gtk_scale_add_mark(GTK_SCALE(scale), 500, GTK_POS_BOTTOM, "500ms");
        gtk_range_set_value(GTK_RANGE(scale), delay_ms);
        gtk_widget_set_hexpand(scale, TRUE);

        char ms_buf[24];
        snprintf(ms_buf, sizeof(ms_buf), "%d ms", delay_ms);
        GtkWidget *ms_lbl = gtk_label_new(ms_buf);
        gtk_widget_set_size_request(ms_lbl, 60, -1);
        gtk_label_set_xalign(GTK_LABEL(ms_lbl), 1.0);

        RowCtx *rc = g_new0(RowCtx, 1);
        rc->ui = ui; rc->label = ms_lbl;
        snprintf(rc->name, sizeof(rc->name), "%s", name);
        g_signal_connect_data(scale, "value-changed", G_CALLBACK(on_multi_delay_changed), rc, on_row_ctx_destroy, 0);
        g_signal_connect(scale, "scroll-event", G_CALLBACK(on_delay_scroll), ui);
        g_signal_connect(scale, "button-press-event", G_CALLBACK(on_widget_press), ui);
        g_signal_connect(scale, "button-release-event", G_CALLBACK(on_widget_release), ui);

        gtk_box_pack_start(GTK_BOX(dbox), dlbl, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(dbox), scale, TRUE, TRUE, 0);
        gtk_box_pack_start(GTK_BOX(dbox), ms_lbl, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(card), dbox, FALSE, FALSE, 0);

        g_object_set_data(G_OBJECT(card), "sd-check", chk);
        g_object_set_data(G_OBJECT(card), "sd-scale", scale);
        g_object_set_data_full(G_OBJECT(card), "sd-sink", g_strdup(name), g_free);

        gtk_box_pack_start(GTK_BOX(ui->multi_box), card, FALSE, FALSE, 0);
    }
    ui->suppressing_signals = false;
}

/* ---------------- Tab 3: Preferences, Priority & Profiles ---------------- */

static void send_priority_array(SdUiApp *ui, char list[][SD_MAX_NAME_LEN], int count) {
    SdStrBuf sb;
    sd_sb_init(&sb);
    sd_sb_append(&sb, "{\"cmd\":\"priority_set\",\"priority_order\":[");
    for (int i = 0; i < count; i++) {
        if (i > 0) sd_sb_append(&sb, ",");
        sd_sb_append_json_str(&sb, list[i]);
    }
    sd_sb_append(&sb, "]}\n");
    send_async_cmd(ui, sb.data, true);
    sd_sb_free(&sb);
}

static void collect_merged_priority(const SdJsonValue *cfg, const SdJsonValue *devs, char out[][SD_MAX_NAME_LEN], int *out_n) {
    *out_n = 0;
    const SdJsonValue *prio = sd_json_get(cfg, "priority_order");
    for (const SdJsonValue *p = prio ? prio->child : NULL; p && *out_n < SD_MAX_DEVICES; p = p->next) {
        if (p->type == SD_JSON_STRING && p->str_val && p->str_val[0]) {
            snprintf(out[(*out_n)++], SD_MAX_NAME_LEN, "%s", p->str_val);
        }
    }
    for (const SdJsonValue *d = devs ? devs->child : NULL; d && *out_n < SD_MAX_DEVICES; d = d->next) {
        if (sd_json_get_int(d, "kind", 0) != 0 || sd_json_get_bool(d, "is_virtual", false)) continue;
        const char *name = sd_json_get_str(d, "name", "");
        bool seen = false;
        for (int i = 0; i < *out_n; i++) {
            if (strcmp(out[i], name) == 0) { seen = true; break; }
        }
        if (!seen && name[0]) snprintf(out[(*out_n)++], SD_MAX_NAME_LEN, "%s", name);
    }
}

static void move_priority_entry(RowCtx *rc, int delta) {
    if (!rc->ui->last_state) return;
    char list[SD_MAX_DEVICES][SD_MAX_NAME_LEN];
    int n = 0;
    collect_merged_priority(sd_json_get(rc->ui->last_state, "config"),
                            sd_json_get(sd_json_get(rc->ui->last_state, "snapshot"), "devices"), list, &n);
    int dst = rc->index + delta;
    if (rc->index >= 0 && rc->index < n && dst >= 0 && dst < n) {
        char tmp[SD_MAX_NAME_LEN];
        memcpy(tmp, list[dst], SD_MAX_NAME_LEN);
        memcpy(list[dst], list[rc->index], SD_MAX_NAME_LEN);
        memcpy(list[rc->index], tmp, SD_MAX_NAME_LEN);
        send_priority_array(rc->ui, list, n);
    }
}

static void on_priority_move_up(GtkButton *btn, gpointer data) {
    (void)btn;
    move_priority_entry((RowCtx *)data, -1);
}

static void on_priority_move_down(GtkButton *btn, gpointer data) {
    (void)btn;
    move_priority_entry((RowCtx *)data, 1);
}

static void on_priority_apply_clicked(GtkButton *btn, gpointer data) {
    (void)btn;
    send_async_cmd((SdUiApp *)data, "{\"cmd\":\"priority_apply\"}\n", true);
}

static void on_layout_toggle_clicked(GtkButton *btn, gpointer data) {
    (void)btn;
    SdUiApp *ui = (SdUiApp *)data;
    ui->grid_layout = !ui->grid_layout;
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "{\"cmd\":\"set_prefs\",\"ui_layout\":\"%s\"}\n",
             ui->grid_layout ? "grid" : "list");
    send_async_cmd(ui, cmd, true);
}

static void on_grid_switch_toggled(GtkSwitch *sw, GParamSpec *pspec, gpointer data) {
    (void)pspec;
    SdUiApp *ui = (SdUiApp *)data;
    if (ui->suppressing_signals) return;
    ui->grid_layout = gtk_switch_get_active(sw);
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "{\"cmd\":\"set_prefs\",\"ui_layout\":\"%s\"}\n",
             ui->grid_layout ? "grid" : "list");
    send_async_cmd(ui, cmd, true);
}

static void on_card_style_toggled(GtkSwitch *sw, GParamSpec *pspec, gpointer data) {
    (void)pspec;
    SdUiApp *ui = (SdUiApp *)data;
    if (ui->suppressing_signals) return;
    ui->tinted_cards = gtk_switch_get_active(sw);
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "{\"cmd\":\"set_prefs\",\"card_style\":\"%s\"}\n",
             ui->tinted_cards ? "tinted" : "accent");
    send_async_cmd(ui, cmd, true);
}

static void on_device_color_changed(GtkComboBox *combo, gpointer data) {
    RowCtx *rc = (RowCtx *)data;
    if (rc->ui->suppressing_signals) return;
    const char *cval = gtk_combo_box_get_active_id(combo);
    if (!cval || !cval[0]) return;
    SdStrBuf sb;
    sd_sb_init(&sb);
    sd_sb_append(&sb, "{\"cmd\":\"set_prefs\",\"color_device\":");
    sd_sb_append_json_str(&sb, rc->name);
    sd_sb_append(&sb, ",\"color_value\":");
    sd_sb_append_json_str(&sb, cval);
    sd_sb_append(&sb, "}\n");
    send_async_cmd(rc->ui, sb.data, true);
    sd_sb_free(&sb);
}

static void on_duck_switch_toggled(GtkSwitch *sw, GParamSpec *pspec, gpointer data) {
    (void)pspec;
    SdUiApp *ui = (SdUiApp *)data;
    if (ui->suppressing_signals) return;
    ui->prevent_ducking = gtk_switch_get_active(sw);
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "{\"cmd\":\"set_prefs\",\"prevent_ducking\":%s}\n",
             ui->prevent_ducking ? "true" : "false");
    send_async_cmd(ui, cmd, true);
}

static void on_autostart_switch_toggled(GtkSwitch *sw, GParamSpec *pspec, gpointer data) {
    (void)pspec;
    SdUiApp *ui = (SdUiApp *)data;
    if (ui->suppressing_signals) return;
    bool on = gtk_switch_get_active(sw);
    bool ok = sd_autostart_set(on, true);
    set_status(ui, ok ? (on ? "Login autostart enabled" : "Login autostart disabled")
                      : "Failed to update autostart entry");
}

static void on_profile_save_clicked(GtkButton *btn, gpointer data) {
    (void)btn;
    SdUiApp *ui = (SdUiApp *)data;
    const char *name = gtk_entry_get_text(GTK_ENTRY(ui->profile_entry));
    if (!name || !name[0]) {
        set_status(ui, "Enter a profile name first");
        return;
    }
    const char *bt = gtk_combo_box_get_active_id(GTK_COMBO_BOX(ui->bt_auto_combo));
    if (bt && strcmp(bt, "__none__") == 0) bt = "";
    SdStrBuf sb;
    sd_sb_init(&sb);
    sd_sb_append(&sb, "{\"cmd\":\"profile_save\",\"name\":");
    sd_sb_append_json_str(&sb, name);
    sd_sb_append(&sb, ",\"auto_apply_bt_device\":");
    sd_sb_append_json_str(&sb, bt ? bt : "");
    sd_sb_append(&sb, "}\n");
    send_async_cmd(ui, sb.data, true);
    sd_sb_free(&sb);
}

static void on_profile_load_clicked(GtkButton *btn, gpointer data) {
    (void)btn;
    RowCtx *rc = (RowCtx *)data;
    SdStrBuf sb;
    sd_sb_init(&sb);
    sd_sb_append(&sb, "{\"cmd\":\"profile_load\",\"name\":");
    sd_sb_append_json_str(&sb, rc->name);
    sd_sb_append(&sb, "}\n");
    send_async_cmd(rc->ui, sb.data, true);
    sd_sb_free(&sb);
}

static void on_profile_delete_clicked(GtkButton *btn, gpointer data) {
    (void)btn;
    RowCtx *rc = (RowCtx *)data;
    SdStrBuf sb;
    sd_sb_init(&sb);
    sd_sb_append(&sb, "{\"cmd\":\"profile_delete\",\"name\":");
    sd_sb_append_json_str(&sb, rc->name);
    sd_sb_append(&sb, "}\n");
    send_async_cmd(rc->ui, sb.data, true);
    sd_sb_free(&sb);
}

static void build_profiles_tab(SdUiApp *ui, const SdJsonValue *snap, const SdJsonValue *cfg) {
    clear_container(ui->profiles_box);
    const SdJsonValue *devs = sd_json_get(snap, "devices");

    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(ui->bt_auto_combo));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(ui->bt_auto_combo), "__none__", "Auto-apply BT: None");
    for (const SdJsonValue *d = devs ? devs->child : NULL; d; d = d->next) {
        if (sd_json_get_int(d, "kind", 0) == 0 && sd_json_get_bool(d, "is_bluetooth", false)) {
            gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(ui->bt_auto_combo),
                                      sd_json_get_str(d, "name", ""),
                                      sd_json_get_str(d, "description", "Bluetooth"));
        }
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(ui->bt_auto_combo), 0);

    /* Preferences Card (Color-Coded Grid vs List + Notification Ducking Guard) */
    GtkWidget *pref_hdr = gtk_label_new("Preferences & Audio Protection");
    gtk_label_set_xalign(GTK_LABEL(pref_hdr), 0.0);
    add_class(pref_hdr, "sounddeck-section-title");
    gtk_box_pack_start(GTK_BOX(ui->profiles_box), pref_hdr, FALSE, FALSE, 0);

    GtkWidget *pref_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    add_class(pref_card, "sounddeck-card");

    GtkWidget *row1 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    GtkWidget *l1 = gtk_label_new("Color-Coded Compact Grid Layout (Vertical Cards)");
    gtk_label_set_xalign(GTK_LABEL(l1), 0.0);
    GtkWidget *gsw = gtk_switch_new();
    set_a11y(gsw, "switch-grid-layout", "Grid Layout");
    gtk_switch_set_active(GTK_SWITCH(gsw), ui->grid_layout);
    g_signal_connect(gsw, "notify::active", G_CALLBACK(on_grid_switch_toggled), ui);
    gtk_box_pack_start(GTK_BOX(row1), l1, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(row1), gsw, FALSE, FALSE, 0);

    GtkWidget *row2 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    GtkWidget *l2 = gtk_label_new("Tinted Fill + Strong Outline Cards (Off = Left Stripe)");
    gtk_label_set_xalign(GTK_LABEL(l2), 0.0);
    GtkWidget *csw = gtk_switch_new();
    set_a11y(csw, "switch-card-style", "Tinted Fill Cards");
    gtk_switch_set_active(GTK_SWITCH(csw), ui->tinted_cards);
    g_signal_connect(csw, "notify::active", G_CALLBACK(on_card_style_toggled), ui);
    gtk_box_pack_start(GTK_BOX(row2), l2, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(row2), csw, FALSE, FALSE, 0);

    GtkWidget *row3 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    GtkWidget *l3 = gtk_label_new("Prevent Notification Volume Ducking (Firefox / System Alerts)");
    gtk_label_set_xalign(GTK_LABEL(l3), 0.0);
    GtkWidget *dsw = gtk_switch_new();
    set_a11y(dsw, "switch-prevent-ducking", "Prevent Notification Ducking");
    gtk_switch_set_active(GTK_SWITCH(dsw), ui->prevent_ducking);
    g_signal_connect(dsw, "notify::active", G_CALLBACK(on_duck_switch_toggled), ui);
    gtk_box_pack_start(GTK_BOX(row3), l3, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(row3), dsw, FALSE, FALSE, 0);

    GtkWidget *row4 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    GtkWidget *l4 = gtk_label_new("Start SoundDeck on Login (Background Tray)");
    gtk_label_set_xalign(GTK_LABEL(l4), 0.0);
    GtkWidget *asw = gtk_switch_new();
    set_a11y(asw, "switch-login-autostart", "Start on Login");
    gtk_switch_set_active(GTK_SWITCH(asw), sd_autostart_is_enabled());
    g_signal_connect(asw, "notify::active", G_CALLBACK(on_autostart_switch_toggled), ui);
    gtk_box_pack_start(GTK_BOX(row4), l4, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(row4), asw, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(pref_card), row1, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(pref_card), row2, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(pref_card), row3, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(pref_card), row4, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(ui->profiles_box), pref_card, FALSE, FALSE, 0);

    /* Assignable Device Colors Card */
    GtkWidget *col_hdr = gtk_label_new("Speaker & Mic Color Coding");
    gtk_label_set_xalign(GTK_LABEL(col_hdr), 0.0);
    add_class(col_hdr, "sounddeck-section-title");
    gtk_box_pack_start(GTK_BOX(ui->profiles_box), col_hdr, FALSE, FALSE, 0);

    const char *color_ids[] = {"auto", "blue", "purple", "green", "amber", "red", "teal", NULL};
    const char *color_labels[] = {"Auto (By Type)", "Blue", "Purple", "Green", "Amber", "Red", "Teal", NULL};
    for (const SdJsonValue *d = devs ? devs->child : NULL; d; d = d->next) {
        const char *dname = sd_json_get_str(d, "name", "");
        const char *ddesc = sd_json_get_str(d, "description", dname);
        bool is_virt = sd_json_get_bool(d, "is_virtual", false);
        bool is_bt = sd_json_get_bool(d, "is_bluetooth", false);
        int kind = sd_json_get_int(d, "kind", 0);
        const char *resolved = resolve_color_name(cfg, devs, dname, is_bt, is_virt, kind);

        const char *assigned = "auto";
        const SdJsonValue *dcols = sd_json_get(cfg, "device_colors");
        for (const SdJsonValue *dc = dcols ? dcols->child : NULL; dc; dc = dc->next) {
            if (strcmp(sd_json_get_str(dc, "device_name", ""), dname) == 0) {
                assigned = sd_json_get_str(dc, "color", "auto");
                break;
            }
        }

        GtkWidget *ccard = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
        add_class(ccard, "sounddeck-card");
        apply_card_color(ui, ccard, resolved);
        GtkWidget *clbl = gtk_label_new(is_virt ? "SoundDeck Multi-Output" : ddesc);
        gtk_label_set_xalign(GTK_LABEL(clbl), 0.0);
        GtkWidget *ccombo = gtk_combo_box_text_new();
        for (int ci = 0; color_ids[ci]; ci++) {
            gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(ccombo), color_ids[ci], color_labels[ci]);
        }
        gtk_combo_box_set_active_id(GTK_COMBO_BOX(ccombo), assigned);
        RowCtx *rc_c = g_new0(RowCtx, 1);
        rc_c->ui = ui; snprintf(rc_c->name, sizeof(rc_c->name), "%s", dname);
        g_signal_connect_data(ccombo, "changed", G_CALLBACK(on_device_color_changed), rc_c, on_row_ctx_destroy, 0);
        g_signal_connect(ccombo, "notify::popup-shown", G_CALLBACK(on_combo_popup_notify), ui);
        gtk_box_pack_start(GTK_BOX(ccard), clbl, TRUE, TRUE, 0);
        gtk_box_pack_start(GTK_BOX(ccard), ccombo, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(ui->profiles_box), ccard, FALSE, FALSE, 0);
    }

    /* Fallback Priority Section */
    GtkWidget *phdr_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *phdr = gtk_label_new("Fallback Speaker Priority Order");
    gtk_label_set_xalign(GTK_LABEL(phdr), 0.0);
    add_class(phdr, "sounddeck-section-title");
    GtkWidget *apply_btn = gtk_button_new_with_label("Apply Priority Now");
    set_a11y(apply_btn, "btn-priority-apply", "Apply Priority Now");
    g_signal_connect(apply_btn, "clicked", G_CALLBACK(on_priority_apply_clicked), ui);
    gtk_box_pack_start(GTK_BOX(phdr_box), phdr, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(phdr_box), apply_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(ui->profiles_box), phdr_box, FALSE, FALSE, 0);

    char list[SD_MAX_DEVICES][SD_MAX_NAME_LEN];
    int n = 0;
    collect_merged_priority(cfg, devs, list, &n);
    for (int i = 0; i < n; i++) {
        const char *label = list[i];
        bool is_bt = false;
        for (const SdJsonValue *d = devs ? devs->child : NULL; d; d = d->next) {
            if (strcmp(sd_json_get_str(d, "name", ""), list[i]) == 0) {
                label = sd_json_get_str(d, "description", list[i]);
                is_bt = sd_json_get_bool(d, "is_bluetooth", false);
                break;
            }
        }
        GtkWidget *card = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
        add_class(card, "sounddeck-card");
        apply_card_color(ui, card, resolve_color_name(cfg, devs, list[i], is_bt, false, 0));
        char rank_buf[320];
        snprintf(rank_buf, sizeof(rank_buf), "#%d  %.280s", i + 1, label);
        GtkWidget *rlbl = gtk_label_new(rank_buf);
        gtk_label_set_xalign(GTK_LABEL(rlbl), 0.0);

        GtkWidget *up = gtk_button_new_from_icon_name("go-up-symbolic", GTK_ICON_SIZE_BUTTON);
        GtkWidget *dn = gtk_button_new_from_icon_name("go-down-symbolic", GTK_ICON_SIZE_BUTTON);
        gtk_widget_set_sensitive(up, i > 0);
        gtk_widget_set_sensitive(dn, i + 1 < n);

        RowCtx *rc_u = g_new0(RowCtx, 1);
        rc_u->ui = ui; rc_u->index = i;
        g_signal_connect_data(up, "clicked", G_CALLBACK(on_priority_move_up), rc_u, on_row_ctx_destroy, 0);

        RowCtx *rc_d = g_new0(RowCtx, 1);
        rc_d->ui = ui; rc_d->index = i;
        g_signal_connect_data(dn, "clicked", G_CALLBACK(on_priority_move_down), rc_d, on_row_ctx_destroy, 0);

        gtk_box_pack_start(GTK_BOX(card), rlbl, TRUE, TRUE, 0);
        gtk_box_pack_start(GTK_BOX(card), up, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(card), dn, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(ui->profiles_box), card, FALSE, FALSE, 0);
    }

    /* Saved Profiles Section */
    GtkWidget *shdr = gtk_label_new("Saved Scene Profiles");
    gtk_label_set_xalign(GTK_LABEL(shdr), 0.0);
    add_class(shdr, "sounddeck-section-title");
    gtk_box_pack_start(GTK_BOX(ui->profiles_box), shdr, FALSE, FALSE, 0);

    const SdJsonValue *profs = sd_json_get(cfg, "profiles");
    if (!profs || !profs->child) {
        GtkWidget *empty = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
        add_class(empty, "sounddeck-card");
        GtkWidget *el = gtk_label_new("No saved profiles yet. Save your current setup above.");
        add_class(el, "sounddeck-dim");
        gtk_box_pack_start(GTK_BOX(empty), el, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(ui->profiles_box), empty, FALSE, FALSE, 0);
    } else {
        for (const SdJsonValue *p = profs->child; p; p = p->next) {
            const char *pname = sd_json_get_str(p, "name", "");
            const char *bt = sd_json_get_str(p, "auto_apply_bt_device", "");
            bool multi = sd_json_get_bool(p, "multi_output_enabled", false);

            GtkWidget *card = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
            add_class(card, "sounddeck-card");
            apply_card_color(ui, card, multi ? "green" : "purple");

            GtkWidget *tbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
            GtkWidget *pl = gtk_label_new(pname);
            gtk_label_set_xalign(GTK_LABEL(pl), 0.0);
            add_class(pl, "sounddeck-title");
            char meta[256];
            snprintf(meta, sizeof(meta), "%s%s%.160s",
                     multi ? "Multi-Output Scene" : "Single Output",
                     bt[0] ? " • Auto-apply BT: " : "",
                     bt[0] ? bt : "");
            GtkWidget *ml = gtk_label_new(meta);
            gtk_label_set_xalign(GTK_LABEL(ml), 0.0);
            add_class(ml, "sounddeck-dim");
            gtk_box_pack_start(GTK_BOX(tbox), pl, FALSE, FALSE, 0);
            gtk_box_pack_start(GTK_BOX(tbox), ml, FALSE, FALSE, 0);

            GtkWidget *lbtn = gtk_button_new_with_label("Load");
            add_class(lbtn, "suggested-action");
            GtkWidget *dbtn = gtk_button_new_from_icon_name("user-trash-symbolic", GTK_ICON_SIZE_BUTTON);

            RowCtx *rc_l = g_new0(RowCtx, 1);
            rc_l->ui = ui; snprintf(rc_l->name, sizeof(rc_l->name), "%s", pname);
            g_signal_connect_data(lbtn, "clicked", G_CALLBACK(on_profile_load_clicked), rc_l, on_row_ctx_destroy, 0);

            RowCtx *rc_x = g_new0(RowCtx, 1);
            rc_x->ui = ui; snprintf(rc_x->name, sizeof(rc_x->name), "%s", pname);
            g_signal_connect_data(dbtn, "clicked", G_CALLBACK(on_profile_delete_clicked), rc_x, on_row_ctx_destroy, 0);

            gtk_box_pack_start(GTK_BOX(card), tbox, TRUE, TRUE, 0);
            gtk_box_pack_start(GTK_BOX(card), lbtn, FALSE, FALSE, 0);
            gtk_box_pack_start(GTK_BOX(card), dbtn, FALSE, FALSE, 0);
            gtk_box_pack_start(GTK_BOX(ui->profiles_box), card, FALSE, FALSE, 0);
        }
    }
}

/* ---------------- Async Snapshot Refresh & Seq Auto-Refresh ---------------- */

static void on_snapshot_done(GObject *src, GAsyncResult *res, gpointer data) {
    (void)src;
    AsyncIpcReq *req = (AsyncIpcReq *)data;
    SdUiApp *ui = req->ui;
    ui->refresh_in_flight = false;
    char *resp = (char *)g_task_propagate_pointer(G_TASK(res), NULL);
    if (ui->destroyed) { free(resp); return; }
    if (!resp) {
        set_status(ui, "Waiting for sounddeckd daemon...");
        return;
    }
    SdJsonValue *root = sd_json_parse(resp);
    free(resp);
    if (!root || !sd_json_get_bool(root, "ok", false)) {
        sd_json_free(root);
        set_status(ui, "Failed to read PipeWire snapshot");
        return;
    }
    if (ui->last_state) sd_json_free(ui->last_state);
    ui->last_state = root;
    ui->last_seq = (uint64_t)sd_json_get_num(root, "seq", (double)ui->last_seq);

    const SdJsonValue *snap = sd_json_get(root, "snapshot");
    const SdJsonValue *cfg = sd_json_get(root, "config");

    ui->grid_layout = (strcmp(sd_json_get_str(cfg, "ui_layout", "list"), "grid") == 0);
    ui->tinted_cards = (strcmp(sd_json_get_str(cfg, "card_style", "tinted"), "accent") != 0);
    ui->prevent_ducking = sd_json_get_bool(cfg, "prevent_ducking", false);
    if (ui->layout_btn) {
        gtk_button_set_image(GTK_BUTTON(ui->layout_btn),
                             gtk_image_new_from_icon_name(
                                 ui->grid_layout ? "view-list-symbolic" : "view-grid-symbolic",
                                 GTK_ICON_SIZE_BUTTON));
    }

    ui->suppressing_signals = true;
    build_apps_tab(ui, snap, cfg);
    build_multi_tab(ui, snap, cfg);
    build_profiles_tab(ui, snap, cfg);
    ui->suppressing_signals = false;

    gtk_widget_show_all(ui->apps_box);
    gtk_widget_show_all(ui->multi_box);
    gtk_widget_show_all(ui->profiles_box);
}

static void refresh_ui(SdUiApp *ui) {
    if (!ui || ui->destroyed || ui->refresh_in_flight) return;
    ui->refresh_in_flight = true;
    AsyncIpcReq *req = g_new0(AsyncIpcReq, 1);
    req->ui = ui_ref(ui);
    req->payload = strdup("{\"cmd\":\"snapshot\"}\n");
    GTask *task = g_task_new(NULL, NULL, on_snapshot_done, req);
    g_task_set_task_data(task, req, async_req_free);
    g_task_run_in_thread(task, ipc_worker_thread);
    g_object_unref(task);
}

static gboolean on_idle_refresh(gpointer data) {
    SdUiApp *ui = (SdUiApp *)data;
    ui->refresh_idle_id = 0;
    refresh_ui(ui);
    return G_SOURCE_REMOVE;
}

static void schedule_refresh(SdUiApp *ui) {
    if (!ui || ui->destroyed || ui->refresh_idle_id > 0) return;
    ui->refresh_idle_id = g_idle_add(on_idle_refresh, ui);
}

static void on_seq_done(GObject *src, GAsyncResult *res, gpointer data) {
    (void)src;
    AsyncIpcReq *req = (AsyncIpcReq *)data;
    SdUiApp *ui = req->ui;
    ui->seq_in_flight = false;
    char *resp = (char *)g_task_propagate_pointer(G_TASK(res), NULL);
    if (!ui->destroyed && resp) {
        SdJsonValue *r = sd_json_parse(resp);
        if (r) {
            uint64_t seq = (uint64_t)sd_json_get_num(r, "seq", (double)ui->last_seq);
            sd_json_free(r);
            if (seq != ui->last_seq && !ui->user_interacting) {
                schedule_refresh(ui);
            }
        }
    }
    free(resp);
}

static gboolean on_poll_seq_timer(gpointer data) {
    SdUiApp *ui = (SdUiApp *)data;
    if (ui->destroyed || ui->user_interacting || ui->refresh_idle_id > 0 ||
        ui->refresh_in_flight || ui->seq_in_flight) {
        return G_SOURCE_CONTINUE;
    }
    ui->seq_in_flight = true;
    AsyncIpcReq *req = g_new0(AsyncIpcReq, 1);
    req->ui = ui_ref(ui);
    req->payload = strdup("{\"cmd\":\"seq\"}\n");
    GTask *task = g_task_new(NULL, NULL, on_seq_done, req);
    g_task_set_task_data(task, req, async_req_free);
    g_task_run_in_thread(task, ipc_worker_thread);
    g_object_unref(task);
    return G_SOURCE_CONTINUE;
}

static void on_refresh_clicked(GtkButton *btn, gpointer data) {
    (void)btn;
    schedule_refresh((SdUiApp *)data);
    set_status((SdUiApp *)data, "Refreshing PipeWire state...");
}

static void apply_quick_mode_ui(SdUiApp *ui) {
    if (!ui || ui->destroyed) return;
    if (ui->header_switcher) {
        gtk_widget_set_visible(ui->header_switcher, !ui->quick_mode);
    }
    if (ui->layout_btn) {
        gtk_widget_set_visible(ui->layout_btn, !ui->quick_mode);
    }
    if (ui->quick_mode) {
        gtk_stack_set_visible_child_name(GTK_STACK(ui->stack), "apps");
        gtk_window_resize(GTK_WINDOW(ui->window), 440, 390);
        set_status(ui, "Quick Switch mode • Click an output or adjust active streams");
    } else {
        gtk_window_resize(GTK_WINDOW(ui->window), 860, 620);
        set_status(ui, "SoundDeck ready • Hold Ctrl on sliders for +5% steps");
    }
    if (ui->quick_btn) {
        ui->suppressing_signals = true;
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(ui->quick_btn), ui->quick_mode);
        ui->suppressing_signals = false;
    }
    if (ui->last_state) {
        const SdJsonValue *snap = sd_json_get(ui->last_state, "snapshot");
        const SdJsonValue *cfg = sd_json_get(ui->last_state, "config");
        ui->suppressing_signals = true;
        build_apps_tab(ui, snap, cfg);
        ui->suppressing_signals = false;
        gtk_widget_show_all(ui->apps_box);
    }
}

static void on_quick_btn_toggled(GtkToggleButton *btn, gpointer data) {
    SdUiApp *ui = (SdUiApp *)data;
    if (ui->suppressing_signals) return;
    ui->quick_mode = gtk_toggle_button_get_active(btn);
    apply_quick_mode_ui(ui);
}

static void add_faq_card(GtkWidget *box, const char *q, const char *a) {
    GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    add_class(card, "sounddeck-card");
    GtkWidget *qlbl = gtk_label_new(q);
    add_class(qlbl, "sounddeck-section-title");
    gtk_label_set_line_wrap(GTK_LABEL(qlbl), TRUE);
    gtk_label_set_xalign(GTK_LABEL(qlbl), 0.0);
    GtkWidget *albl = gtk_label_new(a);
    add_class(albl, "sounddeck-dim");
    gtk_label_set_line_wrap(GTK_LABEL(albl), TRUE);
    gtk_label_set_xalign(GTK_LABEL(albl), 0.0);
    gtk_label_set_selectable(GTK_LABEL(albl), TRUE);
    gtk_box_pack_start(GTK_BOX(card), qlbl, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(card), albl, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), card, FALSE, FALSE, 0);
}

static void show_help_dialog(SdUiApp *ui) {
    if (!ui || ui->destroyed) return;
    sd_log_write(SD_LOG_INFO, "ui", "opened Help & FAQs dialog");
    GtkWidget *dlg = gtk_dialog_new_with_buttons(
        "SoundDeck Help & FAQs",
        GTK_WINDOW(ui->window),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        "Close", GTK_RESPONSE_CLOSE,
        NULL);
    gtk_window_set_default_size(GTK_WINDOW(dlg), 620, 520);

    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
    GtkWidget *sc = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sc), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_vexpand(sc, TRUE);

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    add_class(box, "sounddeck-page");

    GtkWidget *banner = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    add_class(banner, "sounddeck-banner");
    GtkWidget *btitle = gtk_label_new("SoundDeck Quick Guide & Frequently Asked Questions");
    add_class(btitle, "sounddeck-section-title");
    gtk_label_set_xalign(GTK_LABEL(btitle), 0.0);
    GtkWidget *bsub = gtk_label_new("Online docs & troubleshooting: https://north-abyss.github.io/SoundDeck/faq.html");
    add_class(bsub, "sounddeck-dim");
    gtk_label_set_xalign(GTK_LABEL(bsub), 0.0);
    gtk_label_set_selectable(GTK_LABEL(bsub), TRUE);
    gtk_box_pack_start(GTK_BOX(banner), btitle, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(banner), bsub, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), banner, FALSE, FALSE, 0);

    add_faq_card(box,
        "1. Play ONLY one app (e.g. Music Player) on multiple Bluetooth/wired speakers while watching Anime",
        "Step 1: Open the Multi-Output tab, check all Bluetooth/wired speakers you want for music, and turn Multi-Output ON.\n"
        "Step 2: Open Apps & Routing. Keep your Music Player set to 'SoundDeck Multi-Output'.\n"
        "Step 3: Change your Anime browser/player (e.g. Firefox/VLC) dropdown to 'Built-in Audio' (or your own headset), and optionally click 'Set Default' on your own speaker.");

    add_faq_card(box,
        "2. I checked a 2nd or 3rd Bluetooth speaker in Multi-Output, why didn't it play?",
        "Toggling a checkbox while Multi-Output is active now automatically restarts the combine bus with all checked speakers. "
        "If a Bluetooth headset is still silent:\n"
        "- Verify its volume is above 0% and unmuted under Outputs & Microphones.\n"
        "- Ensure the headset is in A2DP playback mode (not HFP/Hands-Free call mode) in GNOME Settings.\n"
        "- Export diagnostic logs from the top-right Menu button to inspect pw-loopback worker PIDs.");

    add_faq_card(box,
        "3. How do I remove echo between Wired Speakers and Bluetooth Headphones?",
        "Keep Bluetooth devices at 0 ms delay, and drag the Wired Speaker delay slider to ~180–250 ms until both sound in sync. "
        "Hold Ctrl while dragging or scrolling a slider to snap in 25 ms steps.");

    add_faq_card(box,
        "4. How do I quickly switch audio or export diagnostic logs?",
        "Use the Quick-Switch button (or Top-Bar Tray icon) for a compact mini player, or open the top-right Menu button to export/copy full sounddeckd + UI logs.");

    gtk_container_add(GTK_CONTAINER(sc), box);
    gtk_box_pack_start(GTK_BOX(content), sc, TRUE, TRUE, 0);
    gtk_widget_show_all(dlg);
    gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
}

static void on_help_clicked(GtkButton *btn, gpointer data) {
    (void)btn;
    SdUiApp *ui = (SdUiApp *)data;
    if (ui && ui->menu_popover) gtk_popover_popdown(GTK_POPOVER(ui->menu_popover));
    show_help_dialog(ui);
}

static void on_logs_done(GObject *src, GAsyncResult *res, gpointer data) {
    (void)src;
    AsyncIpcReq *req = (AsyncIpcReq *)data;
    SdUiApp *ui = req->ui;
    bool to_clipboard = req->refresh_after;
    char *raw = g_task_propagate_pointer(G_TASK(res), NULL);
    if (!ui || ui->destroyed) {
        free(raw);
        return;
    }

    SdStrBuf report;
    sd_sb_init(&report);
    sd_sb_append(&report, "=== SoundDeck Diagnostic Logs ===\n");
    sd_sb_appendf(&report, "Layout: %s | Card Style: %s | Prevent Ducking: %s\n\n",
                  ui->grid_layout ? "grid" : "list",
                  ui->tinted_cards ? "tinted" : "accent",
                  ui->prevent_ducking ? "true" : "false");

    sd_sb_append(&report, "--- sounddeckd Logs ---\n");
    if (raw) {
        SdJsonValue *root = sd_json_parse(raw);
        const char *dlogs = root ? sd_json_get_str(root, "logs", "") : "";
        sd_sb_append(&report, (dlogs && dlogs[0]) ? dlogs : "(no daemon logs recorded yet)\n");
        if (root) sd_json_free(root);
        free(raw);
    } else {
        sd_sb_append(&report, "(unable to reach sounddeckd socket)\n");
    }

    sd_sb_append(&report, "\n--- sounddeck-ui Logs ---\n");
    char *uilog = sd_log_dump_alloc();
    sd_sb_append(&report, (uilog && uilog[0]) ? uilog : "(no UI logs recorded yet)\n");
    free(uilog);

    if (to_clipboard) {
        GtkClipboard *cb = gtk_clipboard_get(GDK_SELECTION_CLIPBOARD);
        gtk_clipboard_set_text(cb, report.data, -1);
        set_status(ui, "Diagnostic logs copied to clipboard");
        sd_sb_free(&report);
        return;
    }

    GtkWidget *fc = gtk_file_chooser_dialog_new(
        "Export SoundDeck Diagnostic Logs",
        GTK_WINDOW(ui->window),
        GTK_FILE_CHOOSER_ACTION_SAVE,
        "Cancel", GTK_RESPONSE_CANCEL,
        "Save", GTK_RESPONSE_ACCEPT,
        NULL);
    gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(fc), TRUE);
    gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(fc), "sounddeck-logs.txt");
    if (gtk_dialog_run(GTK_DIALOG(fc)) == GTK_RESPONSE_ACCEPT) {
        char *path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(fc));
        if (path) {
            FILE *f = fopen(path, "w");
            if (f) {
                fputs(report.data, f);
                fclose(f);
                set_status(ui, "Diagnostic logs exported");
                sd_log_write(SD_LOG_INFO, "ui", "exported logs to %s", path);
            } else {
                set_status(ui, "Failed to write log file");
            }
            g_free(path);
        }
    }
    gtk_widget_destroy(fc);
    sd_sb_free(&report);
}

static void request_logs_and_export(SdUiApp *ui, bool to_clipboard) {
    if (!ui || ui->destroyed) return;
    if (ui->menu_popover) gtk_popover_popdown(GTK_POPOVER(ui->menu_popover));
    AsyncIpcReq *req = g_new0(AsyncIpcReq, 1);
    req->ui = ui_ref(ui);
    req->payload = strdup("{\"cmd\":\"logs\"}\n");
    req->refresh_after = to_clipboard;
    GTask *task = g_task_new(NULL, NULL, on_logs_done, req);
    g_task_set_task_data(task, req, async_req_free);
    g_task_run_in_thread(task, ipc_worker_thread);
    g_object_unref(task);
}

static void on_export_logs_clicked(GtkButton *btn, gpointer data) {
    (void)btn;
    request_logs_and_export((SdUiApp *)data, false);
}

static void on_copy_logs_clicked(GtkButton *btn, gpointer data) {
    (void)btn;
    request_logs_and_export((SdUiApp *)data, true);
}

static void on_bg_btn_toggled(GtkToggleButton *btn, gpointer data) {
    SdUiApp *ui = (SdUiApp *)data;
    if (ui->suppressing_signals) return;
    sd_window_set_background_mode(ui->window, gtk_toggle_button_get_active(btn));
}

static gboolean on_window_delete(GtkWidget *w, GdkEvent *ev, gpointer data) {
    (void)ev;
    SdUiApp *ui = (SdUiApp *)data;
    if (ui && ui->background_mode) {
        gtk_widget_hide(w);
        return TRUE;
    }
    return FALSE;
}

static void on_window_destroy(GtkWidget *w, gpointer data) {
    (void)w;
    SdUiApp *ui = (SdUiApp *)data;
    ui->destroyed = true;
    if (ui->app_held && ui->app) {
        g_application_release(G_APPLICATION(ui->app));
        ui->app_held = false;
    }
    if (ui->vol_timer_id > 0) { g_source_remove(ui->vol_timer_id); ui->vol_timer_id = 0; }
    if (ui->delay_timer_id > 0) { g_source_remove(ui->delay_timer_id); ui->delay_timer_id = 0; }
    if (ui->refresh_idle_id > 0) { g_source_remove(ui->refresh_idle_id); ui->refresh_idle_id = 0; }
    if (ui->poll_timer_id > 0) { g_source_remove(ui->poll_timer_id); ui->poll_timer_id = 0; }
    ui_unref(ui);
}

void sd_window_set_quick_mode(GtkWidget *win, bool quick) {
    SdUiApp *ui = win ? (SdUiApp *)g_object_get_data(G_OBJECT(win), "sd-ui") : NULL;
    if (!ui || ui->destroyed) return;
    if (ui->quick_mode != quick) {
        ui->quick_mode = quick;
        apply_quick_mode_ui(ui);
    }
}

void sd_window_set_background_mode(GtkWidget *win, bool background) {
    SdUiApp *ui = win ? (SdUiApp *)g_object_get_data(G_OBJECT(win), "sd-ui") : NULL;
    if (!ui || ui->destroyed) return;
    ui->background_mode = background;
    if (background && !ui->app_held && ui->app) {
        g_application_hold(G_APPLICATION(ui->app));
        ui->app_held = true;
    } else if (!background && ui->app_held && ui->app) {
        g_application_release(G_APPLICATION(ui->app));
        ui->app_held = false;
    }
    if (ui->bg_btn) {
        ui->suppressing_signals = true;
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(ui->bg_btn), background);
        ui->suppressing_signals = false;
    }
    set_status(ui, background
        ? "Background mode ON • Closing window hides it for instant reopen"
        : "Background mode OFF • Closing window exits UI (sounddeckd stays running)");
}

static GtkWidget *wrap_scrolled(GtkWidget *inner) {
    GtkWidget *sc = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sc), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(sc), inner);
    return sc;
}

GtkWidget *sd_create_main_window(GtkApplication *app, const char *socket_override) {
    SdUiApp *ui = g_new0(SdUiApp, 1);
    ui->app = app;
    ui->ref_count = 1;
    ui->tinted_cards = true;
    ui->outputs_expanded = true;
    ui->inputs_expanded = true;
    if (socket_override && socket_override[0]) {
        snprintf(ui->socket_path, sizeof(ui->socket_path), "%s", socket_override);
    }

    ui->window = gtk_application_window_new(app);
    g_object_set_data(G_OBJECT(ui->window), "sd-ui", ui);
    gtk_window_set_title(GTK_WINDOW(ui->window), "SoundDeck");
    gtk_window_set_default_size(GTK_WINDOW(ui->window), 860, 620);
    GtkIconTheme *icon_theme = gtk_icon_theme_get_default();
    const char *icon_name = (icon_theme && gtk_icon_theme_has_icon(icon_theme, "sounddeck"))
                                ? "sounddeck"
                                : "multimedia-volume-control";
    gtk_window_set_default_icon_name(icon_name);
    gtk_window_set_icon_name(GTK_WINDOW(ui->window), icon_name);
    g_signal_connect(ui->window, "delete-event", G_CALLBACK(on_window_delete), ui);
    g_signal_connect(ui->window, "destroy", G_CALLBACK(on_window_destroy), ui);

    ui->stack = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(ui->stack), GTK_STACK_TRANSITION_TYPE_SLIDE_LEFT_RIGHT);

    GtkWidget *hbar = gtk_header_bar_new();
    gtk_header_bar_set_show_close_button(GTK_HEADER_BAR(hbar), TRUE);
    GtkWidget *switcher = gtk_stack_switcher_new();
    ui->header_switcher = switcher;
    gtk_stack_switcher_set_stack(GTK_STACK_SWITCHER(switcher), GTK_STACK(ui->stack));
    add_class(switcher, "sounddeck-header-switcher");
    set_a11y(switcher, "stack-switcher", "View Switcher");
    gtk_header_bar_set_custom_title(GTK_HEADER_BAR(hbar), switcher);

    GtkWidget *refresh_btn = gtk_button_new_from_icon_name("view-refresh-symbolic", GTK_ICON_SIZE_BUTTON);
    gtk_widget_set_tooltip_text(refresh_btn, "Refresh audio devices & streams");
    set_a11y(refresh_btn, "btn-refresh", "Refresh");
    g_signal_connect(refresh_btn, "clicked", G_CALLBACK(on_refresh_clicked), ui);
    gtk_header_bar_pack_start(GTK_HEADER_BAR(hbar), refresh_btn);

    ui->layout_btn = gtk_button_new_from_icon_name("view-grid-symbolic", GTK_ICON_SIZE_BUTTON);
    gtk_widget_set_tooltip_text(ui->layout_btn, "Switch List / Color-Coded Grid Layout");
    set_a11y(ui->layout_btn, "btn-layout-toggle", "Toggle Grid Layout");
    g_signal_connect(ui->layout_btn, "clicked", G_CALLBACK(on_layout_toggle_clicked), ui);
    ui->quick_btn = gtk_toggle_button_new();
    gtk_button_set_image(GTK_BUTTON(ui->quick_btn),
                         gtk_image_new_from_icon_name("view-restore-symbolic", GTK_ICON_SIZE_BUTTON));
    gtk_widget_set_tooltip_text(ui->quick_btn, "Quick Switch (Compact Mini Player)");
    set_a11y(ui->quick_btn, "btn-quick-mode", "Quick Switch Mode");
    g_signal_connect(ui->quick_btn, "toggled", G_CALLBACK(on_quick_btn_toggled), ui);

    ui->bg_btn = gtk_toggle_button_new();
    gtk_button_set_image(GTK_BUTTON(ui->bg_btn),
                         gtk_image_new_from_icon_name("go-bottom-symbolic", GTK_ICON_SIZE_BUTTON));
    gtk_widget_set_tooltip_text(ui->bg_btn, "Keep UI Running in Background on Close");
    set_a11y(ui->bg_btn, "btn-bg-mode", "Background Mode");
    g_signal_connect(ui->bg_btn, "toggled", G_CALLBACK(on_bg_btn_toggled), ui);

    GtkWidget *help_btn = gtk_button_new_from_icon_name("help-browser-symbolic", GTK_ICON_SIZE_BUTTON);
    gtk_widget_set_tooltip_text(help_btn, "Help & FAQs — Multi-Output & Per-App Routing Guide");
    set_a11y(help_btn, "btn-help", "Help & FAQs");
    g_signal_connect(help_btn, "clicked", G_CALLBACK(on_help_clicked), ui);

    GtkWidget *menu_btn = gtk_menu_button_new();
    gtk_button_set_image(GTK_BUTTON(menu_btn),
                         gtk_image_new_from_icon_name("open-menu-symbolic", GTK_ICON_SIZE_BUTTON));
    gtk_widget_set_tooltip_text(menu_btn, "Menu: Export Logs & Help");
    set_a11y(menu_btn, "btn-menu", "Menu");

    GtkWidget *popover = gtk_popover_new(menu_btn);
    ui->menu_popover = popover;
    GtkWidget *m_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_container_set_border_width(GTK_CONTAINER(m_box), 8);

    GtkWidget *m_help = gtk_model_button_new();
    g_object_set(m_help, "text", "Help & FAQs", NULL);
    g_signal_connect(m_help, "clicked", G_CALLBACK(on_help_clicked), ui);

    GtkWidget *m_export = gtk_model_button_new();
    g_object_set(m_export, "text", "Export Diagnostic Logs...", NULL);
    g_signal_connect(m_export, "clicked", G_CALLBACK(on_export_logs_clicked), ui);

    GtkWidget *m_copy = gtk_model_button_new();
    g_object_set(m_copy, "text", "Copy Logs to Clipboard", NULL);
    g_signal_connect(m_copy, "clicked", G_CALLBACK(on_copy_logs_clicked), ui);

    gtk_box_pack_start(GTK_BOX(m_box), m_help, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(m_box), m_export, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(m_box), m_copy, FALSE, FALSE, 0);
    gtk_widget_show_all(m_box);
    gtk_container_add(GTK_CONTAINER(popover), m_box);
    gtk_menu_button_set_popover(GTK_MENU_BUTTON(menu_btn), popover);

    gtk_header_bar_pack_end(GTK_HEADER_BAR(hbar), menu_btn);
    gtk_header_bar_pack_end(GTK_HEADER_BAR(hbar), help_btn);
    gtk_header_bar_pack_end(GTK_HEADER_BAR(hbar), ui->layout_btn);
    gtk_header_bar_pack_end(GTK_HEADER_BAR(hbar), ui->quick_btn);
    gtk_header_bar_pack_end(GTK_HEADER_BAR(hbar), ui->bg_btn);

    gtk_window_set_titlebar(GTK_WINDOW(ui->window), hbar);

    /* Tab 1: Apps & Routing */
    ui->apps_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    add_class(ui->apps_box, "sounddeck-page");
    GtkWidget *tab1 = wrap_scrolled(ui->apps_box);
    set_a11y(tab1, "tab-apps", "Apps and Routing");
    gtk_stack_add_titled(GTK_STACK(ui->stack), tab1, "apps", "Apps & Routing");

    /* Tab 2: Multi-Output Share */
    GtkWidget *multi_page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    add_class(multi_page, "sounddeck-page");
    GtkWidget *banner_card = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    add_class(banner_card, "sounddeck-banner");
    ui->multi_banner = gtk_label_new("Check 2+ speakers and tune millisecond delay to eliminate Bluetooth echo.");
    gtk_label_set_line_wrap(GTK_LABEL(ui->multi_banner), TRUE);
    gtk_label_set_xalign(GTK_LABEL(ui->multi_banner), 0.0);
    ui->multi_switch = gtk_switch_new();
    set_a11y(ui->multi_switch, "switch-multi-enable", "Enable Multi-Output Share");
    g_signal_connect(ui->multi_switch, "notify::active", G_CALLBACK(on_multi_switch_toggled), ui);
    gtk_box_pack_start(GTK_BOX(banner_card), ui->multi_banner, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(banner_card), ui->multi_switch, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(multi_page), banner_card, FALSE, FALSE, 0);

    ui->multi_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_box_pack_start(GTK_BOX(multi_page), ui->multi_box, FALSE, FALSE, 0);
    GtkWidget *tab2 = wrap_scrolled(multi_page);
    set_a11y(tab2, "tab-multi", "Multi-Output Share");
    gtk_stack_add_titled(GTK_STACK(ui->stack), tab2, "multi", "Multi-Output");

    /* Tab 3: Priority & Profiles */
    GtkWidget *prof_page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    add_class(prof_page, "sounddeck-page");
    GtkWidget *save_card = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    add_class(save_card, "sounddeck-card");
    ui->profile_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(ui->profile_entry), "Scene name (e.g. DualBT)");
    set_a11y(ui->profile_entry, "entry-profile-name", "Profile Name");
    ui->bt_auto_combo = gtk_combo_box_text_new();
    GtkWidget *save_btn = gtk_button_new_with_label("Save Scene");
    add_class(save_btn, "suggested-action");
    set_a11y(save_btn, "btn-profile-save", "Save Scene");
    g_signal_connect(save_btn, "clicked", G_CALLBACK(on_profile_save_clicked), ui);
    gtk_box_pack_start(GTK_BOX(save_card), ui->profile_entry, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(save_card), ui->bt_auto_combo, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(save_card), save_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(prof_page), save_card, FALSE, FALSE, 0);

    ui->profiles_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_box_pack_start(GTK_BOX(prof_page), ui->profiles_box, FALSE, FALSE, 0);
    GtkWidget *tab3 = wrap_scrolled(prof_page);
    set_a11y(tab3, "tab-profiles", "Priority and Profiles");
    gtk_stack_add_titled(GTK_STACK(ui->stack), tab3, "profiles", "Priority & Profiles");

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_box_pack_start(GTK_BOX(root), ui->stack, TRUE, TRUE, 0);

    GtkWidget *footer = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_set_margin_start(footer, 18);
    gtk_widget_set_margin_end(footer, 18);
    gtk_widget_set_margin_top(footer, 4);
    gtk_widget_set_margin_bottom(footer, 8);
    ui->status_label = gtk_label_new("SoundDeck ready • Hold Ctrl on sliders for +5% steps");
    gtk_label_set_xalign(GTK_LABEL(ui->status_label), 0.0);
    add_class(ui->status_label, "sounddeck-dim");
    set_a11y(ui->status_label, "status-label", "Status");
    gtk_box_pack_start(GTK_BOX(footer), ui->status_label, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(root), footer, FALSE, FALSE, 0);

    gtk_container_add(GTK_CONTAINER(ui->window), root);
    refresh_ui(ui);
    ui->poll_timer_id = g_timeout_add(750, on_poll_seq_timer, ui);
    return ui->window;
}
