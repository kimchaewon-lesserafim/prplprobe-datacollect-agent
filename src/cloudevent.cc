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

#include "cloudevent.h"
#include "deviceinfo.h"
#include "utils.h"

using google::protobuf::Any;
using io::cloudevents::v1::CloudEvent_CloudEventAttributeValue;

void add_cloud_event_attribute(CloudEvent *cloud_event, string name, bool value) {
    CloudEvent_CloudEventAttributeValue attr;
    attr.set_ce_boolean(value);
    (*cloud_event->mutable_attributes())[name] = attr;
}

void add_cloud_event_attribute(CloudEvent *cloud_event, string name, int value) {
    CloudEvent_CloudEventAttributeValue attr;
    attr.set_ce_integer(value);
    (*cloud_event->mutable_attributes())[name] = attr;
}

void add_cloud_event_attribute(CloudEvent *cloud_event, string name, string value) {
    CloudEvent_CloudEventAttributeValue attr;
    attr.set_ce_string(value);
    (*cloud_event->mutable_attributes())[name] = attr;
}

void format_cloudevent(Event event, CloudEvent *cloud_event) {
    cloud_event->set_spec_version("1.0");
    cloud_event->set_type(event.kpiname() + "." + event.kpitype());
    cloud_event->set_id("1234-1234-1234");
    cloud_event->set_source(event.kpiname());

    CloudEvent_CloudEventAttributeValue time;
    time.set_allocated_ce_timestamp(event.release_timestamp());
    (*cloud_event->mutable_attributes())["time"] = time;

    string uri_ref = "urn:probe:" + event.kpiname() + "_" + event.kpitype();
    toLower(uri_ref);
    add_cloud_event_attribute(cloud_event, "dataschema", uri_ref);
    add_cloud_event_attribute(cloud_event, "header_version", "1.0");
    add_cloud_event_attribute(cloud_event, "datacontenttype", "application/protobuf");
    add_cloud_event_attribute(cloud_event, "kpiname", event.kpiname());
    add_cloud_event_attribute(cloud_event, "kpitype", event.kpitype());

    DeviceInfo *deviceinfo = get_deviceinfo();
    add_cloud_event_attribute(cloud_event, "deviceinfo_type", deviceinfo->device_type());
    add_cloud_event_attribute(cloud_event, "deviceinfo_cpetype", deviceinfo->cpe_type());
    add_cloud_event_attribute(cloud_event, "deviceinfo_serialnum", deviceinfo->serial_number());
    add_cloud_event_attribute(cloud_event, "deviceinfo_macaddress", deviceinfo->mac_address());
    add_cloud_event_attribute(cloud_event, "deviceinfo_firmware", deviceinfo->firmware());
    add_cloud_event_attribute(cloud_event, "deviceinfo_ipaddress", deviceinfo->ip_address());
    add_cloud_event_attribute(cloud_event, "deviceinfo_timezone", get_timezone());
    add_cloud_event_attribute(cloud_event, "configuration_wifi_enable", false);
    add_cloud_event_attribute(cloud_event, "configuration_wifi_id", -1);
    add_cloud_event_attribute(cloud_event, "configuration_wifi_version", 0);

    Any *proto_data = cloud_event->mutable_proto_data();
    proto_data->CopyFrom(event.event_data());
}
