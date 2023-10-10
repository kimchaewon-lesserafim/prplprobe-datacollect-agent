#!/bin/sh

[ -f /etc/environment ] && source /etc/environment

ulimit -c ${ULIMIT_CONFIGURATION:-0}

start() {
    /usr/lib/prplprobe/agent/prplprobe-agent &
}

stop() {
    kill `pidof prplprobe-agent`
}

case $1 in
    start|boot)
        start
        ;;
    stop|shutdown)
        stop
        ;;
    restart)
        $0 stop
        $0 start
        ;;
    debuginfo)
        grpc_cli call 127.0.0.1:50051 prplprobe.kpi.v1.AgentManager.getBackendsConfiguration ""
        ;;
    log)
        echo "TODO log agent"
        ;;
    *)
        echo "Usage : $0 [start|boot|stop|shutdown|restart|debuginfo|log]"
        ;;
esac
