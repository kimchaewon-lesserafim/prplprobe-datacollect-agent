# Prplprobe Agent

Prplprobe is a monitoring system designed to offer key performance indicators (KPIs) about the system (CPU, Memory, Wi-Fi, etc).

## Table of Contents

[[_TOC_]]

## Introduction

`prplprobe-agent` is a service used to process collected KPIs in the following way:
- Expose a gRPC server used to receive data from collectors (protobuf message)
- Format it into a CloudEvent message to add device information and meta data
- Encode this messge in base64
- Send it to the configured backends (cf [Supported Backends](#supported-backends))

### Supported Backends

For now we only support MQTT backends.

There are two kinds of MQTT backedns supported:
- Standalone: Connection and sending is done in `prplprobe-agent` using mosquittopp library
- TR-181 (Ambiorix support must be enabled): Conection and sending is done using `publish` RPC exposed on the data model by an MQTT plugin 

### Data Processing

#### Received Data

Data is received by the `prplprobe-agent` using `logEvents` RPC. It takes an `EventList` protobuf message as input which is formatted as the following (JSON display):

```json
{
    "event": [
        {
            "kpiname": "Boot",
            "kpitype": "UpTime",
            "timestamp": "2023-10-24T18:33:38.319803Z",
            "event_data" {
                "@type": "type.googleapis.com/eyeson.kpi.v1.BootUpTime",
                "timeup": 468280
            }
      }
    ]
}
```

#### Sent Data

Data is sent by the `prplprobe-agent` to the configured backends. It's a `CloudEventBatch` message encoded in base64 which is formatted as the following (JSON display):

```json
{
    "events": [
        {
            "id": "1234-1234-1234",
            "source": "Boot",
            "specVersion": "1.0",
            "type": "Boot.UpTime",
            "attributes": {
                "header_version": {},
                "configuration_wifi_enable": {
                    "ceBoolean": false
                },
                "deviceinfo_cpetype": {
                    "ceString": "brcm brcm-v8A"
                },
                "deviceinfo_timezone": {
                    "ceString": "UTC"
                },
                "kpiname": {
                    "ceString": "Boot"
                },
                "deviceinfo_type": {
                    "ceString": "HGW"
                },
                "configuration_wifi_version": {
                    "ceInteger": 0
                },
                "kpitype": {
                    "ceString": "UpTime"
                },
                "deviceinfo_serialnum": {
                    "ceString": "SNXXXXXXXXXX"
                },
                "dataschema": {
                    "ceString": "urn:probe:boot_uptime"
                },
                "time": {
                    "ceTimestamp": "2023-10-24T18:33:38.319803Z"
                },
                "deviceinfo_firmware": {
                    "ceString": "0.8.11"
                },
                "datacontenttype": {},
                "deviceinfo_ipaddress": {
                    "ceString": ""
                },
                "configuration_wifi_id": {
                    "ceInteger": -1
                },
                "deviceinfo_macaddress": {
                    "ceString": ""
                },
                "deviceinfo_repo": {
                    "ceString": "prpl_lan"
                }
            },
            "protoData": {
                "@type": "type.googleapis.com/kpi.boot.v1.BootUpTime",
                "timeup": "468280"
            }
        }
    ]
}
```

## Installation

### Prerequisites

The follwoing packages are required to build `prplprobe-agent`:

- CMake

### Dependencies

`prplprobe-agent` relies on the following dependencies:

- Protobuf (https://github.com/protocolbuffers/protobuf)
- gRPC (https://github.com/grpc/grpc)
- libsahtrace (https://gitlab.com/prpl-foundation/components/core/libraries/libsahtrace)
- libprplprobe (https://gitlab.com/prpl-foundation/components/prplprobe/libprplprobe)
- Mosquitto (https://github.com/eclipse/mosquitto)

If you need to have Ambiorix support, the additionnal dependencies are required:

- libamxrt (https://gitlab.com/prpl-foundation/components/ambiorix/libraries/libamxrt)

### Build from source

1. **Clone the repository**:

```sh
git clone https://gitlab.com/prpl-foundation/components/prplprobe/prplprobe-agent.git
cd prplprobe-agent
```

2. **Build the service**

```sh
mkdir build
cd build
# Without Ambiorix
cmake ..
# With Ambiorix
cmake .. -DCONFIG_SAH_PRPLPROBE_AGENT_USE_AMX=y
make
make install
```

## Documentation

### Prerequisites

The follwoing packages are required to build `prplprobe-agent` documentation:

- Doxygen
- Graphviz

### Build doc

Both protobuf and C++ APIs documentations are generated in the same way:

```sh
cmake .. -DGEN_DOC=y
make
make install
```

## Configuration

### Build-time configuration

During the build process, you can customize `prplprobe-agent` by setting specific configuration options to meet your project's requirements. Below are the available build configuration options:

- **`CONFIG_SAH_PRPLPROBE_AGENT_USE_AMX`**: This option allows you to enable Ambiorix features within `prplprobe-agent`. Set it to `y` to enable Ambiorix features.

- **`GEN_DOC`**: Enabling this option generates documentation for `prplprobe-agent`. Make sure to set this to `y` to generate documentation during the build process.

- **`COVERAGE`**: If you wish to include coverage flags and run tests with coverage analysis, enable this option by setting it to `y`.

To configure these options during the build process, you can set them in cmake command directly or use your buildsystem options.

## Run-time Configuration

`prplprobe-agent` is configured using a JSON-formatted protobuf message in a configuration file. Below is an example of the configuration file structure:

```json
{
    "backends_config": {
        "config": [
            {
                "key": "mqtt_default",
                "enable": true,
                "location": "192.168.1.100",
                "port": 1883,
                "mqtt": {
                    "security": {
                        "securityLevel": "NONE"
                    },
                    "group": "prpl_lan"
                },
                "type": "STANDALONE"
            }
        ]
    },
    "sahtrace_config": {
        "sah_trace": {
            "type": "SYSLOG",
            "level": 200
        },
        "trace_zones": [
            {
                "name": "all",
                "level": 200
            }
        ]
    }
}
```

In this example configuration, you can see the structure for specifying the backends configuration and sahtrace configuration. Users can modify this JSON file to customize the agent's behavior according to their requirements.

## Testing

### Prerequisites

The follwoing packages are required to build `prplprobe-agent` documentation:
- gcovr
- valgrind

### Build and run tests

```sh
cmake .. -DCOVERAGE=y
make
```

## License

`prplprobe-agent` is licensed under the [BSD-2-Clause-Patent](https://spdx.org/licenses/BSD-2-Clause-Patent.html) license.

You can find a copy of the license in the [LICENSE](./LICENSE) file.

Please review the license carefully before using or contributing to this project. By participating in the `prplprobe-agent` community, you agree to adhere to the terms and conditions set forth in this license.

For more details about the license and its implications, refer to the [full license text](https://spdx.org/licenses/BSD-2-Clause-Patent.html).
