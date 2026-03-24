pipeline {
    agent any

    environment {
        WORKSPACE_DIR     = '/workspace'
        HOST_WORKSPACE_DIR = "${env.HOST_WORKSPACE}"
        IMAGE_TAG         = "${env.BUILD_NUMBER}"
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

        stage('Build') {
            steps {
                echo 'Building C++ backend with Bazel...'
                sh '''
                    docker run --rm \
                        -v ${HOST_WORKSPACE_DIR}:/build \
                        -v bazel_cache:/root/.cache/bazel \
                        -w /build \
                        flag_demo-builder:latest \
                        bash -c "bazel build //src:adas_demo --jobs=4 \
                            && rm -f /build/adas_demo \
                            && cp bazel-bin/src/adas_demo /build/adas_demo \
                            && chmod 755 /build/adas_demo"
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
                        ${WORKSPACE_DIR}/src/ \
                        2> cppcheck-result.xml
                '''
                echo 'Cppcheck analysis complete.'
            }
            post {
                always {
                    recordIssues(
                        tools: [cppCheck(pattern: 'cppcheck-result.xml')]
                    )
                }
            }
        }

        stage('GoogleTest') {
            steps {
                echo 'Running unit tests with Bazel...'
                sh '''
                    mkdir -p ${WORKSPACE_DIR}/test-results
                    docker run --rm \
                        -v ${HOST_WORKSPACE_DIR}:/build \
                        -v bazel_cache:/root/.cache/bazel \
                        -w /build \
                        flag_demo-builder:latest \
                        bazel test //test:all \
                            --test_output=all \
                            --test_arg=--gtest_output=xml:/build/test-results/
                    cp -r ${WORKSPACE_DIR}/test-results ./test-results 2>/dev/null || true
                '''
            }
            post {
                always {
                    junit 'test-results/**/*.xml'
                }
            }
        }

        stage('Coverage') {
            steps {
                echo 'Running code coverage (anomaly detection — 50% floor)...'
                sh '''
                    docker run --rm \
                        -v ${HOST_WORKSPACE_DIR}:/build \
                        -v bazel_cache:/root/.cache/bazel \
                        -w /build \
                        flag_demo-builder:latest \
                        bash -c "bazel coverage //test:all \
                            --combined_report=lcov \
                            --instrumentation_filter='//src[/:]' \
                        && COVERAGE_FILE=\$(find bazel-out -name '_coverage_report.dat' 2>/dev/null | head -1) \
                        && if [ -z \"\$COVERAGE_FILE\" ]; then echo 'Coverage report not found'; exit 1; fi \
                        && TOTAL=\$(grep -c '^DA:' \$COVERAGE_FILE) \
                        && HIT=\$(grep '^DA:' \$COVERAGE_FILE | grep -cv ',0\$') \
                        && PCT=\$(( HIT * 100 / TOTAL )) \
                        && echo \"Coverage: \$HIT/\$TOTAL = \$PCT%\" \
                        && if [ \$PCT -lt 50 ]; then echo 'FAIL: Coverage below 50% floor — possible build/config anomaly'; exit 1; fi"
                '''
                echo 'Coverage anomaly check passed.'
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
                    docker restart flagd-devops-cpp-app-1 || true

                    echo "Restarting frontend container..."
                    docker restart flagd-devops-cpp-frontend-1 || true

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
            echo 'Pipeline failed. Forcing adas-v2 OFF for safety...'
            sh '''
                echo '{"flags":{"adas-v2":{"defaultVariant":"off","state":"ENABLED","variants":{"off":false,"on":true},"targeting":{}}}}' \
                    > ${WORKSPACE_DIR}/flags/active_flags.json
                echo "adas-v2 forced OFF. Flagd will auto-detect the change."
            '''
        }
    }
}
