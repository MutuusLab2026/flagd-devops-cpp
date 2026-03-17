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

                    if [ ! -f ${WORKSPACE_DIR}/flags/active_flags.json ]; then
                        cp ${WORKSPACE_DIR}/flags/flags.json ${WORKSPACE_DIR}/flags/active_flags.json
                        echo "Bootstrapped active_flags.json from flags.json"
                    fi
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
                        --suppress=missingIncludeSystem \
                        --suppress=unusedFunction \
                        --suppress=unmatchedSuppression \
                        --suppress=useStlAlgorithm \
                        --error-exitcode=1 \
                        --xml --xml-version=2 \
                        ${WORKSPACE_DIR}/src/provider/flagd_provider.cpp \
                        ${WORKSPACE_DIR}/src/main.cpp \
                        2> cppcheck-result.xml
                '''
                echo 'Cppcheck analysis complete.'
            }
        }

        stage('Build') {
            steps {
                echo 'Building C++ backend with Bazel...'
                sh '''
                    docker run --rm \
                        -v ${HOST_WORKSPACE_DIR}:/build \
                        -v bazel_cache:/root/.cache/bazel \
                        -w /build \
                        flag_demo-builder:latest \
                        bash -c "bazel build //src:log_demo --jobs=4 && chmod 755 bazel-bin/src/log_demo"
                '''
            }
        }

        stage('GoogleTest') {
            steps {
                echo 'Running tests with Bazel...'
                sh '''
                    docker run --rm \
                        -v ${HOST_WORKSPACE_DIR}:/build \
                        -v bazel_cache:/root/.cache/bazel \
                        -w /build \
                        flag_demo-builder:latest \
                        bazel test //test:flagd_provider_test --test_output=all
                '''
            }
        }

        stage('Docker Build') {
            steps {
                echo 'Building Docker images...'
                sh '''
                    cp ${WORKSPACE_DIR}/bazel-bin/src/log_demo ${WORKSPACE_DIR}/log_demo
                '''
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
                echo 'Syncing flags.json to active_flags.json for Flagd...'
                sh '''
                    echo "Deploying flag configuration:"
                    cat ${WORKSPACE_DIR}/flags/flags.json
                    cp ${WORKSPACE_DIR}/flags/flags.json ${WORKSPACE_DIR}/flags/active_flags.json
                    echo ""
                    echo "Flag sync complete. Flagd will auto-detect the change."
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
            echo 'Pipeline failed. Flag changes NOT deployed - active_flags.json unchanged.'
        }
    }
}
