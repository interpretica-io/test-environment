/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Unix TA Traffic Control qdisc configuration support
 *
 * Implementation of get/set methods for qdisc node
 *
 * Copyright (C) 2018-2022 OKTET Labs Ltd. All rights reserved.
 */

#include "te_defs.h"
#include "rcf_common.h"

#include "conf_tc_internal.h"

#include <netlink/route/qdisc.h>

#include "conf_qdisc_params.h"

#define ROOT            "root"
#define DEFAULT_HANDLE  "1:0"

/* See the description in conf_qdisc.h */
te_errno
conf_qdisc_enabled_set(unsigned int gid, const char *oid,
                       const char *value, const char *if_name)
{
    UNUSED(gid);
    UNUSED(oid);

    if (strcmp(value, "1") == 0)
        return conf_tc_internal_qdisc_enable(if_name);
    else if (strcmp(value, "0") == 0)
    {
        te_errno rc = conf_tc_internal_qdisc_disable(if_name);

        /*
         * A disabled qdisc lists no kind parameters (see
         * conf_qdisc_param_list()), so Configurator cannot roll them back:
         * they stayed in the agent's qdisc and came back with the next
         * enable (a netem loss of one test in the next ones). The qdisc
         * starts empty again, as it is listed.
         */
        conf_qdisc_tbf_params_forget(if_name);
        conf_qdisc_netem_rate_forget(if_name);
        (void)conf_tc_internal_qdisc_reset(if_name);
        return rc;
    }

    return TE_RC(TE_TA_UNIX, TE_EINVAL);
}

/* See the description in conf_qdisc.h */
te_errno
conf_qdisc_enabled_get(unsigned int gid, const char *oid,
                       char *value, const char *if_name)
{
    uint32_t handle;
    struct rtnl_qdisc *qdisc = conf_tc_internal_get_qdisc(if_name);

    UNUSED(gid);
    UNUSED(oid);

    if (qdisc == NULL)
        return TE_RC(TE_TA_UNIX, TE_ENOENT);

    handle = rtnl_tc_get_handle(TC_CAST(qdisc));
    strcpy(value, handle == 0 ? "0" : "1");

    return 0;
}

/* See the description in conf_qdisc.h */
te_errno
conf_qdisc_parent_get(unsigned int gid, const char *oid, char *value)
{
    UNUSED(gid);
    UNUSED(oid);

    /* TODO: add support parent */
    strcpy(value, ROOT);
    return 0;
}

/* See the description in conf_qdisc.h */
te_errno
conf_qdisc_handle_get(unsigned int gid, const char *oid, char *value)
{
    UNUSED(gid);
    UNUSED(oid);

    /* TODO: add support handle */
    strcpy(value, DEFAULT_HANDLE);
    return 0;
}

/* See the description in conf_qdisc.h */
te_errno
conf_qdisc_kind_get(unsigned int gid, const char *oid, char *value,
                    const char *if_name)
{
    const char *kind;
    struct rtnl_qdisc *qdisc = conf_tc_internal_get_qdisc(if_name);

    UNUSED(gid);
    UNUSED(oid);

    if (qdisc == NULL)
        return TE_RC(TE_TA_UNIX, TE_ENOENT);

    kind = rtnl_tc_get_kind(TC_CAST(qdisc));
    snprintf(value, RCF_MAX_VAL, "%s", kind != NULL ? kind: "");

    return 0;
}

/* See the description in conf_qdisc.h */
te_errno
conf_qdisc_kind_set(unsigned int gid, const char *oid,
                    const char *value, const char *if_name)
{
    int rc;
    const char *kind;
    struct rtnl_qdisc *qdisc = conf_tc_internal_get_qdisc(if_name);

    UNUSED(gid);
    UNUSED(oid);

    if (qdisc == NULL)
        return TE_RC(TE_TA_UNIX, TE_ENOENT);

    /*
     * libnl sets a kind once (rtnl_tc_set_kind() refuses a second with
     * -NLE_EXIST). Another kind starts from an empty qdisc: reporting
     * success and keeping the old kind made the next parameter of the new
     * kind fail with ENOENT (netem then tbf on one interface).
     */
    kind = rtnl_tc_get_kind(TC_CAST(qdisc));
    /* No kind: the qdisc is empty (a rollback to the initial state). */
    if (*value == '\0')
    {
        conf_qdisc_tbf_params_forget(if_name);
        conf_qdisc_netem_rate_forget(if_name);
        return conf_tc_internal_qdisc_reset(if_name);
    }
    if (kind != NULL && *kind != '\0' && strcmp(kind, value) != 0)
    {
        te_errno te_rc;

        conf_qdisc_tbf_params_forget(if_name);
        conf_qdisc_netem_rate_forget(if_name);
        if ((te_rc = conf_tc_internal_qdisc_reset(if_name)) != 0)
            return te_rc;
        if ((qdisc = conf_tc_internal_get_qdisc(if_name)) == NULL)
            return TE_RC(TE_TA_UNIX, TE_ENOENT);
    }

    rc = rtnl_tc_set_kind(TC_CAST(qdisc), value);
    if (rc == -NLE_EXIST)
        rc = 0;

    return conf_tc_internal_nl_error2te_errno(rc);
}
