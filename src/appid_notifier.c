#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <dbus/dbus.h>


#define ORIG_SERVICE_NAME_PREFIX "org.kde.StatusNotifierItem-%d-%d"
#define NEW_SERVICE_NAME_PREFIX "%s.StatusNotifierItem-%d-%d"
#define MAX_SERVICE_NAME_LEN 256

static dbus_bool_t (*real_send_with_reply)(DBusConnection *, DBusMessage *, DBusPendingCall **, int) = NULL;


__attribute__((constructor))
static void init(void) {
    real_send_with_reply = dlsym(RTLD_NEXT, "dbus_connection_send_with_reply");
}

static int get_new_notifier_item_name(const char *name, char *buffer, size_t buffer_size) {
    if (!name || !buffer || buffer_size == 0) {
        return 0;
    }

    const char* flatpak_id = getenv("FLATPAK_ID");
    if (!flatpak_id || !*flatpak_id) {
        fprintf(stderr, "[HOOK] FLATPAK_ID is not set\n");
        return 0;
    }

    int pid, counter;
    if (sscanf(name, ORIG_SERVICE_NAME_PREFIX, &pid, &counter) != 2) {
        return 0;
    }

    int written = snprintf(buffer, buffer_size, NEW_SERVICE_NAME_PREFIX, flatpak_id, pid, counter);
    return (written > 0 && (size_t)written < buffer_size) ? 1 : 0;
}

static int is_status_notifier_service(const char *name) {
    if (!name) {
        return 0;
    }

    int pid, counter;
    return sscanf(name, ORIG_SERVICE_NAME_PREFIX, &pid, &counter) == 2;
}

static DBusMessage *create_modified_message(DBusMessage *original) {
    return dbus_message_new_method_call(
        dbus_message_get_destination(original),
        dbus_message_get_path(original),
        dbus_message_get_interface(original),
        dbus_message_get_member(original)
    );
}

static dbus_bool_t handle_register_notifier(DBusConnection *conn, DBusMessage *msg,
                                            DBusPendingCall **pending, int timeout) {
    DBusMessageIter iter;
    const char *original_name = NULL;

    if (dbus_message_iter_init(msg, &iter) && 
        dbus_message_iter_get_arg_type(&iter) == DBUS_TYPE_STRING) {
        dbus_message_iter_get_basic(&iter, &original_name);
    }

    if (!is_status_notifier_service(original_name)) {
        return real_send_with_reply(conn, msg, pending, timeout);
    }

    char new_name[MAX_SERVICE_NAME_LEN];
    if (!get_new_notifier_item_name(original_name, new_name, sizeof(new_name))) {
        return real_send_with_reply(conn, msg, pending, timeout);
    }
    printf("[HOOK] RegisterStatusNotifierItem: %s -> %s\n", original_name, new_name);

    DBusMessage *new_msg = create_modified_message(msg);
    if (!new_msg) {
        return real_send_with_reply(conn, msg, pending, timeout);
    }

    const char *p = new_name;
    dbus_message_append_args(new_msg, DBUS_TYPE_STRING, &p, DBUS_TYPE_INVALID);
    dbus_bool_t result = real_send_with_reply(conn, new_msg, pending, timeout);
    dbus_message_unref(new_msg);
    return result;
}

static dbus_bool_t handle_request_name(DBusConnection *conn, DBusMessage *msg,
                                        DBusPendingCall **pending, int timeout) {
    DBusMessageIter iter;
    const char *original_name = NULL;
    dbus_uint32_t flags = 0;

    if (dbus_message_iter_init(msg, &iter) && 
        dbus_message_iter_get_arg_type(&iter) == DBUS_TYPE_STRING) {
        dbus_message_iter_get_basic(&iter, &original_name);

        if (dbus_message_iter_next(&iter) && 
            dbus_message_iter_get_arg_type(&iter) == DBUS_TYPE_UINT32) {
            dbus_message_iter_get_basic(&iter, &flags);
        }
    }

    if (!is_status_notifier_service(original_name)) {
        return real_send_with_reply(conn, msg, pending, timeout);
    }

    char new_name[MAX_SERVICE_NAME_LEN];
    if (!get_new_notifier_item_name(original_name, new_name, sizeof(new_name))) {
        return real_send_with_reply(conn, msg, pending, timeout);
    }
    printf("[HOOK] RequestName: %s -> %s (flags: %u)\n", original_name, new_name, flags);

    DBusMessage *new_msg = create_modified_message(msg);
    if (!new_msg) {
        return real_send_with_reply(conn, msg, pending, timeout);
    }

    const char *p = new_name;
    dbus_message_append_args(new_msg, 
                             DBUS_TYPE_STRING, &p,
                             DBUS_TYPE_UINT32, &flags,
                             DBUS_TYPE_INVALID);

    dbus_bool_t result = real_send_with_reply(conn, new_msg, pending, timeout);
    dbus_message_unref(new_msg);
    return result;
}

dbus_bool_t dbus_connection_send_with_reply(DBusConnection *conn, DBusMessage *msg,
                                            DBusPendingCall **pending, int timeout) {
    if (!msg) {
        return real_send_with_reply(conn, msg, pending, timeout);
    }

    const char *iface = dbus_message_get_interface(msg);
    const char *member = dbus_message_get_member(msg);
    if (!iface || !member) {
        return real_send_with_reply(conn, msg, pending, timeout);
    }

    if (strcmp(iface, "org.kde.StatusNotifierWatcher") == 0 &&
        strcmp(member, "RegisterStatusNotifierItem") == 0) {
        return handle_register_notifier(conn, msg, pending, timeout);
    }

    if (strcmp(iface, "org.freedesktop.DBus") == 0 &&
        strcmp(member, "RequestName") == 0) {
        return handle_request_name(conn, msg, pending, timeout);
    }

    return real_send_with_reply(conn, msg, pending, timeout);
}
