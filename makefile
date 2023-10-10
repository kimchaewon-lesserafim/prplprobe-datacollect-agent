-include $(CONFIGDIR)/components.config

export INSTALL ?= install
export PKG_CONFIG_LIBDIR ?= /usr/lib/pkgconfig
export BINDIR ?= /usr/bin
export LIBDIR ?= /usr/lib
export SLIBDIR ?= /usr/lib
export LUALIBDIR ?= /usr/lib/lua
export INCLUDEDIR ?= /usr/include
export INITDIR ?= /etc/init.d
export ACLDIR ?= /etc/acl
export DOCDIR ?= $(D)/usr/share/doc/prplprobe-agent
export PROCMONDIR ?= /usr/lib/processmonitor/scripts
export RESETDIR ?= /etc/reset
export MACHINE ?= $(shell $(CC) -dumpmachine)

export COMPONENT = prplprobe-agent

compile:
	$(MAKE) -C cmake all

clean:
	$(MAKE) -C cmake clean

install:
	$(INSTALL) -D -p -m 0755 $(COMPONENT) $(D)/usr/lib/prplprobe/agent/$(COMPONENT)
	$(INSTALL) -D -p -m 0644 config/agent.cfg.default $(D)$(CONFIG_SAH_PRPLPROBE_PERSIST_PATH)/agent.cfg.default
	$(INSTALL) -D -p -m 0755 scripts/$(COMPONENT).sh $(D)$(INITDIR)/$(COMPONENT)
ifneq ($(CONFIG_SAH_PRPLPROBE_AGENT_USE_AUTOCERT),y)
	$(INSTALL) -D -p -m 0644 config/certs/client.pem $(D)/etc/config/prplprobe/agent/certs/client.pem
endif
ifneq ($(CONFIG_SAH_PRPLPROBE_AGENT_USE_AUTOCERT),y)
	$(INSTALL) -D -p -m 0644 config/certs/client.key $(D)/etc/config/prplprobe/agent/certs/client.key
endif
	$(INSTALL) -D -p -m 0644 config/certs/letsencrypt.pem $(D)/usr/share/ca-certificates/letsencrypt.pem
ifeq ($(CONFIG_SAH_PRPLPROBE_AGENT_USE_AUTOCERT),y)
	$(INSTALL) -d $(D)/etc/config/prplprobe/agent/certs
	ln -sfr $(D)/etc/config/autocert/cpe_client.crt.pem $(D)/etc/config/prplprobe/agent/certs/client.pem
endif
ifeq ($(CONFIG_SAH_PRPLPROBE_AGENT_USE_AUTOCERT),y)
	$(INSTALL) -d $(D)/etc/config/prplprobe/agent/certs
	ln -sfr $(D)/etc/config/autocert/cpe_client.key.pem $(D)/etc/config/prplprobe/agent/certs/client.key
endif
ifeq ($(CONFIG_SAH_PRPLPROBE_AGENT_USE_AMX),y)
	$(INSTALL) -d -m 0755 $(D)//etc/amx/tr181-mqtt/defaults/odl
	$(INSTALL) -D -p -m 0644 config/odl/mqtt-defaults/* $(D)/etc/amx/tr181-mqtt/defaults/odl/
endif

.PHONY: compile clean install


