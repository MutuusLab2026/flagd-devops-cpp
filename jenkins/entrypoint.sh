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

# Pre-create Jenkins @tmp directories that require write access to /.
mkdir -p /workspace@tmp /workspace@script
chown jenkins:jenkins /workspace@tmp /workspace@script

exec gosu jenkins /usr/local/bin/jenkins.sh "$@"
