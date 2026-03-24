FROM jenkins/jenkins:lts

USER root

# Install Docker CLI (binary) and cppcheck.
RUN apt-get update && apt-get install -y --no-install-recommends \
    cppcheck curl gosu && \
    rm -rf /var/lib/apt/lists/* && \
    ARCH=$(uname -m) && \
    curl -fsSL "https://download.docker.com/linux/static/stable/${ARCH}/docker-27.5.1.tgz" \
    | tar xz --strip-components=1 -C /usr/local/bin docker/docker && \
    COMPOSE_ARCH=$([ "$ARCH" = "x86_64" ] && echo "x86_64" || echo "aarch64") && \
    mkdir -p /usr/local/lib/docker/cli-plugins && \
    curl -fsSL "https://github.com/docker/compose/releases/download/v2.32.4/docker-compose-linux-${COMPOSE_ARCH}" \
    -o /usr/local/lib/docker/cli-plugins/docker-compose && \
    chmod +x /usr/local/lib/docker/cli-plugins/docker-compose

# Allow Jenkins to use Docker socket.
RUN groupadd -f docker && usermod -aG docker jenkins

# Fix docker socket permissions on startup.
COPY entrypoint.sh /usr/local/bin/entrypoint.sh
RUN chmod +x /usr/local/bin/entrypoint.sh

# entrypoint runs as root to fix docker.sock permissions, then drops to jenkins
ENTRYPOINT ["/usr/local/bin/entrypoint.sh"]

# Skip setup wizard and install required plugins.
ENV JAVA_OPTS="-Djenkins.install.runSetupWizard=false"
ENV JENKINS_OPTS="--prefix=/"

COPY plugins.txt /usr/share/jenkins/ref/plugins.txt
RUN jenkins-plugin-cli --plugin-file /usr/share/jenkins/ref/plugins.txt

# Configuration as Code for auto-setup.
ENV CASC_JENKINS_CONFIG=/var/jenkins_home/casc.yaml
COPY casc.yaml /var/jenkins_home/casc.yaml
