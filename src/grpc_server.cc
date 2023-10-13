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
    Manage GRPC server run and calls
 */

#include <condition_variable>

#include <grpcpp/grpcpp.h>
#include <grpcpp/ext/proto_server_reflection_plugin.h>
#include <grpcpp/security/server_credentials.h>

#include <debug/sahtrace.h>


#include <prplprobe/agent.grpc.pb.h>
#include <prplprobe/event.grpc.pb.h>
#include <prplprobe/module.grpc.pb.h>
#include <prplprobe/sahtrace_utils.h>

#include "backend.h"
#include "cloudevent.h"
#include "deviceinfo.h"
#include "grpc_server.h"

#define ME "grpc_server"
#define UNUSED __attribute__((unused))

using namespace prplprobe::internal::v1;
using google::protobuf::Empty;
using grpc::Server;
using grpc::ServerBuilder;
using grpc::ServerContext;
using grpc::Status;
using grpc::StatusCode;
using namespace io::cloudevents::v1;

unique_ptr<Server> server;
bool customer_authorization = true;

// should be moved to the lib for module and event management at least + grpc server creation

// service AgentManager
class AgentManagerServiceImplementation final : public AgentManager::Service
{
    Status logEvents(ServerContext *context UNUSED, const EventList *request, Result *reply) override {
        SAH_TRACEZ_INFO("debug", "Request received:\n%s", request->DebugString().c_str());
        if (!customer_authorization) {
            SAH_TRACEZ_INFO(ME, "Customer Authorization is false - don't log data");
            return Status(StatusCode::FAILED_PRECONDITION, "Failed precondition", "Customer Authorization is false");
        }
        /* Format event to build CloudEventBatch */
        CloudEventBatch *cloud_event_batch = new CloudEventBatch();
        for (int i = 0; i < request->event_size(); i++) {
            const Event &event = request->event(i);
            SAH_TRACEZ_INFO("debug", "Event received:\n%s", event.DebugString().c_str());
            /* DeviceInfo must be stored to extract its data */
            if (event.kpiname() == "DeviceInfo") {
                SAH_TRACEZ_INFO(ME, "DeviceInfo received");
                store_deviceinfo(event);
                m_cv.notify_all();
            }
            else {
                CloudEvent *cloud_event = cloud_event_batch->add_events();
                format_cloudevent(event, cloud_event);
            }
        }
        if (get_serial_number().empty()) {
            SAH_TRACEZ_WARNING(ME, "Device info is not initialized");
            delete cloud_event_batch;
            return Status(StatusCode::FAILED_PRECONDITION, "Failed precondition", "Device info not initialized");
        }
        if (cloud_event_batch->events_size()) {
            send_cloudevent_batch_to_backend(cloud_event_batch);
        }
        reply->set_error_code(0);

        delete cloud_event_batch;
        return Status::OK;
    }

    Status configureBackendList(ServerContext *context UNUSED, const BackendsConfiguration *request,
                                Result *response UNUSED) override {
        SAH_TRACEZ_INFO("debug", "Request received:\n%s", request->DebugString().c_str());
        bool ret = true;
        for (int i = 0; i < request->config_size(); i++) {
            const BackendConfiguration &config = request->config(i);
            if (ConfigureBackend(&config)) {
                ret = false;
            }
        }
        response->set_error_code(ret ? 0 : 3);
        response->set_error_string(ret ? "" : "Backend name is missing or empty");
        return Status(ret ? StatusCode::OK : StatusCode::INVALID_ARGUMENT, ret ? "OK" : "Invalid Arguement", ret ? "" : "Backend name is missing or empty");
    }

    Status configureBackend(ServerContext *context UNUSED, const BackendConfiguration *request, Result *reply)override {
        SAH_TRACEZ_INFO("debug", "Request received:\n%s", request->DebugString().c_str());
        bool ret = ConfigureBackend(request);

        reply->set_error_code(ret ? 0 : 3);
        reply->set_error_string(ret ? "" : "Backend name is missing or empty");
        return Status(ret ? StatusCode::OK : StatusCode::INVALID_ARGUMENT, ret ? "OK" : "Invalid Arguement", ret ? "" : "Backend name is missing or empty");
    }

    Status getBackendsConfiguration(ServerContext *context UNUSED, const Empty *request UNUSED, BackendsConfiguration *reply)override {
        BackendsConfiguration *backends_configuration = GetBackendsConfiguration();
        SAH_TRACEZ_INFO("debug", "Backends retrieved:\n%s", backends_configuration->DebugString().c_str());
        reply->CopyFrom(*backends_configuration);
        return Status::OK;
    }

    Status getBackendConfiguration(ServerContext *context UNUSED, const BackendName *request,
                                   BackendConfiguration *response) override {
        SAH_TRACEZ_INFO("debug", "Request received:\n%s", request->DebugString().c_str());
        BackendConfiguration *backend_configuration = GetBackendConfiguration(request->name());
        SAH_TRACEZ_INFO("debug", "Backend retrieved:\n%s", backend_configuration->DebugString().c_str());
        response->CopyFrom(*backend_configuration);
        return Status::OK;
    }

    Status setCustomerAuthorization(ServerContext *context UNUSED, const CustomerAuthorization *request UNUSED,
                                    Result *response UNUSED) override {
        // Implement your setCustomerAuthorization RPC here.
        customer_authorization = request->customer_authorization();
        return Status::OK;
    }

    Status getCustomerAuthorization(ServerContext *context UNUSED, const google::protobuf::Empty *request UNUSED,
                                    CustomerAuthorization *response UNUSED) override {
        // Implement your getCustomerAuthorization RPC here.
        response->set_customer_authorization(customer_authorization);
        return Status::OK;
    }

    Status configureQueueing(ServerContext *context UNUSED, const QueueingsConfiguration *request UNUSED,
                             Result *response UNUSED) override {
        // Implement your configureQueueing RPC here.
        return Status(StatusCode::UNIMPLEMENTED, "Unimplemented", "RPC not implemented yet");
    }

    Status configureQueueingList(ServerContext *context UNUSED, const QueueingConfiguration *request UNUSED,
                                 Result *response UNUSED) override {
        // Implement your configureQueueingList RPC here.
        return Status(StatusCode::UNIMPLEMENTED, "Unimplemented", "RPC not implemented yet");
    }

    Status getQueueingsConfiguration(ServerContext *context UNUSED, const google::protobuf::Empty *request UNUSED,
                                     QueueingsConfiguration *response UNUSED) override {
        // Implement your getQueueingsConfiguration RPC here.
        return Status(StatusCode::UNIMPLEMENTED, "Unimplemented", "RPC not implemented yet");
    }

    Status getQueueingConfiguration(ServerContext *context UNUSED, const google::protobuf::Empty *request UNUSED,
                                    QueueingConfiguration *response UNUSED) override {
        // Implement your getQueueingConfiguration RPC here.
        return Status(StatusCode::UNIMPLEMENTED, "Unimplemented", "RPC not implemented yet");
    }

    Status triggerSending(ServerContext *context UNUSED, const google::protobuf::Empty *request UNUSED,
                          Result *response UNUSED) override {
        // Implement your triggerSending RPC here.
        return Status(StatusCode::UNIMPLEMENTED, "Unimplemented", "RPC not implemented yet");
    }

    Status getVersion(ServerContext *context UNUSED, const google::protobuf::Empty *request UNUSED,
                      Version *response UNUSED) override {
        // Implement your getVersion RPC here.
        return Status(StatusCode::UNIMPLEMENTED, "Unimplemented", "RPC not implemented yet");
    }

    Status getVolumetrics(ServerContext *context UNUSED, const TimeSlot *request UNUSED,
                          Volumetrics *response UNUSED) override {
        // Implement your getVolumetrics RPC here.
        return Status(StatusCode::UNIMPLEMENTED, "Unimplemented", "RPC not implemented yet");
    }

    Status setLogLevel(ServerContext *context UNUSED, const SahTraceConfiguration *request, Result *reply UNUSED) override {
        SAH_TRACEZ_INFO(ME, "Log Request received:\n%s", request->DebugString().c_str());
        setSahTrace(*request);
        return Status::OK;
    }

    Status waitDeviceInfo(ServerContext *context UNUSED, const google::protobuf::Empty *request UNUSED, google::protobuf::Empty *reply UNUSED) override {
        if (get_serial_number().empty()) {
            unique_lock<mutex> lock(m_mutex);
            m_cv.wait(lock, [this] {
                return !get_serial_number().empty();
            });
        }
        return Status::OK;
    }

    mutex m_mutex;
    condition_variable m_cv;
};

// service EventManager
class EventManagerServiceImplementation final : public EventManager::Service
{
    Status start(ServerContext *context UNUSED,
                 const EventReference *request UNUSED,
                 Result *response UNUSED) {
        // Implementation for start goes here
        return Status(StatusCode::UNIMPLEMENTED, "Unimplemented", "RPC not implemented yet");
    }

    Status stop(ServerContext *context UNUSED,
                const EventReference *request UNUSED,
                Result *response UNUSED) {
        // Implementation for stop goes here
        return Status(StatusCode::UNIMPLEMENTED, "Unimplemented", "RPC not implemented yet");
    }

    Status trigger(ServerContext *context UNUSED,
                   const EventReference *request UNUSED,
                   Result *response UNUSED) {
        // Implementation for trigger goes here
        return Status(StatusCode::UNIMPLEMENTED, "Unimplemented", "RPC not implemented yet");
    }

    Status configure(ServerContext *context UNUSED,
                     const EventConfiguration *request UNUSED,
                     Result *response UNUSED) {
        // Implementation for configure goes here
        return Status(StatusCode::UNIMPLEMENTED, "Unimplemented", "RPC not implemented yet");
    }

    Status getConfiguration(ServerContext *context UNUSED,
                            const EventReference *request UNUSED,
                            EventConfiguration *response UNUSED) {
        // Implementation for getConfiguration goes here
        return Status(StatusCode::UNIMPLEMENTED, "Unimplemented", "RPC not implemented yet");
    }

    Status getVersion(ServerContext *context UNUSED,
                      const EventReference *request UNUSED,
                      Version *response UNUSED) {
        // Implementation for getVersion goes here
        return Status(StatusCode::UNIMPLEMENTED, "Unimplemented", "RPC not implemented yet");
    }
};

// service ModuleManager
class ModuleManagerServiceImplementation final : public ModuleManager::Service
{
    Status registerModule(ServerContext *context UNUSED,
                          const Module *request UNUSED,
                          Result *response UNUSED) {
        // Implementation for registerModule goes here
        return Status(StatusCode::UNIMPLEMENTED, "Unimplemented", "RPC not implemented yet");
    }

    Status start(ServerContext *context UNUSED,
                 const ModuleName *request UNUSED,
                 Result *response UNUSED) {
        // Implementation for start goes here
        return Status(StatusCode::UNIMPLEMENTED, "Unimplemented", "RPC not implemented yet");
    }

    Status stop(ServerContext *context UNUSED,
                const ModuleName *request UNUSED,
                Result *response UNUSED) {
        // Implementation for stop goes here
        return Status(StatusCode::UNIMPLEMENTED, "Unimplemented", "RPC not implemented yet");
    }

    Status configure(ServerContext *context UNUSED,
                     const ModuleConfiguration *request UNUSED,
                     Result *response UNUSED) {
        // Implementation for configure goes here
        return Status(StatusCode::UNIMPLEMENTED, "Unimplemented", "RPC not implemented yet");
    }

    Status getConfiguration(ServerContext *context UNUSED,
                            const ModuleName *request UNUSED,
                            ModuleConfiguration *response UNUSED) {
        // Implementation for getConfiguration goes here
        return Status(StatusCode::UNIMPLEMENTED, "Unimplemented", "RPC not implemented yet");
    }

    Status getVersion(ServerContext *context UNUSED,
                      const ModuleName *request UNUSED,
                      Version *response UNUSED) {
        // Implementation for getVersion goes here
        return Status(StatusCode::UNIMPLEMENTED, "Unimplemented", "RPC not implemented yet");
    }
};

void RunGrpcServer() {
    /* Not ready to use SSL over gRPC for now */
    // // Read the server's private key and certificate from PEM files
    // string key_file = "/etc/config/prplprobe/agent/certs/client.key";
    // string cert_file = "/etc/config/prplprobe/agent/certs/client.pem";
    // string ca_cert_file = "/usr/share/ca-certificates/letsencrypt.pem";

    // grpc::SslServerCredentialsOptions::PemKeyCertPair key_cert_pair;
    // key_cert_pair.private_key = ReadFile(key_file);
    // key_cert_pair.cert_chain = ReadFile(cert_file);

    // grpc::SslServerCredentialsOptions ssl_opts;
    // ssl_opts.pem_root_certs = ReadFile(ca_cert_file);
    // ssl_opts.pem_key_cert_pairs.push_back(key_cert_pair);
    // ssl_opts.client_certificate_request = GRPC_SSL_REQUEST_AND_REQUIRE_CLIENT_CERTIFICATE_AND_VERIFY;
    // auto creds = SslServerCredentials(ssl_opts);

    // For PROD, reflection must be disabled and certificates must be verified at level max
    auto creds = grpc::InsecureServerCredentials();
    grpc::reflection::InitProtoReflectionServerBuilderPlugin();

    string server_address("127.0.0.1:50051");
    AgentManagerServiceImplementation agent_manager_service;   // instance of AgentManagerServiceImplementation
    EventManagerServiceImplementation event_manager_service;   // instance of EventManagerServiceImplementation
    ModuleManagerServiceImplementation module_manager_service; // instance of ModuleManagerServiceImplementation

    ServerBuilder builder;                                     // Listen on the given address without any authentication mechanism
    builder.AddListeningPort(server_address, creds);
    builder.RegisterService(&agent_manager_service);
    builder.RegisterService(&event_manager_service);
    builder.RegisterService(&module_manager_service);

    // Assembling the server
    server = unique_ptr<Server>(builder.BuildAndStart()); // Server Start with a smart pointer
    SAH_TRACEZ_INFO(ME, "Server listening on port : %s", server_address.c_str());
    server->Wait();                                       // Wait to hear from client
}

void CleanupGrpcServer() {
    server->Shutdown();
}
