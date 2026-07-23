
/*
 * Copyright (C) Hanada
 */


#include <ngx_config.h>
#include <ngx_core.h>
#include <ngx_stream.h>

#if (NGX_CONDITION)
#include <ngx_stream_condition_module.h>
#endif


#define NGX_STREAM_ACCESS_CONTROL_RULE_ALLOW           0
#define NGX_STREAM_ACCESS_CONTROL_RULE_DENY            1


#define NGX_STREAM_ACCESS_CONTROL_INHERIT_ON           0
#define NGX_STREAM_ACCESS_CONTROL_INHERIT_OFF          1
#define NGX_STREAM_ACCESS_CONTROL_INHERIT_BEFORE       2
#define NGX_STREAM_ACCESS_CONTROL_INHERIT_AFTER        3


typedef struct {
    ngx_uint_t                    action;
    ngx_stream_complex_value_t   *condition;
#if (NGX_CONDITION)
    ngx_condition_expr_id_t       expr_id;
#endif
} ngx_stream_access_control_rule_t;


typedef struct {
    ngx_array_t                  *rules;
    ngx_uint_t                    inherit_mode;
} ngx_stream_access_control_srv_conf_t;


static ngx_int_t ngx_stream_access_control_handler(ngx_stream_session_t *s);
static void *ngx_stream_access_control_create_srv_conf(ngx_conf_t *cf);
static char *ngx_stream_access_control_merge_srv_conf(ngx_conf_t *cf,
    void *parent, void *child);
static char *ngx_stream_access_control(ngx_conf_t *cf, ngx_command_t *cmd,
    void *conf);
static ngx_int_t ngx_stream_access_control_init(ngx_conf_t *cf);


static ngx_conf_enum_t  ngx_stream_access_control_inherit[] = {
    { ngx_string("on"), NGX_STREAM_ACCESS_CONTROL_INHERIT_ON },
    { ngx_string("off"), NGX_STREAM_ACCESS_CONTROL_INHERIT_OFF },
    { ngx_string("before"), NGX_STREAM_ACCESS_CONTROL_INHERIT_BEFORE },
    { ngx_string("after"), NGX_STREAM_ACCESS_CONTROL_INHERIT_AFTER },
    { ngx_null_string, 0 }
};


static ngx_command_t ngx_stream_access_control_commands[] = {

    { ngx_string("access"),
      NGX_STREAM_MAIN_CONF|NGX_STREAM_SRV_CONF
#if (NGX_CONDITION)
                        |NGX_STREAM_MAIN_WHEN_CONF|NGX_STREAM_SRV_WHEN_CONF
#endif
                        |NGX_CONF_TAKE12,
      ngx_stream_access_control,
      NGX_STREAM_SRV_CONF_OFFSET,
      0, NULL },

    { ngx_string("access_inherit"),
      NGX_STREAM_MAIN_CONF|NGX_STREAM_SRV_CONF|NGX_CONF_TAKE1,
      ngx_conf_set_enum_slot,
      NGX_STREAM_SRV_CONF_OFFSET,
      offsetof(ngx_stream_access_control_srv_conf_t, inherit_mode),
      &ngx_stream_access_control_inherit },

    ngx_null_command
};


static ngx_stream_module_t ngx_stream_access_control_module_ctx = {
    NULL,                                      /* preconfiguration */
    ngx_stream_access_control_init,            /* postconfiguration */

    NULL,                                      /* create main configuration */
    NULL,                                      /* init main configuration */

    ngx_stream_access_control_create_srv_conf, /* create server configuration */
    ngx_stream_access_control_merge_srv_conf   /* merge server configuration */
};


ngx_module_t ngx_stream_access_control_module = {
    NGX_MODULE_V1,
    &ngx_stream_access_control_module_ctx,      /* module context */
    ngx_stream_access_control_commands,         /* module directives */
    NGX_STREAM_MODULE,                          /* module type */
    NULL,                                       /* init master */
    NULL,                                       /* init module */
    NULL,                                       /* init process */
    NULL,                                       /* init thread */
    NULL,                                       /* exit thread */
    NULL,                                       /* exit process */
    NULL,                                       /* exit master */
    NGX_MODULE_V1_PADDING
};


static ngx_int_t
ngx_stream_access_control_handler(ngx_stream_session_t *s)
{
    ngx_stream_access_control_srv_conf_t  *ascf;
    ngx_uint_t                             i;
    ngx_stream_access_control_rule_t      *rules, *rule;
    ngx_str_t                              result;

    ascf = ngx_stream_get_module_srv_conf(s, ngx_stream_access_control_module);

    if (!ascf->rules) {
        return NGX_DECLINED;
    }

    rules = ascf->rules->elts;

    for (i = 0; i < ascf->rules->nelts; i++) {
        rule = &rules[i];

#if (NGX_CONDITION)
        if (ngx_stream_condition_get_expr_result(s, rule->expr_id)
            != NGX_CONDITION_EXPR_HIT)
        {
            continue;
        }
#endif

        if (rule->condition != NULL) {
            if (ngx_stream_complex_value(s, rule->condition, &result)
                != NGX_OK)
            {
                return NGX_STREAM_INTERNAL_SERVER_ERROR;
            }

            if (result.len == 0 || (result.len == 1 && result.data[0] == '0')) {
                continue;
            }
        }

        if (rule->action == NGX_STREAM_ACCESS_CONTROL_RULE_DENY) {
            ngx_log_error(NGX_LOG_ERR, s->connection->log, 0,
                          "access denied by access_control rules");
            return NGX_STREAM_FORBIDDEN;

        } else { /* NGX_STREAM_ACCESS_CONTROL_RULE_ALLOW */
            return NGX_DECLINED;
        }
    }

    return NGX_DECLINED;
}


static void *
ngx_stream_access_control_create_srv_conf(ngx_conf_t *cf)
{
    ngx_stream_access_control_srv_conf_t *conf;

    conf = ngx_pcalloc(cf->pool, sizeof(ngx_stream_access_control_srv_conf_t));
    if (conf == NULL) {
        return NULL;
    }

    conf->inherit_mode = NGX_CONF_UNSET_UINT;

    return conf;
}


static char *
ngx_stream_access_control_merge_srv_conf(ngx_conf_t *cf,
    void *parent, void *child)
{
    ngx_stream_access_control_srv_conf_t *prev = parent;
    ngx_stream_access_control_srv_conf_t *conf = child;

    ngx_array_t                        *new_rules;
    ngx_stream_access_control_rule_t   *pr, *cr, *nr;
    ngx_uint_t                          i;

    ngx_conf_merge_uint_value(conf->inherit_mode, prev->inherit_mode,
                              NGX_STREAM_ACCESS_CONTROL_INHERIT_ON);

    if (conf->inherit_mode == NGX_STREAM_ACCESS_CONTROL_INHERIT_OFF
        || prev->rules == NULL)
    {
        return NGX_CONF_OK;
    }

    if (conf->rules == NULL) {
        conf->rules = prev->rules;
        return NGX_CONF_OK;
    }

    if (conf->inherit_mode == NGX_STREAM_ACCESS_CONTROL_INHERIT_ON) {
        return NGX_CONF_OK;
    }

    if (conf->inherit_mode == NGX_STREAM_ACCESS_CONTROL_INHERIT_AFTER) {
        pr = prev->rules->elts;
        for (i = 0; i < prev->rules->nelts; i++) {
            cr = ngx_array_push(conf->rules);
            if (cr == NULL) {
                return NGX_CONF_ERROR;
            }

            *cr = pr[i];
        }

        return NGX_CONF_OK;
    }

    /* NGX_STREAM_ACCESS_CONTROL_INHERIT_BEFORE */
    new_rules = ngx_array_create(cf->pool,
        prev->rules->nelts + conf->rules->nelts,
        sizeof(ngx_stream_access_control_rule_t));

    if (new_rules == NULL) {
        return NGX_CONF_ERROR;
    }

    pr = prev->rules->elts;
    for (i = 0; i < prev->rules->nelts; i++) {
        nr = ngx_array_push(new_rules);
        if (nr == NULL) {
            return NGX_CONF_ERROR;
        }

        *nr = pr[i];
    }

    cr = conf->rules->elts;
    for (i = 0; i < conf->rules->nelts; i++) {
        nr = ngx_array_push(new_rules);
        if (nr == NULL) {
            return NGX_CONF_ERROR;
        }

        *nr = cr[i];
    }

    conf->rules = new_rules;

    return NGX_CONF_OK;
}


static char *
ngx_stream_access_control(ngx_conf_t *cf, ngx_command_t *cmd, void *conf)
{
    ngx_stream_access_control_srv_conf_t  *ascf = conf;
    ngx_str_t                             *value;
    ngx_stream_access_control_rule_t      *rule;
    ngx_stream_compile_complex_value_t     ccv;
    ngx_stream_complex_value_t            *cv;

    value = cf->args->elts;

    if (ascf->rules == NULL) {
        ascf->rules = ngx_array_create(cf->pool, 4,
            sizeof(ngx_stream_access_control_rule_t));
        if (ascf->rules == NULL) {
            return NGX_CONF_ERROR;
        }
    }

    rule = ngx_array_push(ascf->rules);
    if (rule == NULL) {
        return NGX_CONF_ERROR;
    }

    ngx_memzero(rule, sizeof(ngx_stream_access_control_rule_t));

    if (ngx_strcmp(value[1].data, "allow") == 0) {
        rule->action = NGX_STREAM_ACCESS_CONTROL_RULE_ALLOW;

    } else if (ngx_strcmp(value[1].data, "deny") == 0) {
        rule->action = NGX_STREAM_ACCESS_CONTROL_RULE_DENY;

    } else {
        ngx_conf_log_error(NGX_LOG_EMERG, cf, 0,
                           "invalid parameter \"%V\"", &value[1]);
        return NGX_CONF_ERROR;
    }

#if (NGX_CONDITION)
    rule->expr_id = ngx_condition_get_associated_expr_id(cf);
#endif

    if (cf->args->nelts == 3) {
        /* access deny|allow $var */
        cv = ngx_palloc(cf->pool, sizeof(ngx_stream_complex_value_t));
        if (cv == NULL) {
            return NGX_CONF_ERROR;
        }

        ngx_memzero(&ccv, sizeof(ngx_stream_compile_complex_value_t));
        ccv.cf = cf;
        ccv.value = &value[2];
        ccv.complex_value = cv;

        if (ngx_stream_compile_complex_value(&ccv) != NGX_OK) {
            return NGX_CONF_ERROR;
        }

        rule->condition = cv;

    } else {
        /* access deny|allow (no variable, always match) */
        rule->condition = NULL;
    }

    return NGX_CONF_OK;
}


static ngx_int_t
ngx_stream_access_control_init(ngx_conf_t *cf)
{
    ngx_stream_handler_pt        *h;
    ngx_stream_core_main_conf_t  *cmcf;

    cmcf = ngx_stream_conf_get_module_main_conf(cf, ngx_stream_core_module);

    h = ngx_array_push(&cmcf->phases[NGX_STREAM_ACCESS_PHASE].handlers);
    if (h == NULL) {
        return NGX_ERROR;
    }

    *h = ngx_stream_access_control_handler;

    return NGX_OK;
}
