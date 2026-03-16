#!/bin/bash
# Fix docker.sock group ownership so Jenkins can use Docker.
if [ -S /var/run/docker.sock ]; then
    SOCK_GID=$(stat -c '%g' /var/run/docker.sock)
    if [ "$SOCK_GID" != "0" ]; then
        groupmod -g "$SOCK_GID" docker 2>/dev/null || true
    else
        chown root:docker /var/run/docker.sock
    fi
fi
exec gosu jenkins /usr/local/bin/jenkins.sh "$@"
