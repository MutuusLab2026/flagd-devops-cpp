FROM jenkins/jenkins:lts

USER root

# Install Docker CLI for pipeline Docker steps.
RUN apt-get update && apt-get install -y --no-install-recommends \
    docker.io cppcheck && \
    rm -rf /var/lib/apt/lists/*

# Allow Jenkins to use Docker socket.
RUN groupadd -f docker && usermod -aG docker jenkins

USER jenkins

# Skip setup wizard and install required plugins.
ENV JAVA_OPTS="-Djenkins.install.runSetupWizard=false"
ENV JENKINS_OPTS="--prefix=/"

COPY plugins.txt /usr/share/jenkins/ref/plugins.txt
RUN jenkins-plugin-cli --plugin-file /usr/share/jenkins/ref/plugins.txt

# Configuration as Code for auto-setup.
ENV CASC_JENKINS_CONFIG=/var/jenkins_home/casc.yaml
COPY casc.yaml /var/jenkins_home/casc.yaml
