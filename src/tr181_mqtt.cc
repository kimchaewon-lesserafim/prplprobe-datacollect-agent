/****************************************************************************
**
** SPDX-License-Identifier: BSD-2-Clause-Patent
**
** SPDX-FileCopyrightText: Copyright (c) 2023 SoftAtHome
**
** Redistribution and use in source and binary forms, with or
** without modification, are permitted provided that the following
** conditions are met:
**
** 1. Redistributions of source code must retain the above copyright
** notice, this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above
** copyright notice, this list of conditions and the following
** disclaimer in the documentation and/or other materials provided
** with the distribution.
**
** Subject to the terms and conditions of this license, each
** copyright holder and contributor hereby grants to those receiving
** rights under this license a perpetual, worldwide, non-exclusive,
** no-charge, royalty-free, irrevocable (except for failure to
** satisfy the conditions of this license) patent license to make,
** have made, use, offer to sell, sell, import, and otherwise
** transfer this software, where such license applies only to those
** patent claims, already acquired or hereafter acquired, licensable
** by such copyright holder or contributor that are necessarily
** infringed by:
**
** (a) their Contribution(s) (the licensed copyrights of copyright
** holders and non-copyrightable additions of contributors, in
** source or binary form) alone; or
**
** (b) combination of their Contribution(s) with the work of
** authorship to which such Contribution(s) was added by such
** copyright holder or contributor, if, at the time the Contribution
** is added, such addition causes such combination to be necessarily
** infringed. The patent license shall not apply to any other
** combinations which include the Contribution.
**
** Except as expressly stated above, no rights or licenses from any
** copyright holder or contributor is granted under this license,
** whether expressly, by implication, estoppel or otherwise.
**
** DISCLAIMER
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
** CONTRIBUTORS AS IS AND ANY EXPRESS OR IMPLIED WARRANTIES,
** INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
** MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
** DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR
** CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
** SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
** LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF
** USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
** AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
** LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
** ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
** POSSIBILITY OF SUCH DAMAGE.
**
****************************************************************************/

/*
    Manage TR-181 MQTT stuff to publish events
 */
#include <csignal>
#include <cstring>

#include <debug/sahtrace.h>

#include <amxc/amxc.h>
#include <amxp/amxp.h>
#include <amxd/amxd_types.h>
#include <amxb/amxb.h>

#include <prplprobe/event_loop.h>

#include "tr181_mqtt.h"

#define UNUSED __attribute__((unused))
#define ME "tr181_mqtt"

Queue mqtt_queue;

void Queue::push(const tuple<string, string, string>& item) {
    lock_guard<mutex> lock(m_mutex);
    m_queue.push(item);
    m_cv.notify_one();
}

tuple<string, string, string> Queue::pop() {
    unique_lock<mutex> lock(m_mutex);
    m_cv.wait(lock, [this] {
        return !m_queue.empty();
    });
    tuple<string, string, string> item = m_queue.front();
    m_queue.pop();
    return item;
}

static void tr181_mqtt_publish(string dm_path, string topic, string msg64) {
    amxb_bus_ctx_t *bus_ctx = amxb_be_who_has(dm_path.c_str());
    if (bus_ctx == NULL) {
        SAH_TRACEZ_ERROR(ME, "Cannot send event, bus_ctx is NULL");
        return;
    }

    amxc_var_t args;
    amxc_var_t ret;

    amxc_var_init(&args);
    amxc_var_init(&ret);
    amxc_var_set_type(&args, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(cstring_t, &args, "topic", topic.c_str());
    amxc_var_add_key(cstring_t, &args, "payload", msg64.c_str());

    SAH_TRACEZ_INFO("debug", "Send topic (%s) to %s", topic.c_str(), dm_path.c_str());
    int rv = amxb_call(bus_ctx, dm_path.c_str(), "publish", &args, &ret, 5);
    if (rv != AMXB_STATUS_OK) {
        SAH_TRACEZ_ERROR(ME, "Could not call publish RPC method");
    }
    else {
        SAH_TRACEZ_INFO(ME, "Call publish RPC method");
    }

    amxc_var_clean(&args);
    amxc_var_clean(&ret);
}

static void push_to_queue(const tuple<string, string, string>& item) {
    mqtt_queue.push(item);
    raise(SIGUSR1);
}

static void pop_queue() {
    auto tuple_to_send = mqtt_queue.pop();
    string location, topic, msg64;
    tie(location, topic, msg64) = tuple_to_send;
    tr181_mqtt_publish(location, topic, msg64);
}

void send_tr181_mqtt(string location, string topic, string msg64) {
    auto tuple = make_tuple(location, topic, msg64);
    push_to_queue(tuple);
}

static void usr1_signal_cb(const char* const sig_name UNUSED, const amxc_var_t* const data UNUSED, void* const priv UNUSED) {
    pop_queue();
}

void init_tr181_mqtt() {
    amxp_syssig_enable(SIGUSR1, true);
    amxp_slot_connect(NULL, strsignal(SIGUSR1), NULL, usr1_signal_cb, NULL);
}
