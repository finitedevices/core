#!/bin/sh

REDRAW_DAEMON=/usr/libexec/sharp-drm/mip-redraw
REDRAW_PIDFILE=/var/run/mip-redraw.pid

GFX_DAEMON=/usr/bin/gfxtest
GFX_PIDFILE=/var/run/gfxtest.pid

case "$1" in
    start)
        (
            # Wait for framebuffer to become available
            while [ ! -e /dev/fb1 ]; do
                sleep 0.05
            done

            # Start graphics redraw daemon
            start-stop-daemon \
                --start \
                --background \
                --make-pidfile \
                --pidfile $REDRAW_PIDFILE \
                --exec $REDRAW_DAEMON -- auto 30

            # Start graphics test
            start-stop-daemon \
                --start \
                --background \
                --make-pidfile \
                --pidfile $GFX_PIDFILE \
                --exec $GFX_DAEMON
        ) &
        ;;

    stop)
        start-stop-daemon --stop --pidfile $REDRAW_PIDFILE --retry 5
        start-stop-daemon --stop --pidfile $GFX_PIDFILE --retry 5
        rm -f $REDRAW_PIDFILE $GFX_PIDFILE
        ;;

    restart)
        $0 stop
        $0 start
        ;;
esac

exit 0
