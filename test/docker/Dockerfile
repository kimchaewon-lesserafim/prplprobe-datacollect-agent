# Dockerfile to build container that runs a rudimentary AhDCP with an integrated mosquitto broker and a USP Controller
#
#docker build . --tag cp:latest
#
#docker run -it --name cp cp
#
## Container
#
#Start mosquitto broker, the tr181-mqtt client and the TR181 USP Controller:
#
#mosquitto -v -c /etc/mosquitto/mosquitto.conf
#tr181-mqtt -D
#uspc -D
#
#Configure MQTT client used by the USP Controller to point to the local Broker
#
#MQTT.Client.2.BrokerAddress="127.0.0.1"
#MQTT.Client.2.BrokerPort=1893
#MQTT.Client.2.Enable=1
#
#
## Target HGW (Safran)
#
#Add mosquitto Client to connect to the MQTT broker running on the container
#
#MQTT.Client.+{Name = "ahdcp", BrokerAddress="192.168.235.10", BrokerPort=1893, Enable=1}
#
#MQTT.Client.+
#MQTT.Client.4.BrokerAddress="192.168.235.10"
#MQTT.Client.4.BrokerPort=1893
#MQTT.Client.4.Enable=1
#
#
#Add new Role and Permission
#
#LocalAgent.ControllerTrust.Role+{Name = "ahdcp-role", Alias = "ahdcp-role", Enable = 1}
#LocalAgent.ControllerTrust.Role.ahdcp-role.Permission+{Enable=1, Alias="ahdcp-permission", Targets="DataCollect.", CommandEvent="rwxn", InstantiatedObj="rwxn", Obj="rwxn", Param="rwxn", Order=1}
#
#
#LocalAgent.ControllerTrust.Role.6.Permission+
#LocalAgent.ControllerTrust.Role.6.Permission.1.Targets="DataCollect."
#LocalAgent.ControllerTrust.Role.6.Enable=1
#LocalAgent.ControllerTrust.Role.6.Name="cp-role"
#LocalAgent.ControllerTrust.Role.6.Permission.1.Enable=1
#LocalAgent.ControllerTrust.Role.6.Permission.1.CommandEvent="rwxn"
#LocalAgent.ControllerTrust.Role.6.Permission.1.InstantiatedObj="rwxn"
#LocalAgent.ControllerTrust.Role.6.Permission.1.Obj="rwxn"
#LocalAgent.ControllerTrust.Role.6.Permission.1.Param="rwxn"
#
#
#Add Controller (running on container) to the local USP Agent
#
#LocalAgent.Controller.+{EndpointID="proto::Controller-<ahdcp_hostname>", Alias="ahdcp-uspc", Enable=1}
#LocalAgent.Controller.<idx>.MTP+{Protocol=MQTT, Enable=1}
#LocalAgent.Controller.ahdcp-uspc.AssignedRole="Device.LocalAgent.ControllerTrust.Role.14"
#
#LocalAgent.Controller+
#LocalAgent.Controller.10.EndpointID="proto::Controller-bcdf5f079947"
#LocalAgent.Controller.10.AssignedRole="Device.LocalAgent.ControllerTrust.Role.6"
#LocalAgent.Controller.10.Enable=1
#
#LocalAgent.Controller.10.MTP+
#
#
#
#
#
#
#LocalController.usp_get("ops::984265-Livebox_6-LK21075DP990636",{paths: ["DeviceInfo."], max_depth: 0})


#FROM balenalib/rpi-debian:buster-build
FROM debian:buster
ENV DEBIAN_FRONTEND=noninteractive

# Expose ports for MQTT communication
#EXPOSE 443
EXPOSE 1893
EXPOSE 9001

RUN apt-get update; \
  apt-get install openssh-client git build-essential sudo curl python3 pkg-config libevent-dev procps -y

SHELL ["/bin/bash", "-c"]

COPY resources/ssh/ /root/.ssh/
RUN chmod 600 /root/.ssh/id_rsa && \
    ssh-keyscan gitlabinternal.softathome.com >> /root/.ssh/known_hosts

ENV STAGINGDIR=/root/output/staging


RUN find / -name components.h

RUN mkdir -p $STAGINGDIR && \
    git clone -b sah_generic_arcadyan-ib3_sah_tmnet_normal git@gitlab.com:soft.at.home/sofa/gitlab-ci/config.git $STAGINGDIR && \
    echo "INSTALL ?= install" >> $STAGINGDIR/sahcommon.mk && \
    echo "STRIP ?= ls" >> $STAGINGDIR/sahcommon.mk


RUN find / -name components.h

RUN apt update && apt install -y \
    bison \
    flex \
    libprotobuf-c-dev \
    liburiparser-dev \
    libyajl-dev \
    protobuf-compiler \
    protobuf-c-compiler \
    rsyslog \
    vim \
    libcap-ng-dev

COPY resources/usr/local/bin/pcb_install.sh /usr/local/bin

RUN find / -name components.h
RUN find / -name components.h -exec cat {} \;

RUN source /usr/local/bin/pcb_install.sh && \
    pcb_clone_all && \
    pcb_install_all

RUN find / -name components.h
    
RUN git config --global user.email "you@example.com" && \
    git config --global user.name "Your Name" && \
    curl https://storage.googleapis.com/git-repo-downloads/repo > ~/repo && \
    chmod a+x ~/repo && \
    sudo chown 0:0 ~/repo &&\
    sudo mv ~/repo /usr/bin/

COPY resources/usr/local/bin/amx_install.sh /usr/local/bin

RUN find / -name components.h

RUN source /usr/local/bin/amx_install.sh && \
    amx_setup_repo && \
    amx_rebuild_all


RUN find / -name components.h

COPY resources/usr/local/bin/usp_install.sh /usr/local/bin

RUN source /usr/local/bin/usp_install.sh && \
    usp_setup_repo && \
    usp_rebuild_all

RUN rm -rf /root/output /root/development

COPY resources/usr/local/bin/mosquitto_setup.sh /usr/local/bin
COPY resources/etc/mosquitto/mosquitto.conf /etc/mosquitto/mosquitto.conf
COPY resources/etc/mosquitto/mosquitto.conf /etc/mosquitto/conf.d/mosquitto.conf
#COPY resources/etc/mosquitto/conf.d/user.conf /etc/mosquitto/conf.d/user.conf
COPY resources/etc/mosquitto/conf.d/passwd /etc/mosquitto/conf.d/passwd

COPY resources/etc/amx/tr181-mqtt/defaults/odl/01-mqtt-client-uspc.odl /etc/amx/tr181-mqtt/defaults/odl/01-mqtt-client-uspc.odl

COPY resources/usr/local/bin/init.sh /usr/local/bin

#RUN find / -name components.h
#RUN mosquitto -d -c /etc/mosquitto/conf.d/mosquitto.conf

ENTRYPOINT ["/usr/local/bin/init.sh"]
