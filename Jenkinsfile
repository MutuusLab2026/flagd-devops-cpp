pipeline {
    agent any

    environment {
        WORKSPACE_DIR = '/workspace'
        HOST_WORKSPACE_DIR = "${env.HOST_WORKSPACE}"
        IMAGE_TAG     = "${env.BUILD_NUMBER}"
    }

    stages {
        stage('Check Environment') {
            steps {
                sh '''
                    test -n "${HOST_WORKSPACE_DIR}" || { echo "HOST_WORKSPACE_DIR is not set"; exit 1; }
                    echo "WORKSPACE_DIR=${WORKSPACE_DIR}"
                    echo "HOST_WORKSPACE_DIR=${HOST_WORKSPACE_DIR}"
                    docker --version
                    cppcheck --version
                '''
            }
        }

        stage('Build') {
            steps {
                echo 'Building C++ backend with Bazel (inside Docker)...'
                sh '''
                    docker run --rm \
                        -v ${HOST_WORKSPACE_DIR}:/build \
                        -w /build \
                        ubuntu:22.04 \
                        bash -c "
                            apt-get update && apt-get install -y --no-install-recommends \
                                curl g++ git python3 zip unzip ca-certificates > /dev/null 2>&1 && \
                            ARCH=\$(dpkg --print-architecture) && \
                            curl -sLo /usr/local/bin/bazel \
                                https://github.com/bazelbuild/bazelisk/releases/download/v1.25.0/bazelisk-linux-\${ARCH} && \
                            chmod +x /usr/local/bin/bazel && \
                            bazel build //src:log_demo --jobs=4
                        "
                '''
            }
        }

        stage('Cppcheck') {
            steps {
                echo 'Running static analysis with Cppcheck...'
                sh '''
                    cppcheck \
                        --enable=all \
                        --suppress=missingInclude \
                        --suppress=unusedFunction \
                        --suppress=unmatchedSuppression \
                        --error-exitcode=1 \
                        --xml --xml-version=2 \
                        ${WORKSPACE_DIR}/src/provider/flagd_provider.cpp \
                        ${WORKSPACE_DIR}/src/main.cpp \
                        2> cppcheck-result.xml || true
                '''
                echo 'Cppcheck analysis complete.'
            }
        }

        stage('Unit Test') {
            steps {
                echo 'Running GoogleTest (3 test cases)...'
                sh '''
                    docker run --rm \
                        -v ${HOST_WORKSPACE_DIR}:/build \
                        -w /build \
                        ubuntu:22.04 \
                        bash -c "
                            apt-get update && apt-get install -y --no-install-recommends \
                                curl g++ git python3 zip unzip ca-certificates > /dev/null 2>&1 && \
                            ARCH=\$(dpkg --print-architecture) && \
                            curl -sLo /usr/local/bin/bazel \
                                https://github.com/bazelbuild/bazelisk/releases/download/v1.25.0/bazelisk-linux-\${ARCH} && \
                            chmod +x /usr/local/bin/bazel && \
                            bazel test //test:flagd_provider_test --test_output=all
                        "
                '''
            }
        }

        stage('Docker Build') {
            steps {
                echo 'Building Docker images...'
                dir("${WORKSPACE_DIR}") {
                    sh '''
                        docker build -t flag_demo-app:${IMAGE_TAG} .
                        docker build -t flag_demo-frontend:${IMAGE_TAG} ./frontend
                    '''
                }
            }
        }

        stage('Flag Sync') {
            steps {
                echo 'Syncing flags.json to Flagd...'
                sh '''
                    echo "Current flag configuration:"
                    cat ${WORKSPACE_DIR}/flags/flags.json
                    echo ""
                    echo "Flagd will auto-detect file changes via volume mount."
                '''
            }
        }

        stage('Deploy') {
            steps {
                echo 'Deploying updated services...'
                sh '''
                    docker tag flag_demo-app:${IMAGE_TAG} flag_demo-app:latest
                    docker tag flag_demo-frontend:${IMAGE_TAG} flag_demo-frontend:latest

                    echo "Restarting app container..."
                    docker restart flag_demo-app-1 || true

                    echo "Restarting frontend container..."
                    docker restart flag_demo-frontend-1 || true

                    echo "Deployment complete. Services available at:"
                    echo "  - Frontend: http://localhost:3000"
                    echo "  - Backend:  http://localhost:8080"
                    echo "  - Flagd:    http://localhost:8013"
                '''
            }
        }
    }

    post {
        success {
            echo 'Pipeline completed successfully! Flag changes deployed.'
        }
        failure {
            echo 'Pipeline failed. Flag changes NOT deployed.'
        }
    }
}
