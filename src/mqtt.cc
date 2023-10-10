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
    Manage MQTT stuff to publish events
 */

#include <debug/sahtrace.h>

#include "deviceinfo.h"
#include "cloudevent.h"
#include "mqtt.h"
#include "utils.h"

#ifdef CONFIG_SAH_PRPLPROBE_AGENT_USE_AMX
#include "tr181_mqtt.h"
#endif

#define ME "mqtt"
#define UNUSED __attribute__((unused))

vector<MQTTClient *> v_mqtt;

class MQTTClient::MQTTClientImpl : public mosqpp::mosquittopp
{
public:
    MQTTClientImpl(const string &id,
         const string &host,
         unsigned int port,
         unsigned int keepalive) :
        id_(id),
        host_(host),
        port_(port),
        keepalive_(keepalive),
        auth_method_(AUTH_METHOD::PLAIN),
        is_running_(false) {
        init(id);
        channel_ = to_string(rand() % 100);
    }

    ~MQTTClientImpl() {
        fini();
    }

    bool set_auth_method(AUTH_METHOD method) {
        auth_method_ = method;
        return true;
    }

    bool set_credentials(const string &user, const string &password) {
        int ret = username_pw_set(user.c_str(), password.c_str());
        return (ret == MOSQ_ERR_SUCCESS);
    }

    bool set_certificates(const string &cafile_path, const string &certfile_path, const string &pkeyfile_path) {
        if (auth_method_ != AUTH_METHOD::CERTS) {
            throw runtime_error("No method allowed for selected authentication method");
        }

        int ret = tls_set(cafile_path.c_str(), NULL, certfile_path.c_str(), pkeyfile_path.c_str());
        return (ret == MOSQ_ERR_SUCCESS);
    }

    bool set_mqtt_version(int version) {
        int ret = opts_set(MOSQ_OPT_PROTOCOL_VERSION, &version);
        return (ret == MOSQ_ERR_SUCCESS);
    }

    bool set_psk(const string &identity, const string &psk) {
        if (auth_method_ != AUTH_METHOD::PSK) {
            throw runtime_error("No method allowed for selected authentication method");
        }

        int ret = tls_psk_set(psk.c_str(), identity.c_str());
        return (ret == MOSQ_ERR_SUCCESS);
    }

    bool connect() {
        bool ret = false;

        // non blocking connection to broker request
        int rc = mosquittopp::connect(host_.c_str(), (int) port_, (int) keepalive_);
        SAH_TRACEZ_INFO(ME, "Connecting: (%d)", rc);
        if (rc == MOSQ_ERR_SUCCESS) {
            ret = true;
            is_running_ = true;
            loop_start();
        }

        return ret;
    }

    bool disconnect() {
        is_running_ = false;
        return mosquittopp::disconnect();
    }

    bool publish_message(const string &topic, const string &msg) {
        int ret = publish(nullptr, topic.c_str(), msg.size(), msg.c_str(), 1, false);
        return (ret == MOSQ_ERR_SUCCESS);
    }

    bool subscribe_to_topic(const string &topic) {
        int ret = subscribe(nullptr, topic.c_str());
        return (ret == MOSQ_ERR_SUCCESS);
    }

    bool unsubscribe_from_topic(const string &topic) {
        int ret = unsubscribe(nullptr, topic.c_str());
        return (ret == MOSQ_ERR_SUCCESS);
    }

    bool id_match(const string &id) {
        if (id == id_) {
            return true;
        }
        else {
            return false;
        }
    }

    bool is_running() {
        return is_running_;
    }

    string get_channel() {
        return channel_;
    }

private:
    void init(const string &id) {
        mosqpp::lib_init();
        mosqpp::mosquittopp(id.c_str());
    }

    void fini() {
        // force exit
        loop_stop(true);
        mosqpp::lib_cleanup();
    }

    // all of these can be overwritten

    void on_connect(int rc) override {
        SAH_TRACEZ_INFO(ME, "MQTTClientImpl - on_connect (%d)", rc);
        is_running_ = true;
    }

    void on_disconnect(int rc) override {
        SAH_TRACEZ_INFO(ME, "MQTTClientImpl - on_disconnect (%d)", rc);
        is_running_ = false;
    }

    void on_publish(int mid) override {
        SAH_TRACEZ_INFO("debug", "MQTTClientImpl - on_publish (%d)", mid);
    }

    void on_message(const struct mosquitto_message *message) override {
        SAH_TRACEZ_INFO("debug", "MQTTClientImpl - on_message(%d topic: %s - message: %s)", message->mid, message->topic, (char *) message->payload);
    }

    void on_subscribe(int mid, int qos_count UNUSED, const int *granted_qos UNUSED) override {
        SAH_TRACEZ_INFO(ME, "MQTTClientImpl - on_subscribe(%d)", mid);
    }

    void on_unsubscribe(int mid) override {
        SAH_TRACEZ_INFO(ME, "MQTTClientImpl - on_unsubscribe(%d)", mid);
    }

    void on_log(int level, const char *str) override {
        SAH_TRACEZ_INFO("debug", "MQTTClientImpl - on_log (%d %s)", level, str);
    }

    void on_error() override {
        SAH_TRACEZ_ERROR(ME, "MQTTClientImpl - on_error ()");
    }

private:
    const string id_;
    const string host_;
    unsigned int port_;
    unsigned int keepalive_;
    AUTH_METHOD auth_method_;
    bool is_running_;
    string channel_;
};

/* implementation */

MQTTClient::MQTTClient(const string &id,
     const string &host,
     unsigned int port,
     unsigned int keepalive) {
    impl_ = make_unique<MQTTClientImpl>(id, host, port, keepalive);
}

MQTTClient::~MQTTClient() = default;

bool MQTTClient::set_auth_method(AUTH_METHOD method) {
    return impl_->set_auth_method(method);
}

bool MQTTClient::set_credentials(const string &user, const string &password) {
    return impl_->set_credentials(user, password);
}

bool MQTTClient::set_mqtt_version(int version) {
    return impl_->set_mqtt_version(version);
}

bool MQTTClient::set_psk(const string &identity, const string &psk) {
    return impl_->set_psk(identity, psk);
}

bool MQTTClient::set_certificates(const string &cafile_path, const string &certfile_path, const string &pkeyfile_path) {
    return impl_->set_certificates(cafile_path, certfile_path, pkeyfile_path);
}

bool MQTTClient::connect() {
    return impl_->connect();
}

bool MQTTClient::disconnect() {
    return impl_->disconnect();
}

bool MQTTClient::publish_message(const string &topic, const string &msg) {
    return impl_->publish_message(topic, msg);
}

bool MQTTClient::subscribe(const string &topic) {
    return impl_->subscribe_to_topic(topic);
}

bool MQTTClient::unsubscribe(const string &topic) {
    return impl_->unsubscribe_from_topic(topic);
}

bool MQTTClient::id_match(const string &id) {
    return impl_->id_match(id);
}

bool MQTTClient::is_running() {
    return impl_->is_running();
}

string MQTTClient::get_channel() {
    return impl_->get_channel();
}

MQTTClient *get_mqtt_instance(const char *id) {
    for (auto& mqtt: v_mqtt) {
        if (mqtt->id_match(id)) {
            return mqtt;
        }
    }
    return nullptr;
}

void mqtt_send(BackendConfiguration backend_configuration, CloudEventBatch *cloud_event_batch) {
    MQTTClient *mqtt = get_mqtt_instance(backend_configuration.key().c_str());
    if (mqtt == nullptr) {
        SAH_TRACEZ_ERROR(ME, "Fail to find mqtt instance %s.", backend_configuration.key().c_str());
        return;
    }

    if (backend_configuration.type() == BackendConfiguration_BackendTypes_STANDALONE) {
        if (!mqtt->is_running()) {
            SAH_TRACEZ_INFO(ME, "MQTT backend %s is not running. Try to reconnect.", backend_configuration.key().c_str());
            if (mqtt->connect() == false) {
                SAH_TRACEZ_ERROR(ME, "Failed to connect");
                return;
            }
        }
    }

    string group = backend_configuration.mqtt().group();
    string topic = cloud_event_batch->events(0).attributes().at("kpiname").ce_string();
    for (int i = 0; i < cloud_event_batch->events_size(); i++) {
        CloudEvent *cloud_event = cloud_event_batch->mutable_events(i);
        add_cloud_event_attribute(cloud_event, "deviceinfo_repo", group);
        if (topic != cloud_event->attributes().at("kpiname").ce_string()) {
            topic = "Batch";
        }
    }
    toUpper(topic);

    string msg64 = encode64(cloud_event_batch->SerializeAsString());
    /* Debug print */
    SAH_TRACEZ_INFO("debug", "Message to send:\n%s", cloud_event_batch->DebugString().c_str());

    topic = "sah/to/service/eyeson/" + group + "/" + get_serial_number() + "/" + mqtt->get_channel() + "/event/" + topic;

    if (backend_configuration.type() == BackendConfiguration_BackendTypes_STANDALONE) {
        bool ret = mqtt->publish_message(topic, msg64);

        if (ret == false) {
            SAH_TRACEZ_WARNING(ME, "Fail to publish on %s", backend_configuration.key().c_str());
            return;
        }
    }
#ifdef CONFIG_SAH_PRPLPROBE_AGENT_USE_AMX
    else if (backend_configuration.type() == BackendConfiguration_BackendTypes_AMX) {
        string location = backend_configuration.location();
        send_tr181_mqtt(location, topic, msg64);
    }
#endif
}

void InitMqttBackend(const BackendConfiguration backend_configuration) {
    bool ret = false;

    if (mosqpp::lib_init() != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to init mosquittopp.");
        return;
    }

    SAH_TRACEZ_INFO("debug", "Start MQTT");

    MQTTClient *mqtt = new MQTTClient(backend_configuration.key(), backend_configuration.location().c_str(), backend_configuration.port());
    v_mqtt.push_back(mqtt);

    if (backend_configuration.type() != BackendConfiguration_BackendTypes_STANDALONE) {
        return;
    }

    const MqttConfiguration mqtt_configuration = backend_configuration.mqtt();
    Security security_config = mqtt_configuration.security();
    if (security_config.security_level() != Security_SecurityLevel_NONE) {
        ret = mqtt->set_auth_method(AUTH_METHOD::CERTS);
        if (ret == false) {
            SAH_TRACEZ_ERROR(ME, "Failed to set auth method");
            return;
        }

        ret = mqtt->set_certificates(security_config.ca_certificate(), security_config.client_certificate(), security_config.private_key());
        if (ret == false) {
            SAH_TRACEZ_ERROR(ME, "Failed to set TLS");
            return;
        }
    }

    Credentials credentials = mqtt_configuration.credentials();
    ret = mqtt->set_credentials(credentials.username(), credentials.password());
    if (ret == false) {
        SAH_TRACEZ_ERROR(ME, "Failed to set username/password");
        return;
    }

    ret = mqtt->connect();
    if (ret == false) {
        SAH_TRACEZ_ERROR(ME, "Failed to connect");
        return;
    }
}

void CleanupMqttBackend() {
    mosqpp::lib_cleanup();

    for (auto& mqtt: v_mqtt) {
        mqtt->disconnect();
        delete mqtt;
    }

    v_mqtt.clear();
}
