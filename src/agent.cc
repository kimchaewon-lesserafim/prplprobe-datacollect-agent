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
    Main file for init and cleanup
    Most of functionnal part are in other files
 */

#include <thread>

#include <prplprobe/config_utils.h>
#include <prplprobe/event_loop.h>
#include <prplprobe/sahtrace_utils.h>

#include "agent.h"
#include "backend.h"
#include "grpc_server.h"
#include "utils.h"

#ifdef CONFIG_SAH_PRPLPROBE_AGENT_USE_AMX
#include <amxrt/amxrt.h>
#include <prplprobe/amx_utils.h>
#include "tr181_mqtt.h"
#endif

#ifndef CONFIG_SAH_PRPLPROBE_PERSIST_PATH
#define CONFIG_SAH_PRPLPROBE_PERSIST_PATH "/etc/config/prplprobe/agent"
#endif

#define PERSIST_FILE CONFIG_SAH_PRPLPROBE_PERSIST_PATH "/agent.cfg"
#define DEFAULT_FILE PERSIST_FILE ".default"


AgentConfiguration agent_configuration;

AgentConfiguration get_agent_config() {
    return agent_configuration;
}

static void cleanup_agent() {
    CleanupBackends();
    CleanupGrpcServer();
    CleanupSahTrace();
    BackupConfiguration(agent_configuration, PERSIST_FILE);
#ifdef CONFIG_SAH_PRPLPROBE_AGENT_USE_AMX
    amxrt_stop();
    amxrt_delete();
#endif
}

int agent() {
    /* Init */
    RestoreConfiguration(agent_configuration, DEFAULT_FILE, PERSIST_FILE);
    InitSahTrace(agent_configuration.sahtrace_config());
#ifndef CONFIG_SAH_PRPLPROBE_AGENT_USE_AMX
    init_event_loop();
#else
    init_amx("agent");
    init_tr181_mqtt();
#endif
    InitBackends();
    
    /* Init and start gRPC server (in a thread for the server->Wait() which is blocking) */
    thread t(RunGrpcServer); // gRPC server creation/cleanup will be moved to the lib when implementing RPCs in modules

    /* Start handling event loop, must be the last instruction (blocking point) */
#ifndef CONFIG_SAH_PRPLPROBE_AGENT_USE_AMX
    handle_event_loop();
#else
    amxrt_el_start();
#endif

    /* Cleanup (gRPC server is done here) */
    cleanup_agent();

    /* Wait for gRPC server to shutdown properly */
    t.join();

    return 0;
}
