/*
 * uim-rime: librime bridge for uim.
 *
 * Copyright (c) 2026 su-fu
 * SPDX-License-Identifier: MIT
 *
 * The scheme side (rime.scm) drives everything: it feeds keys with
 * rime-lib-process-key and then pulls commit text, preedit and the
 * current candidate page.  No callbacks from C into scheme.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>

#include <uim/uim.h>
#include <uim/uim-scm.h>
#include <uim/dynlib.h>
#include <rime_api.h>

#ifndef RIME_DATA_DIR
#define RIME_DATA_DIR "/usr/share/rime-data"
#endif

#define MAX_SESSIONS 64

static RimeApi *api;
static int initialized;
static RimeSessionId sessions[MAX_SESSIONS];
static char user_dir[1024];
static char log_dir[1100];

static void mkdir_p(const char *path)
{
  char buf[1100];
  char *p;
  snprintf(buf, sizeof(buf), "%s", path);
  for (p = buf + 1; *p; p++) {
    if (*p == '/') {
      *p = '\0';
      mkdir(buf, 0755);
      *p = '/';
    }
  }
  mkdir(buf, 0755);
}

static RimeSessionId sid_of(uim_lisp id_)
{
  long id = uim_scm_c_int(id_);
  if (id < 0 || id >= MAX_SESSIONS)
    return 0;
  return sessions[id];
}

static uim_lisp lib_init(void)
{
  RIME_STRUCT(RimeTraits, traits);
  const char *env, *home;

  if (initialized)
    return uim_scm_t();

  api = rime_get_api();
  if (!api)
    return uim_scm_f();

  env = getenv("UIM_RIME_USER_DIR");
  home = getenv("HOME");
  if (env && *env)
    snprintf(user_dir, sizeof(user_dir), "%s", env);
  else if (getenv("XDG_CONFIG_HOME") && *getenv("XDG_CONFIG_HOME"))
    snprintf(user_dir, sizeof(user_dir), "%s/uim-rime", getenv("XDG_CONFIG_HOME"));
  else
    snprintf(user_dir, sizeof(user_dir), "%s/.config/uim-rime", home ? home : "/tmp");
  mkdir_p(user_dir);
  snprintf(log_dir, sizeof(log_dir), "%s/log", user_dir);
  mkdir_p(log_dir);

  traits.shared_data_dir = RIME_DATA_DIR;
  traits.user_data_dir = user_dir;
  traits.distribution_name = "uim-rime";
  traits.distribution_code_name = "uim-rime";
  traits.distribution_version = "0.1";
  traits.app_name = "rime.uim";
  traits.min_log_level = 2;
  traits.log_dir = log_dir;

  api->setup(&traits);
  api->initialize(&traits);
  if (api->start_maintenance(False))
    api->join_maintenance_thread();

  initialized = 1;
  return uim_scm_t();
}

static uim_lisp lib_create_session(void)
{
  int i;
  RimeSessionId s;

  if (!initialized)
    return uim_scm_f();
  for (i = 0; i < MAX_SESSIONS; i++)
    if (!sessions[i])
      break;
  if (i == MAX_SESSIONS)
    return uim_scm_f();
  s = api->create_session();
  if (!s)
    return uim_scm_f();
  sessions[i] = s;
  return uim_scm_make_int(i);
}

static uim_lisp lib_destroy_session(uim_lisp id_)
{
  long id = uim_scm_c_int(id_);
  if (id >= 0 && id < MAX_SESSIONS && sessions[id]) {
    api->destroy_session(sessions[id]);
    sessions[id] = 0;
  }
  return uim_scm_t();
}

static uim_lisp lib_select_schema(uim_lisp id_, uim_lisp schema_)
{
  RimeSessionId s = sid_of(id_);
  if (!s)
    return uim_scm_f();
  return uim_scm_make_bool(api->select_schema(s, uim_scm_refer_c_str(schema_)));
}

static uim_lisp lib_process_key(uim_lisp id_, uim_lisp key_, uim_lisp mask_)
{
  RimeSessionId s = sid_of(id_);
  if (!s)
    return uim_scm_f();
  if (!api->find_session(s)) {
    /* session expired (rime cleans up stale sessions); recreate */
    long id = uim_scm_c_int(id_);
    s = api->create_session();
    sessions[id] = s;
    if (!s)
      return uim_scm_f();
  }
  return uim_scm_make_bool(api->process_key(s, (int)uim_scm_c_int(key_),
                                            (int)uim_scm_c_int(mask_)));
}

static uim_lisp lib_get_commit(uim_lisp id_)
{
  RimeSessionId s = sid_of(id_);
  RIME_STRUCT(RimeCommit, commit);
  uim_lisp ret = uim_scm_f();

  if (!s)
    return ret;
  if (api->get_commit(s, &commit)) {
    if (commit.text && *commit.text)
      ret = uim_scm_make_str(commit.text);
    api->free_commit(&commit);
  }
  return ret;
}

static uim_lisp lib_commit_composition(uim_lisp id_)
{
  RimeSessionId s = sid_of(id_);
  if (s)
    api->commit_composition(s);
  return uim_scm_t();
}

static uim_lisp lib_clear_composition(uim_lisp id_)
{
  RimeSessionId s = sid_of(id_);
  if (s)
    api->clear_composition(s);
  return uim_scm_t();
}

static uim_lisp substr(const char *str, int from, int to)
{
  char *buf;
  uim_lisp r;
  if (to < from)
    to = from;
  buf = malloc(to - from + 1);
  memcpy(buf, str + from, to - from);
  buf[to - from] = '\0';
  r = uim_scm_make_str(buf);
  free(buf);
  return r;
}

/*
 * Returns #f when not composing, otherwise
 *   (segments candidates highlighted page-no last-page?)
 * segments:   list of (attr . string), attr is a uim preedit attribute
 * candidates: list of strings for the current page
 */
static uim_lisp lib_get_context(uim_lisp id_)
{
  RimeSessionId s = sid_of(id_);
  RIME_STRUCT(RimeContext, ctx);
  uim_lisp segs, cands, ret;
  int i;

  if (!s || !api->get_context(s, &ctx))
    return uim_scm_f();

  if (ctx.composition.length <= 0 || !ctx.composition.preedit) {
    api->free_context(&ctx);
    return uim_scm_f();
  }

  {
    const char *p = ctx.composition.preedit;
    int len = (int)strlen(p);
    int ss = ctx.composition.sel_start, se = ctx.composition.sel_end;
    int cur = ctx.composition.cursor_pos;
    int pts[5], n = 0, j, k;

    if (ss < 0) ss = 0;
    if (se > len) se = len;
    if (ss > se) ss = se;
    if (cur < 0 || cur > len) cur = len;

    pts[n++] = 0; pts[n++] = ss; pts[n++] = se; pts[n++] = cur; pts[n++] = len;
    /* sort */
    for (j = 0; j < n; j++)
      for (k = j + 1; k < n; k++)
        if (pts[k] < pts[j]) { int t = pts[j]; pts[j] = pts[k]; pts[k] = t; }

    {
      /* forward list of (attr, from, to); attr -1 marks the cursor */
      int sa[12], sf[12], st[12], m = 0, cursor_done = 0;
      for (j = 0; j + 1 < n; j++) {
        int a = pts[j], b = pts[j + 1];
        if (a == cur && !cursor_done) {
          sa[m] = -1; sf[m] = st[m] = 0; m++;
          cursor_done = 1;
        }
        if (a < b) {
          sa[m] = (a >= ss && b <= se && ss < se) ? UPreeditAttr_Reverse
                                                  : UPreeditAttr_UnderLine;
          sf[m] = a; st[m] = b; m++;
        }
      }
      if (!cursor_done) {
        sa[m] = -1; sf[m] = st[m] = 0; m++;
      }
      segs = uim_scm_null();
      for (j = m - 1; j >= 0; j--) {
        uim_lisp seg = (sa[j] < 0)
          ? uim_scm_cons(uim_scm_make_int(UPreeditAttr_Cursor), uim_scm_make_str(""))
          : uim_scm_cons(uim_scm_make_int(sa[j]), substr(p, sf[j], st[j]));
        segs = uim_scm_cons(seg, segs);
      }
    }
  }

  cands = uim_scm_null();
  for (i = ctx.menu.num_candidates - 1; i >= 0; i--) {
    const char *t = ctx.menu.candidates[i].text;
    cands = uim_scm_cons(uim_scm_make_str(t ? t : ""), cands);
  }

  ret = uim_scm_cons(segs,
        uim_scm_cons(cands,
        uim_scm_cons(uim_scm_make_int(ctx.menu.highlighted_candidate_index),
        uim_scm_cons(uim_scm_make_int(ctx.menu.page_no),
        uim_scm_cons(uim_scm_make_bool(ctx.menu.is_last_page),
                     uim_scm_null())))));
  api->free_context(&ctx);
  return ret;
}

static uim_lisp lib_select_candidate_on_page(uim_lisp id_, uim_lisp idx_)
{
  RimeSessionId s = sid_of(id_);
  if (!s)
    return uim_scm_f();
  return uim_scm_make_bool(api->select_candidate_on_current_page(s,
                                                                 uim_scm_c_int(idx_)));
}

static uim_lisp lib_get_option(uim_lisp id_, uim_lisp opt_)
{
  RimeSessionId s = sid_of(id_);
  if (!s)
    return uim_scm_f();
  return uim_scm_make_bool(api->get_option(s, uim_scm_refer_c_str(opt_)));
}

static uim_lisp lib_set_option(uim_lisp id_, uim_lisp opt_, uim_lisp val_)
{
  RimeSessionId s = sid_of(id_);
  if (s)
    api->set_option(s, uim_scm_refer_c_str(opt_), uim_scm_c_bool(val_));
  return uim_scm_t();
}

void uim_plugin_instance_init(void)
{
  uim_scm_init_proc0("rime-lib-init", lib_init);
  uim_scm_init_proc0("rime-lib-create-session", lib_create_session);
  uim_scm_init_proc1("rime-lib-destroy-session", lib_destroy_session);
  uim_scm_init_proc2("rime-lib-select-schema", lib_select_schema);
  uim_scm_init_proc3("rime-lib-process-key", lib_process_key);
  uim_scm_init_proc1("rime-lib-get-commit", lib_get_commit);
  uim_scm_init_proc1("rime-lib-commit-composition", lib_commit_composition);
  uim_scm_init_proc1("rime-lib-clear-composition", lib_clear_composition);
  uim_scm_init_proc1("rime-lib-get-context", lib_get_context);
  uim_scm_init_proc2("rime-lib-select-candidate-on-page", lib_select_candidate_on_page);
  uim_scm_init_proc2("rime-lib-get-option", lib_get_option);
  uim_scm_init_proc3("rime-lib-set-option", lib_set_option);
}

void uim_plugin_instance_quit(void)
{
  int i;
  if (!initialized)
    return;
  for (i = 0; i < MAX_SESSIONS; i++) {
    if (sessions[i]) {
      api->destroy_session(sessions[i]);
      sessions[i] = 0;
    }
  }
  api->finalize();
  initialized = 0;
}
