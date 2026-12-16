#include "py_tkinter.h"

/* A standalone dialog has no registered widget callbacks. */
static zx_value mb_dispatch(zx_value context, zx_value args) {
  (void)context;
  (void)args;
  py_throw("TclError", "unknown message box callback");
  return zxv_undefined();
}

static zx_value mb_show(zx_value spec, zx_value args) {
  zx_value options;
  size_t n = tk_arg_count(args, &options);
  static const char *const keys[] = {"title",   "message", "type",  "icon",
                                     "default", "detail",  "parent"};
  if (n > 2) {
    py_throw("TypeError", "expected title, message and optional dialog options");
  }
  py_validate_keywords(options, n, keys, sizeof keys / sizeof *keys);
  zx_value parent = py_arg(args, n, 6, options, "parent", zxv_null());
  zx_value host = zxv_native("platform.tk");
  zx_value handle;
  if (py_absent(parent)) {
    handle = zxv_call2(host, zxv_number(1), zxv_bind(mb_dispatch, zxv_null()));
    zxv_call(host, zxv_list(zxv_number(2), handle, zxv_string("wm"),
                            zxv_string("withdraw"), zxv_string(".")));
  } else {
    zx_value ctx = zxv_get(parent, zxv_string("$ctx"));
    if (py_absent(ctx) || py_absent(zxv_get(parent, zxv_string("_w")))) {
      py_throw("TclError", "parent must be a Tk window");
    }
    handle = zxv_get(ctx, zxv_string("handle"));
  }
  /* Each flag and value is a separate Tcl object, including multiline text. */
  zx_value words = zxv_list(zxv_number(2), handle, zxv_string("tk_messageBox"));
  for (size_t i = 0; i < sizeof keys / sizeof *keys; ++i) {
    zx_value v = py_arg(args, n, i, options, keys[i], zxv_null());
    if ((i == 2 || i == 3) && !zxv_truth(v)) {
      v = zxv_get(spec, zxv_number((double)i - 2));
    }
    if (!py_absent(v)) {
      zx_value flag = zxv_concat(zxv_string("-"), zxv_string(keys[i]));
      zxv_set(words, zxv_number(zxv_length(words)), flag);
      zxv_set(words, zxv_number(zxv_length(words)),
              i == 6 ? zxv_get(v, zxv_string("_w")) : v);
    }
  }
  zx_value reply = zxv_call(host, words);
  if (py_absent(parent)) {
    zxv_call(host,
             zxv_list(zxv_number(2), handle, zxv_string("destroy"), zxv_string(".")));
  }
  zx_value positive = zxv_get(spec, zxv_number(2));
  if (py_absent(positive)) {
    return reply;
  }
  if (zxv_equal(zxv_get(spec, zxv_number(0)), zxv_string("yesnocancel")) &&
      zxv_equal(reply, zxv_string("cancel"))) {
    return zxv_null();
  }
  return zxv_boolean(zxv_equal(reply, positive));
}

static zx_value mb_dialog(const char *type, const char *icon, const char *positive) {
  return zxv_bind(mb_show, zxv_list(zxv_string(type), zxv_string(icon),
                                    positive ? zxv_string(positive) : zxv_null()));
}

static void zx_module_init(void) {
  zxv_export("OK", zxv_string("ok"), "string");
  zxv_export("YES", zxv_string("yes"), "string");
  zxv_export("NO", zxv_string("no"), "string");
  zxv_export("CANCEL", zxv_string("cancel"), "string");
  zxv_export("RETRY", zxv_string("retry"), "string");
  zxv_export("showinfo", mb_dialog("ok", "info", NULL),
             "(title?: string, message?: string, options?: any) => string");
  zxv_export("showwarning", mb_dialog("ok", "warning", NULL),
             "(title?: string, message?: string, options?: any) => string");
  zxv_export("showerror", mb_dialog("ok", "error", NULL),
             "(title?: string, message?: string, options?: any) => string");
  zxv_export("askquestion", mb_dialog("yesno", "question", NULL),
             "(title?: string, message?: string, options?: any) => string");
  zxv_export("askokcancel", mb_dialog("okcancel", "question", "ok"),
             "(title?: string, message?: string, options?: any) => boolean");
  zxv_export("askyesno", mb_dialog("yesno", "question", "yes"),
             "(title?: string, message?: string, options?: any) => boolean");
  zxv_export("askyesnocancel", mb_dialog("yesnocancel", "question", "yes"),
             "(title?: string, message?: string, options?: any) => boolean | null");
  zxv_export("askretrycancel", mb_dialog("retrycancel", "warning", "retry"),
             "(title?: string, message?: string, options?: any) => boolean");
}
