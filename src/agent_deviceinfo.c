/****************************************************************************
**
** SPDX-License-Identifier: BSD-2-Clause-Patent
**
** SPDX-FileCopyrightText: Copyright (c) 2024 SoftAtHome
**
** Redistribution and use in source and binary forms, with or without modification,
** are permitted provided that the following conditions are met:
**
** 1. Redistributions of source code must retain the above copyright notice,
** this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above copyright notice,
** this list of conditions and the following disclaimer in the documentation
** and/or other materials provided with the distribution.
**
** Subject to the terms and conditions of this license, each copyright holder
** and contributor hereby grants to those receiving rights under this license
** a perpetual, worldwide, non-exclusive, no-charge, royalty-free, irrevocable
** (except for failure to satisfy the conditions of this license) patent license
** to make, have made, use, offer to sell, sell, import, and otherwise transfer
** this software, where such license applies only to those patent claims, already
** acquired or hereafter acquired, licensable by such copyright holder or contributor
** that are necessarily infringed by:
**
** (a) their Contribution(s) (the licensed copyrights of copyright holders and
** non-copyrightable additions of contributors, in source or binary form) alone;
** or
**
** (b) combination of their Contribution(s) with the work of authorship to which
** such Contribution(s) was added by such copyright holder or contributor, if,
** at the time the Contribution is added, such addition causes such combination
** to be necessarily infringed. The patent license shall not apply to any other
** combinations which include the Contribution.
**
** Except as expressly stated above, no rights or licenses from any copyright
** holder or contributor is granted under this license, whether expressly, by
** implication, estoppel or otherwise.
**
** DISCLAIMER
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
** AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
** IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
** ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR CONTRIBUTORS BE
** LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
** DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
** SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
** CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
** OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE
** USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
**
****************************************************************************/


#include "agent.h"
#include "agent_deviceinfo.h"

#define ME "deviceinfo"

device_info_t deviceinfo = {NULL};

static void dc_agent_deviceinfo_update(char** field, const char* new_value) {
    if(new_value) {
        *field = strdup(new_value);
        if(!*field) {
            SAH_TRACEZ_ERROR(ME, "Failed to update deviceinfo, not enough memory");
        }
    }
}

static void dc_agent_deviceinfo_get(void) {
    const char* deviceinfo_obj = "DeviceInfo.";
    amxb_bus_ctx_t* ctx = amxb_be_who_has(deviceinfo_obj);
    if(!ctx) {
        SAH_TRACEZ_ERROR(ME, "Cannot retrieve bus ctx");
        return;
    }

    amxc_var_t ret;
    amxc_var_init(&ret);

    amxb_get(ctx, deviceinfo_obj, 1, &ret, 5);
    dc_agent_deviceinfo_update(&deviceinfo.serial_number, GETP_CHAR(&ret, "0.0.SerialNumber"));
    dc_agent_deviceinfo_update(&deviceinfo.sw_version, GETP_CHAR(&ret, "0.0.SoftwareVersion"));
    dc_agent_deviceinfo_update(&deviceinfo.manufacturer, GETP_CHAR(&ret, "0.0.Manufacturer"));
    dc_agent_deviceinfo_update(&deviceinfo.product_class, GETP_CHAR(&ret, "0.0.ProductClass"));

    amxb_get(ctx, "NetModel.Intf.ip-wan.", 0, &ret, 5);
    dc_agent_deviceinfo_update(&deviceinfo.ip_v4, GETP_CHAR(&ret, "0.0.IPAddress"));

    amxb_get(ctx, "NetModel.Intf.ip-wan.IPv6Address.cpe-IPv6Address-1.", 0, &ret, 5);
    dc_agent_deviceinfo_update(&deviceinfo.ip_v6, GETP_CHAR(&ret, "0.0.IPAddress"));

    amxb_get(ctx, "NetModel.Intf.ethLink-bridge_lan.", 0, &ret, 5);
    dc_agent_deviceinfo_update(&deviceinfo.mac_address, GETP_CHAR(&ret, "0.0.MACAddress"));

    // get self device from gmap
    amxb_get(ctx, "Devices.Device.1.", 0, &ret, 5);
    dc_agent_deviceinfo_update(&deviceinfo.device_type, GETP_CHAR(&ret, "0.0.Name"));

    // TODO
    dc_agent_deviceinfo_update(&deviceinfo.time_zone, "Europe/Paris");

    SAH_TRACEZ_INFO(ME, "SerialNumber = %s", deviceinfo.serial_number);
    SAH_TRACEZ_INFO(ME, "SoftwareVersion = %s", deviceinfo.sw_version);
    SAH_TRACEZ_INFO(ME, "Manufacturer = %s", deviceinfo.manufacturer);
    SAH_TRACEZ_INFO(ME, "ProductClass = %s", deviceinfo.product_class);
    SAH_TRACEZ_INFO(ME, "IPv4Adress = %s", deviceinfo.ip_v4);
    SAH_TRACEZ_INFO(ME, "IPv6Adress = %s", deviceinfo.ip_v6);
    SAH_TRACEZ_INFO(ME, "MACAddress = %s", deviceinfo.mac_address);
    SAH_TRACEZ_INFO(ME, "DeviceType = %s", deviceinfo.device_type);
    SAH_TRACEZ_INFO(ME, "TimeZone = %s", deviceinfo.time_zone);

    amxc_var_clean(&ret);
}

void dc_agent_deviceinfo_init(void) {
    SAH_TRACEZ_INFO(ME, "Initialize device information");
    deviceinfo.serial_number = NULL;
    deviceinfo.sw_version = NULL;
    deviceinfo.mac_address = NULL;
    deviceinfo.ip_v4 = NULL;
    deviceinfo.ip_v6 = NULL;
    deviceinfo.device_type = NULL;
    deviceinfo.manufacturer = NULL;
    deviceinfo.time_zone = NULL;
    deviceinfo.product_class = NULL;
    deviceinfo.external_id = NULL;

    dc_agent_deviceinfo_get();
}

void dc_agent_deviceinfo_cleanup(void) {
    SAH_TRACEZ_INFO(ME, "Cleanup device information");
    free(deviceinfo.serial_number);
    deviceinfo.serial_number = NULL;
    free(deviceinfo.sw_version);
    deviceinfo.sw_version = NULL;
    free(deviceinfo.mac_address);
    deviceinfo.mac_address = NULL;
    free(deviceinfo.ip_v4);
    deviceinfo.ip_v4 = NULL;
    free(deviceinfo.ip_v6);
    deviceinfo.ip_v6 = NULL;
    free(deviceinfo.device_type);
    deviceinfo.device_type = NULL;
    free(deviceinfo.manufacturer);
    deviceinfo.manufacturer = NULL;
    free(deviceinfo.time_zone);
    deviceinfo.time_zone = NULL;
    free(deviceinfo.product_class);
    deviceinfo.product_class = NULL;
    free(deviceinfo.external_id);
    deviceinfo.external_id = NULL;
}

const char* get_deviceinfo_serialnumber(void) {
    return !deviceinfo.serial_number ? "" : deviceinfo.serial_number;
}

device_info_t* get_deviceinfo(void) {
    return &deviceinfo;
}
