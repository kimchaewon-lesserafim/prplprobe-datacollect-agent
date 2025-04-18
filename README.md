# DataCollect Agent

[[_TOC_]]

# Introduction

This is an Ambiorix plug-in that implements the Ad-hoc data collection mechanism.


`DataCollect Agent` implements the TR-181 Device.DataCollect data model. The data model is supported by protocols
like [CWMP](https://cwmp-data-models.broadband-forum.org/) or
[USP](https://usp-data-models.broadband-forum.org/).

TR-181 Device.DataCollect defines objects and parameters that describe the Ad-hoc collection present on the CPE. These objects and parameters form a subset of the *Device:2* root
data model and can be consulted:
- [Root data model for
  CWMP](https://cwmp-data-models.broadband-forum.org/#Device:2)
- [Root data model for
  USP](https://usp-data-models.broadband-forum.org/#Device:2)

Device.DataCollect defines the following objects:

| **Object**                                                        | **Object Description**                                      |
|-------------------------------------------------------------------|-------------------------------------------------------------|
| Device.DataCollect.                                               | Base object                                                 |
| Device.DataCollect.AhDSource.{i}.                                 | List of currently registered Ad-hoc data sources            |
| Device.DataCollect.AhDSource.{i}.AhDCPmessage.                    | Message-based Ad-hoc data Collector Point                   |
| Device.DataCollect.AhDSource.{i}.AhDCPmessage.MQTT.               | MQTT config object                                          |
| Device.DataCollect.AhDSource.{i}.AhDCPmessage.AutomaticStops.{j}. | List of AutomaticStops of message-based AhDCP (0 >= j <= 3) |
| Device.DataCollect.AhDSource.{i}.AhDCPmessage.Config.             | Configuration of message-based AhDCP                        |
| Device.DataCollect.AhDSource.{i}.AhDCPmessage.Stats.              | Base object of statistics of message-based AhDCP            |
| Device.DataCollect.AhDSource.{i}.AhDCPmessage.Stats.PerDay.       | Per day statistics of message-based AhDCP                   |
| Device.DataCollect.AhDSource.{i}.AhDCPmessage.Stats.PerHour.      | Per hour statistics of message-based AhDCP                  |
| Device.DataCollect.AhDSource.{i}.AhDCPmessage.Stats.PerMinute.    | Per minute statistics of message-based AhDCP                |
| Device.DataCollect.AhDSource.{i}.AhDCPmessage.Stats.PerSecond.    | Per second statistics of message-based AhDCP                |
| Device.DataCollect.AhDSource.{i}.AhDCPfile.                       | File-based Ad-hoc data Collector Point                      |
| Device.DataCollect.AhDSource.{i}.AhDCPfile.Config.                | Configuration of file-based AhDCP                           |
| Device.DataCollect.AhDSource.{i}.AhDCPfile.AutomaticStops.{j}.    | List of AutomaticStops of file-based AhDCP (0 >= j <= 3)    |

## Ambiorix layer

The Ambiorix layer, abbreviated by **amx**, is the reference framework in prplOS to build
applications.  Ambiorix consists of several libraries, providing data collections, data model
parsers and the ability to connect to different bus systems. For example, the ODL files from
the data model layer are parsed and validated by amx. A good comprehension of amx is required
to leverage all of its features. Consult the Ambiorix documentation for more info.


# Building, installing and testing

## Docker container

You could install all tools needed for testing and developing on your local
machine, or use a pre-configured environment. Such an environment is already
prepared for you as a docker container.

1. Install Docker

    Docker must be installed on your system. Here are some links that could
    help you:

    - [Get Docker Engine - Community for
      Ubuntu](https://docs.docker.com/install/linux/docker-ce/ubuntu/)
    - [Get Docker Engine - Community for
      Debian](https://docs.docker.com/install/linux/docker-ce/debian/)
    - [Get Docker Engine - Community for
      Fedora](https://docs.docker.com/install/linux/docker-ce/fedora/)
    - [Get Docker Engine - Community for
      CentOS](https://docs.docker.com/install/linux/docker-ce/centos/)
      <br /><br />

    Make sure you user id is added to the docker group:

        sudo usermod -aG docker $USER
    <br />

2. Fetch the container image

    To get access to the pre-configured environment, pull the image and launch
    a container.

    Pull the image:

        docker pull registry.gitlab.com/soft.at.home/docker/oss-dbg:latest

    Before launching the container, you should create a directory which will be
    shared between your local machine and the container.

        mkdir -p ~/datacollect

    Launch the container:

        docker run -ti -d \
            --name oss-dbg \
            --restart=always \
            --cap-add=SYS_PTRACE \
            --cap-add=CAP_NET_RAW \
            --cap-add=CAP_NET_ADMIN \
            --sysctl net.ipv6.conf.all.disable_ipv6=1 \
            -e "USER=$USER" \
            -e "UID=$(id -u)" \
            -e "GID=$(id -g)" \
            -v ~/amx:/home/$USER/amx \
            registry.gitlab.com/soft.at.home/docker/oss-dbg:latest

    The `-v` option bind mounts the local directory for the amx project in
    the container, at the exact same place.
    The `-e` options create environment variables in the container. These
    variables are used to create a user name with exactly the same user id and
    group id in the container as on your local host (user mapping).

    You can open as many terminals/consoles as you like:

        docker exec -ti --user $USER oss-dbg /bin/bash

## Building

### Prerequisites

<code>DataCollect Agent</code> depends on the following libraries:

- libamxc
- libamxj
- libamxp
- libamxd
- libamxb
- libamxo
- libsahtrace
- libfiletransfer

These libraries and additional packages can be installed in the container:

    sudo apt-get update
    sudo apt-get install libamxc libamxj libamxo libamxp libamxd libamxb amxo-cg \
    amxo-xml-to amxrt mod-dmext mod-amxb-ubus mod-ba-cli mod-dm-cli \
    mod-sahtrace sah-lib-sahtrace-dev \


### Build DataCollect Agent

1. Clone the git repository

    To be able to build it, you need the source code. So open the directory
    just created for the ambiorix project and clone this library in it (on your
    local machine).

        cd ~/datacollect
        git clone git@gitlab.com:prpl-foundation/components/prplprobe/prplprobe-agent.git

2. Build it

    When using the internal gitlab, you must define an environment variable
    `VERSION_PREFIX` before building in your docker container.

        export VERSION_PREFIX="master_"

    After the variable is set, you can build the package.

        cd ~/datacollect/datacollect-agent.git
        make

## Installing

### Using make target install

You can install your own compiled version easily in the container by running
the install target.

    cd ~/amx/datacollect/datacollect-agent.git
    sudo -E make install

### Using package

From within the container you can create packages.

    cd ~/datacollect/datacollect-agent.git
    make package

The packages generated are:

    ~/datacollect/datacollect-agent-<VERSION>.tar.gz
    ~/datacollect/datacollect-agent-<VERSION>.deb

You can copy these packages and extract/install them.

For Ubuntu or Debian distributions use dpkg:

    sudo dpkg -i ~/datacollect/datacollect-agent-<VERSION>.deb

## Testing

### Prerequisites

No extra components are needed for testing `datacollect-agent`.

### Run tests

TODO
